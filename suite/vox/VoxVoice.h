// LGN Vox: one vocal recording and how a voice plays it across the keyboard.
//  Tape:    classic sampler playback (pitch and speed move together, the voice gets brighter/darker as it moves).
//  Natural: pitch-synchronous overlap-add (TD-PSOLA). Each pitch period is cut out with a window and laid back down
//           at the new period, so the pitch moves while the vowel (formants) and the timing stay put. Formant and
//           Speed then move independently of pitch.
// The pitch marks are found once when the library loads (Analysis below).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace lgn::vox {

struct Sound {
    juce::String name, cat, credit, license, source;
    double sr = 44100;
    double root = 60;               // MIDI note (fractional) the recording sings; key = root plays it untransposed
    bool pitched = true;            // false: adlibs, shouts, breaths (root 60 by convention)
    bool loop = false; int loopStart = 0, loopEnd = 0;  // a sustained note: loops while held (seamless, baked)
    int len = 0;
    std::vector<juce::int16> L, R;
    std::vector<int> marks;         // analysis marks (pitch-synchronous where voiced, every 5 ms where not)
    std::vector<int> period;        // local period at each mark (samples); 0 where unvoiced
    std::vector<float> overview;    // peak per 1/256, for drawing
    size_t offset = 0, size = 0;
    float at(const std::vector<juce::int16>& d, int i) const { return (i < 0 || i >= len) ? 0.0f : (float)d[(size_t)i] * (1.0f / 32767.0f); }
};

// ------------------------------------------------------------------ analysis (runs on the loader thread)
// YIN on a mono mix, 1024-sample frames every 256 samples, 70..1100 Hz. Unvoiced where the aperiodicity is high.
inline void analyse(Sound& s) {
    const int hop = 256, win = 1024;
    const int minLag = juce::jmax(2, (int)(s.sr / 1100.0)), maxLag = juce::jmin(win - 2, (int)(s.sr / 70.0));
    std::vector<float> mono((size_t)s.len);
    for (int i = 0; i < s.len; i++) mono[(size_t)i] = 0.5f * (s.at(s.L, i) + s.at(s.R, i));
    const int frames = juce::jmax(1, s.len / hop + 1);
    std::vector<float> per((size_t)frames, 0.0f);
    std::vector<float> d((size_t)maxLag + 2), cm((size_t)maxLag + 2);
    float peak = 1e-6f; for (auto v : mono) peak = juce::jmax(peak, std::abs(v));
    for (int f = 0; f < frames; f++) {
        const int c = f * hop - win / 2;
        // energy gate: quiet frames are unvoiced
        double e = 0; for (int j = 0; j < win; j++) { const int k = c + j; const float v = (k >= 0 && k < s.len) ? mono[(size_t)k] : 0.0f; e += v * v; }
        if (std::sqrt(e / win) < peak * 0.02f) continue;
        for (int lag = 1; lag <= maxLag; lag++) {
            double acc = 0;
            for (int j = 0; j < win - maxLag; j++) {
                const int k = c + j;
                const float a = (k >= 0 && k < s.len) ? mono[(size_t)k] : 0.0f, b = (k + lag >= 0 && k + lag < s.len) ? mono[(size_t)(k + lag)] : 0.0f;
                acc += (a - b) * (a - b);
            }
            d[(size_t)lag] = (float)acc;
        }
        double run = 0; cm[0] = 1;
        for (int lag = 1; lag <= maxLag; lag++) { run += d[(size_t)lag]; cm[(size_t)lag] = run > 0 ? (float)(d[(size_t)lag] * lag / run) : 1.0f; }
        int best = -1;
        for (int lag = minLag; lag < maxLag; lag++)
            if (cm[(size_t)lag] < 0.18f) { while (lag + 1 < maxLag && cm[(size_t)(lag + 1)] < cm[(size_t)lag]) lag++; best = lag; break; }
        if (best > 0) {
            // parabolic refinement
            const float a = cm[(size_t)(best - 1)], b = cm[(size_t)best], cc = cm[(size_t)(best + 1)], den = a - 2 * b + cc;
            per[(size_t)f] = (float)best + (std::abs(den) > 1e-9f ? 0.5f * (a - cc) / den : 0.0f);
        }
    }
    // remove one-frame octave blips: median of 3
    std::vector<float> sm = per;
    for (int f = 1; f + 1 < frames; f++) { float a = per[(size_t)f - 1], b = per[(size_t)f], c = per[(size_t)f + 1]; sm[(size_t)f] = std::max(std::min(a, b), std::min(std::max(a, b), c)); }
    s.marks.clear(); s.period.clear();
    const int unv = juce::jmax(16, (int)(0.005 * s.sr));
    for (int t = 0; t < s.len;) {
        const int f = juce::jlimit(0, frames - 1, (t + hop / 2) / hop);
        const float p = sm[(size_t)f];
        s.marks.push_back(t); s.period.push_back(p > 0 ? (int)std::lround(p) : 0);
        t += p > 0 ? juce::jmax(minLag, (int)std::lround(p)) : unv;
    }
}

// ------------------------------------------------------------------ playback settings (from the parameters)
struct PlaySettings {
    int mode = 0;                  // 0 tape, 1 natural
    float start = 0, length = 1;   // fractions of the sound
    float attack = 0.003f, decay = 0.3f, sustain = 1.0f, release = 0.2f;
    bool reverse = false, gate = true, loop = true;
    double formant = 0;            // semitones (natural mode)
    double speed = 1;              // natural mode: 0.25 .. 2
    float tone = 0, crush = 0;
};

class Voice {
public:
    bool active = false, held = false; int key = -1, sound = -1; uint32_t age = 0;
    double semis = 0, glideFrom = 0; float glideCoef = 1;
    float pan = 0;                 // -1..1 (stack spread)
    float layerGain = 1;
    double layerSemis = 0;         // this voice's offset in a stack (octave layer + detune), kept through legato slides

    void start(const Sound& s, int idx, int k, float vel, double targetSemis, double fromSemis, float glideSecs, const PlaySettings& ps, double hostSr, uint32_t stamp) {
        snd = &s; sound = idx; key = k; age = stamp; active = true; held = true;
        a0 = juce::jlimit(0, s.len - 1, (int)(ps.start * (float)s.len));
        a1 = juce::jlimit(a0 + 1, s.len, a0 + juce::jmax(32, (int)(ps.length * (float)(s.len - a0))));
        rev = ps.reverse;
        pos = rev ? (double)a1 - 1 : (double)a0;
        semis = targetSemis; curSemis = glideSecs > 0 ? fromSemis : targetSemis;
        glideCoef = glideSecs > 0 ? (float)(1.0 - std::exp(-1.0 / (glideSecs * hostSr / 4.0))) : 1.0f;
        gain = 0.5f * std::pow(vel, 1.2f);
        env = 0; stage = 0; hr = hostSr;
        attStep = 1.0f / juce::jmax(1.0f, ps.attack * (float)hostSr);
        decMul = (float)std::pow(0.001, 1.0 / juce::jmax(1.0, (double)ps.decay * hostSr));
        relMul = (float)std::pow(0.001, 1.0 / juce::jmax(1.0, (double)ps.release * hostSr));
        fadeLen = juce::jmax(1.0, 0.004 * s.sr);
        lp[0] = lp[1] = hp[0] = hp[1] = 0; hold[0] = hold[1] = 0; holdCount = 0;
        for (auto& g : grains) g.on = false;
        nextGrain = 0; markIdx = findMark(pos);
    }
    void retarget(double target, float glideSecs) { semis = target; glideCoef = glideSecs > 0 ? (float)(1.0 - std::exp(-1.0 / (glideSecs * hr / 4.0))) : 1.0f; held = true; if (stage == 2) stage = 1; }
    void release(const PlaySettings& ps) { held = false; if (stage < 2 && (ps.gate || (snd && snd->loop && ps.loop))) stage = 2; }
    void kill() { active = false; key = -1; }
    void quick() { stage = 2; relMul = 0.994f; }

    void render(float* L, float* R, int n, const PlaySettings& ps) {
        if (!active || !snd) return;
        const auto& s = *snd;
        const bool looping = s.loop && ps.loop && held && !rev;
        const int lS = juce::jmax(a0, s.loopStart), lE = juce::jmin(a1, s.loopEnd);
        // tone: a low-pass (darker) and a high-pass (thinner), each with its own state and both always running, so
        // sweeping through the middle is seamless
        const float fcD = ps.tone < 0 ? 18000.0f * std::pow(0.012f, -ps.tone) : 18000.0f, fcH = ps.tone > 0 ? 20.0f * std::pow(250.0f, ps.tone) : 20.0f;
        const float kD = 1.0f - std::exp(-2.0f * juce::MathConstants<float>::pi * juce::jmin(fcD, (float)hr * 0.45f) / (float)hr);
        const float kH = 1.0f - std::exp(-2.0f * juce::MathConstants<float>::pi * juce::jmin(fcH, (float)hr * 0.45f) / (float)hr);
        const int holdN = 1 + (int)(ps.crush * ps.crush * 24.0f);
        const float bits = ps.crush > 0 ? std::pow(2.0f, 16.0f - 12.0f * ps.crush) : 0.0f;
        const float pg = 0.5f * (1.0f - pan), pgR = 0.5f * (1.0f + pan);
        const float panL = std::sqrt(2.0f * pg), panR = std::sqrt(2.0f * pgR);
        const double fmt = std::pow(2.0, ps.formant / 12.0);
        for (int i = 0; i < n; i++) {
            if (stage == 0) { env += attStep; if (env >= 1) { env = 1; stage = 1; } }
            else if (stage == 1) { if (env > ps.sustain) { env = ps.sustain + (env - ps.sustain) * decMul; } }
            else { env *= relMul; if (env < 1e-4f) { kill(); return; } }
            curSemis += (semis - curSemis) * glideCoef;
            const double ratio = std::pow(2.0, curSemis / 12.0);
            float l = 0, r = 0;
            if (ps.mode == 0) {
                const int ip = (int)pos; const float fr = (float)(pos - ip);
                l = cubic(s.L, ip, fr); r = cubic(s.R, ip, fr);
                const double toEnd = rev ? pos - a0 : (double)a1 - 1 - pos;
                if (!looping && toEnd < fadeLen) { const float f = (float)juce::jmax(0.0, toEnd / fadeLen); l *= f; r *= f; }
                pos += (rev ? -1.0 : 1.0) * ratio * s.sr / hr;
            } else {
                // natural: a new grain whenever the synthesis clock reaches the next mark
                if (nextGrain <= 0) spawn(s, ratio, fmt);
                for (auto& g : grains) if (g.on) {
                    const double sp = g.src + (g.t - g.half) * g.rate;
                    const int ip = (int)std::floor(sp); const float fr = (float)(sp - ip);
                    const float w = 0.5f - 0.5f * std::cos(juce::MathConstants<float>::twoPi * (float)(g.t / (2.0 * g.half)));
                    l += w * g.g * lin(s.L, ip, fr); r += w * g.g * lin(s.R, ip, fr);
                    g.t += 1.0; if (g.t >= 2.0 * g.half) g.on = false;
                }
                nextGrain -= 1.0;
                const double toEnd = rev ? pos - a0 : (double)a1 - 1 - pos;
                if (!looping && toEnd < fadeLen * 4) { const float f = (float)juce::jmax(0.0, toEnd / (fadeLen * 4)); l *= f; r *= f; }
                pos += (rev ? -1.0 : 1.0) * ps.speed * s.sr / hr;
            }
            if (ps.crush > 0) {
                if (holdCount-- <= 0) { hold[0] = std::round(l * bits) / bits; hold[1] = std::round(r * bits) / bits; holdCount = holdN - 1; }
                l = hold[0]; r = hold[1];
            }
            lp[0] += kD * (l - lp[0]); lp[1] += kD * (r - lp[1]);
            hp[0] += kH * (l - hp[0]); hp[1] += kH * (r - hp[1]);
            if (ps.tone < 0) { l = lp[0]; r = lp[1]; } else if (ps.tone > 0) { l -= hp[0]; r -= hp[1]; }
            const float g = gain * env * layerGain;
            L[i] += l * g * panL; R[i] += r * g * panR;
            if (looping && lE > lS + 64) {
                if (pos >= lE) { pos -= (double)(lE - lS); markIdx = findMark(pos); }
            }
            if (pos >= a1 - 1 || pos < a0) {
                if (ps.mode == 1 && anyGrain() && pos < a1 + s.sr * 0.05 && pos > a0 - s.sr * 0.05) continue;   // let grains finish
                kill(); return;
            }
        }
    }
private:
    struct Grain { bool on = false; double src = 0, t = 0, half = 1, rate = 1; float g = 1; };
    bool anyGrain() const { for (auto& g : grains) if (g.on) return true; return false; }
    int findMark(double p) const {
        if (!snd || snd->marks.empty()) return 0;
        auto it = std::lower_bound(snd->marks.begin(), snd->marks.end(), (int)p);
        return juce::jlimit(0, (int)snd->marks.size() - 1, (int)(it - snd->marks.begin()));
    }
    void spawn(const Sound& s, double ratio, double fmt) {
        if (s.marks.empty()) { nextGrain = 64; return; }
        // nearest analysis mark to the read position
        int m = markIdx;
        const int ip = (int)pos;
        while (m + 1 < (int)s.marks.size() && std::abs(s.marks[(size_t)m + 1] - ip) <= std::abs(s.marks[(size_t)m] - ip)) m++;
        while (m > 0 && std::abs(s.marks[(size_t)m - 1] - ip) < std::abs(s.marks[(size_t)m] - ip)) m--;
        markIdx = m;
        const int per = s.period[(size_t)m];
        const double hostPerSrc = hr / s.sr;
        Grain* g = nullptr;
        for (auto& x : grains) if (!x.on) { g = &x; break; }
        if (!g) { g = &grains[0]; for (auto& x : grains) if (x.t > g->t) g = &x; }
        g->on = true; g->src = s.marks[(size_t)m]; g->t = 0; g->rate = fmt * s.sr / hr;
        if (per > 0) {
            // one pitch period either side, laid down every (period / ratio)
            // window: two periods, narrowed to two of the new (shorter) periods when the pitch goes up so the grains
            // keep a steady 50 % overlap; going down they spread apart, so they are lifted to hold the level
            g->half = per * hostPerSrc / fmt * juce::jmin(1.0, fmt / ratio);
            g->g = ratio < fmt ? (float)juce::jmin(1.8, std::pow(ratio / fmt, -0.5)) : 1.0f;
            nextGrain = per * hostPerSrc / ratio;
        } else {
            // unvoiced: steady 50 % overlap; the noise keeps its colour
            const double unv = 0.005 * s.sr;
            g->half = unv * hostPerSrc; g->g = 1.0f; g->rate = s.sr / hr;
            nextGrain = unv * hostPerSrc;
        }
        nextGrain = juce::jmax(8.0, nextGrain);
    }
    float cubic(const std::vector<juce::int16>& d, int ip, float fr) const {
        auto at = [&](int j) { return (float)d[(size_t)juce::jlimit(a0, a1 - 1, j)] * (1.0f / 32767.0f); };
        const float ym = at(ip - 1), y0 = at(ip), y1 = at(ip + 1), y2 = at(ip + 2);
        const float c1 = 0.5f * (y1 - ym), c2 = ym - 2.5f * y0 + 2.0f * y1 - 0.5f * y2, c3 = 0.5f * (y2 - ym) + 1.5f * (y0 - y1);
        return ((c3 * fr + c2) * fr + c1) * fr + y0;
    }
    float lin(const std::vector<juce::int16>& d, int ip, float fr) const {
        const float a = snd->at(d, ip), b = snd->at(d, ip + 1);
        return a + (b - a) * fr;
    }
    const Sound* snd = nullptr;
    double pos = 0, fadeLen = 100, hr = 48000, curSemis = 0, nextGrain = 0;
    int a0 = 0, a1 = 1, stage = 0, holdCount = 0, markIdx = 0;
    bool rev = false;
    float gain = 1, env = 0, attStep = 1, decMul = 0.999f, relMul = 0.99f;
    float lp[2]{}, hp[2]{}, hold[2]{};
    std::array<Grain, 32> grains;   // enough for the overlap at +3 octaves
};

} // namespace lgn::vox
