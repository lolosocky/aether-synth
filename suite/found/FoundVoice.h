// LGN Found: one recording and how a voice plays it (start, length, pitch, reverse, gate, tone, crush, loops for
// textures). Shared by the desktop plugin (FoundPlugin.cpp) and the MPC port (suite/mpc/Found).
#pragma once
#include <cmath>
#include <cstdint>
#include <vector>

namespace lgn {
// ------------------------------------------------------------------ the sounds
struct Sound {
    juce::String name, cat, credit, license, source;
    bool loop = false;            // a texture: loops while the key is held (its loop is baked seamless)
    int loopStart = 0, loopEnd = 0;
    double sr = 44100;
    std::vector<juce::int16> L, R;   // 16-bit to keep 100 recordings small in memory
    int len = 0;
    size_t offset = 0, size = 0;
    std::vector<float> overview;     // peak per 1/256 of the sound, for drawing
};

// ------------------------------------------------------------------ playback
struct PlaySettings {
    double pitch = 0;            // semitones (plus the key's offset in melodic mode)
    float start = 0, length = 1; // fractions of the sound
    float attack = 0.002f, release = 0.08f;
    bool reverse = false, gate = false;
    float tone = 0;              // -1 darker (low-pass) .. +1 thinner (high-pass)
    float crush = 0;             // 0..1: sample-rate and bit reduction
};

class Voice {
public:
    bool active = false; int key = -1, sound = -1; uint32_t age = 0; bool held = false;
    void start(const Sound& s, int idx, int k, float vel, double semis, const PlaySettings& ps, double hostSr, uint32_t stamp) {
        snd = &s; sound = idx; key = k; age = stamp; active = true; held = true;
        a0 = juce::jlimit(0, s.len - 1, (int)(ps.start * (float)s.len));
        a1 = juce::jlimit(a0 + 1, s.len, a0 + juce::jmax(16, (int)(ps.length * (float)(s.len - a0))));
        rev = ps.reverse; pos = rev ? (double)a1 - 1 : (double)a0;
        step = std::pow(2.0, semis / 12.0) * s.sr / hostSr;
        gain = 0.5f * std::pow(vel, 1.2f);   // headroom: several keys at once stay under 0 dBFS
        env = 0; envStage = 0;
        attackStep = 1.0f / juce::jmax(1.0f, ps.attack * (float)hostSr);
        relMul = (float)std::pow(0.001, 1.0 / juce::jmax(1.0, (double)ps.release * hostSr));
        fadeLen = juce::jmax(1.0, 0.004 * s.sr);   // 4 ms fade at a hard end
        lpL = lpR = hpL = hpR = 0; holdL = holdR = 0; holdCount = 0;
    }
    void release(const PlaySettings& ps) { held = false; if (snd && (ps.gate || snd->loop) && envStage < 2) envStage = 2; }
    void kill() { active = false; key = -1; }
    void quick() { envStage = 2; relMul = 0.995f; }

    void render(float* L, float* R, int n, const PlaySettings& ps, double hostSr) {
        if (!active || !snd) return;
        const auto& s = *snd;
        const bool looping = s.loop && held;
        // tone: one-pole low-pass (darker) or high-pass (thinner)
        const float fc = ps.tone < 0 ? 18000.0f * std::pow(0.012f, -ps.tone) : 20.0f * std::pow(250.0f, ps.tone);
        const float k = 1.0f - std::exp(-2.0f * juce::MathConstants<float>::pi * juce::jmin(fc, (float)hostSr * 0.45f) / (float)hostSr);
        const int holdN = 1 + (int)(ps.crush * ps.crush * 24.0f);
        const float bits = ps.crush > 0 ? std::pow(2.0f, 16.0f - 12.0f * ps.crush) : 0.0f;
        for (int i = 0; i < n; i++) {
            // envelope
            if (envStage == 0) { env += attackStep; if (env >= 1) { env = 1; envStage = 1; } }
            else if (envStage == 2) { env *= relMul; if (env < 1e-4f) { kill(); return; } }
            // read with cubic interpolation
            const int ip = (int)pos; const float fr = (float)(pos - ip);
            auto at = [&](const std::vector<juce::int16>& d, int j) { return (float)d[(size_t)juce::jlimit(a0, a1 - 1, j)] * (1.0f / 32767.0f); };
            auto cub = [&](const std::vector<juce::int16>& d) {
                const float ym = at(d, ip - 1), y0 = at(d, ip), y1 = at(d, ip + 1), y2 = at(d, ip + 2);
                const float c1 = 0.5f * (y1 - ym), c2 = ym - 2.5f * y0 + 2.0f * y1 - 0.5f * y2, c3 = 0.5f * (y2 - ym) + 1.5f * (y0 - y1);
                return ((c3 * fr + c2) * fr + c1) * fr + y0;
            };
            float l = cub(s.L), r = cub(s.R);
            // a short fade where a one-shot (or a cut length) ends
            const double toEnd = rev ? pos - a0 : (double)a1 - 1 - pos;
            if (!looping && toEnd < fadeLen) { const float f = (float)juce::jmax(0.0, toEnd / fadeLen); l *= f; r *= f; }
            if (ps.crush > 0) {
                if (holdCount-- <= 0) { holdL = std::round(l * bits) / bits; holdR = std::round(r * bits) / bits; holdCount = holdN - 1; }
                l = holdL; r = holdR;
            }
            lpL += k * (l - lpL); lpR += k * (r - lpR);
            if (ps.tone < 0) { l = lpL; r = lpR; } else if (ps.tone > 0) { l -= lpL; r -= lpR; }
            const float g = gain * env;
            L[i] += l * g; R[i] += r * g;
            // advance
            pos += rev ? -step : step;
            if (looping && !rev && pos >= juce::jmin(a1, s.loopEnd)) pos -= (double)(juce::jmin(a1, s.loopEnd) - juce::jmax(a0, s.loopStart));
            else if (looping && rev && pos < juce::jmax(a0, s.loopStart)) pos += (double)(juce::jmin(a1, s.loopEnd) - juce::jmax(a0, s.loopStart));
            if (pos >= a1 - 1 || pos < a0) { kill(); return; }
        }
        juce::ignoreUnused(hpL, hpR);
    }
private:
    const Sound* snd = nullptr;
    double pos = 0, step = 1, fadeLen = 100;
    int a0 = 0, a1 = 1, envStage = 0, holdCount = 0;
    bool rev = false;
    float gain = 1, env = 0, attackStep = 1, relMul = 0.99f;
    float lpL = 0, lpR = 0, hpL = 0, hpR = 0, holdL = 0, holdR = 0;
};

} // namespace lgn
