// LGN Chop: the sampler engine. Plain C++ (no JUCE).
//  - SampleSet: the loaded sample, plus its four Demucs stems once separated
//  - renderPad: turns a pad's region into what it plays (stem mix, reverse, time stretch, pitch)
//  - ChopEngine: 32 voices with envelopes, one-shot / note-on / loop, mute groups, mono pads
//  - transients / detectBpm: analysis for chopping
#pragma once
#include "Common.h"
#include "signalsmith-stretch.h"
#include <atomic>
#include <memory>

namespace lgn::chop {

constexpr int kPads = 64, kPadsPerBank = 16, kBanks = 4, kStems = 4, kVoices = 32;
inline const char* stemName(int i) { static const char* n[kStems] = { "Drums", "Bass", "Other", "Vocals" }; return n[i]; }
inline const char* bankName(int b) { static const char* n[kBanks] = { "A", "B", "C", "D" }; return n[b]; }

// ---------------------------------------------------------------- data
struct SampleSet {
    double sr = 44100;
    int len = 0;
    std::vector<float> ch[2];
    bool hasStems = false;
    std::vector<float> stem[kStems][2];   // drums, bass, other, vocals (Demucs order)
};

// What a pad plays. Published to the audio thread as a raw pointer; `users` counts voices holding it.
struct PadBuffer {
    std::shared_ptr<const SampleSet> src;   // keeps the viewed data alive
    std::vector<float> own[2];
    const float* L = nullptr; const float* R = nullptr;
    int len = 0;
    double sr = 44100;
    bool pitchBaked = false;   // the pad's tune is already in the audio (warp / stretch modes)
    std::atomic<int> users{ 0 };
};

enum class TimeMode { repitch = 0, warp = 1, stretch = 2 };
enum class Algo { tonal = 0, beats = 1 };
enum class PlayMode { oneShot = 0, noteOn = 1, loop = 2 };

// Everything that changes the audio a pad plays (as opposed to how it is played).
struct RenderSpec {
    int start = 0, end = 0;               // source samples
    float stems[kStems] = { 1, 1, 1, 1 }; // levels, used once stems exist
    bool reverse = false;
    TimeMode time = TimeMode::repitch;
    Algo algo = Algo::tonal;
    double stretch = 1.0;                 // length factor in stretch mode
    double semis = 0;                     // tune + fine, baked in warp / stretch modes
    double sampleBpm = 0, hostBpm = 120;
    // length factor of the output against the region
    double factor() const {
        if (time == TimeMode::warp) return (sampleBpm > 0 && hostBpm > 0) ? sampleBpm / hostBpm : 1.0;
        if (time == TimeMode::stretch) return stretch;
        return 1.0;
    }
    bool same(const RenderSpec& o, bool stemsExist) const {
        if (start != o.start || end != o.end || reverse != o.reverse || time != o.time) return false;
        if (stemsExist) for (int k = 0; k < kStems; k++) if (std::abs(stems[k] - o.stems[k]) > 1e-4f) return false;
        if (time == TimeMode::repitch) return true;
        return algo == o.algo && std::abs(factor() - o.factor()) < 1e-5 && std::abs(semis - o.semis) < 1e-4;
    }
};

// ---------------------------------------------------------------- analysis
// Spectral-flux onset detection. Returns onset positions in samples, each moved back to where the hit starts
// and onto a zero crossing. sensitivity 0..1 (more = more onsets).
inline std::vector<int> transients(const float* x, int n, double sr, double sensitivity, double minGapMs = 60) {
    std::vector<int> out;
    constexpr int order = 10, N = 1 << order, hop = 256;
    if (n < N) return out;
    Fft fft(order);
    std::vector<double> win(N); for (int i = 0; i < N; i++) win[(size_t)i] = 0.5 - 0.5 * std::cos(2 * kPi * i / N);
    std::vector<std::complex<double>> buf(N);
    std::vector<double> prev(N / 2 + 1, 0.0), flux;
    // frames start half a window early so a hit at the very start is seen rising out of silence
    for (int pos = -N / 2; pos + N <= n; pos += hop) {
        for (int i = 0; i < N; i++) { const int j = pos + i; buf[(size_t)i] = { (j >= 0 && j < n ? x[j] : 0.0f) * win[(size_t)i], 0.0 }; }
        fft.transform(buf.data(), false);
        double f = 0;
        for (int k = 1; k <= N / 2; k++) {
            const double m = std::log1p(100.0 * std::abs(buf[(size_t)k]));
            const double d = m - prev[(size_t)k]; if (d > 0) f += d;
            prev[(size_t)k] = m;
        }
        flux.push_back(f);
    }
    const int F = (int)flux.size();
    if (F < 3) return out;
    // adaptive threshold: local median plus a margin that shrinks with sensitivity
    // scale from the strongest onsets (the top 2% of frames), so the threshold means the same in any material
    std::vector<double> sorted(flux); std::sort(sorted.begin(), sorted.end());
    double top = 0; int cnt = 0; for (int i = (int)(F * 0.98); i < F; i++) { top += sorted[(size_t)i]; cnt++; }
    const double globalScale = std::max(1e-9, top / std::max(1, cnt));
    const double margin = (0.02 + 0.55 * std::pow(1.0 - clampv(sensitivity, 0.0, 1.0), 2.0)) * globalScale;
    const int W = 8; const int minGap = std::max(1, (int)(minGapMs / 1000.0 * sr / hop));
    int last = -1000000;
    std::vector<double> local;
    for (int i = 0; i < F - 1; i++) {
        if (!((i == 0 || flux[(size_t)i] >= flux[(size_t)i - 1]) && flux[(size_t)i] > flux[(size_t)i + 1])) continue;
        local.clear(); for (int j = std::max(0, i - W); j <= std::min(F - 1, i + W); j++) local.push_back(flux[(size_t)j]);
        std::nth_element(local.begin(), local.begin() + (long)local.size() / 2, local.end());
        if (flux[(size_t)i] < local[local.size() / 2] + margin) continue;
        if (i - last < minGap) continue;
        last = i;
        // frame i covers [i*hop, i*hop+N); the change shows near its centre. Find the attack in the waveform.
        const int centre = i * hop;   // frame i is centred on sample i*hop
        const int a = std::max(0, centre - 2 * hop), b = std::min(n, centre + 2 * hop);
        if (a >= b) continue;
        float peak = 0; int pk = a; for (int s = a; s < b; s++) if (std::abs(x[s]) > peak) { peak = std::abs(x[s]); pk = s; }
        // walk back until the preceding 2 ms is quiet: the start of the hit, not a zero crossing inside it
        // relative to the level just before the hit, so material under it (a pad, a room) does not count
        int s = pk; const int back = std::max(0, pk - (int)(0.03 * sr)), W = std::max(4, (int)(0.002 * sr));
        int p0 = pk - (int)(0.045 * sr), p1 = pk - (int)(0.03 * sr);
        if (p1 - std::max(0, p0) < W) { p0 = 0; p1 = std::min(W, std::max(1, pk - W)); }   // near the start: the first 2 ms
        float pre = 0; for (int j = std::max(0, p0); j < p1; j++) pre = std::max(pre, std::abs(x[j]));
        const float thr = pre + 0.12f * std::max(0.0f, peak - pre);
        auto loud = [&](int at) { for (int j = std::max(0, at - W); j <= at; j++) if (std::abs(x[j]) > thr) return true; return false; };
        while (s > back && loud(s - 1)) s--;
        const int zlo = std::max(1, s - (int)(0.003 * sr));
        int z = s; while (z > zlo && !((x[z - 1] <= 0 && x[z] > 0) || (x[z - 1] >= 0 && x[z] < 0))) z--;
        if (z > zlo) s = z;
        if (!out.empty() && s - out.back() < (int)(minGapMs / 1000.0 * sr)) continue;
        out.push_back(s);
    }
    return out;
}

// Tempo from the autocorrelation of the onset strength. Snaps to a whole number of beats over the sample
// when that is close, since most sampled loops are cut on the bar.
inline double detectBpm(const float* x, int n, double sr) {
    constexpr int order = 10, N = 1 << order, hop = 256;
    if (n < (int)(sr * 2)) return 0;
    Fft fft(order);
    std::vector<double> win(N); for (int i = 0; i < N; i++) win[(size_t)i] = 0.5 - 0.5 * std::cos(2 * kPi * i / N);
    std::vector<std::complex<double>> buf(N);
    std::vector<double> prev(N / 2 + 1, 0.0), env;
    const int maxFrames = (int)(sr * 60 / hop);   // first minute is plenty
    for (int pos = 0; pos + N <= n && (int)env.size() < maxFrames; pos += hop) {
        for (int i = 0; i < N; i++) buf[(size_t)i] = { x[pos + i] * win[(size_t)i], 0.0 };
        fft.transform(buf.data(), false);
        double f = 0;
        for (int k = 1; k <= N / 2; k++) { const double m = std::log1p(100.0 * std::abs(buf[(size_t)k])); const double d = m - prev[(size_t)k]; if (d > 0) f += d; prev[(size_t)k] = m; }
        env.push_back(f);
    }
    const int F = (int)env.size(); if (F < 64) return 0;
    double mean = 0; for (double v : env) mean += v; mean /= F;
    for (double& v : env) v = std::max(0.0, v - mean);
    const double fps = sr / hop;
    double best = 0, bestBpm = 0;
    for (double bpm = 60; bpm <= 200; bpm += 0.25) {
        const double lag = fps * 60.0 / bpm;
        double acc = 0;
        for (int mult = 1; mult <= 4; mult++) {   // the beat and its multiples
            const double L = lag * mult; const int l0 = (int)L; const double fr = L - l0;
            double s = 0; for (int i = 0; i + l0 + 1 < F; i++) s += env[(size_t)i] * (env[(size_t)i + l0] * (1 - fr) + env[(size_t)i + l0 + 1] * fr);
            acc += s / (F - l0) / mult;
        }
        const double prior = std::exp(-0.5 * std::pow(std::log2(bpm / 105.0) / 0.9, 2));   // gentle preference for 70-150
        if (acc * prior > best) { best = acc * prior; bestBpm = bpm; }
    }
    if (bestBpm <= 0) return 0;
    const double secs = n / sr;
    for (int beats : { 4, 8, 12, 16, 24, 32, 48, 64, 128 }) {
        const double cand = 60.0 * beats / secs;
        if (std::abs(cand - bestBpm) / bestBpm < 0.03) return std::round(cand * 100) / 100;
    }
    return std::round(bestBpm * 10) / 10;
}

// ---------------------------------------------------------------- resampling
// Offline band-limited resampling: windowed sinc (Blackman, 24 zero crossings) from a polyphase table.
inline std::vector<float> resample(const float* x, int n, double from, double to) {
    if (n <= 0) return {};
    if (std::abs(from - to) < 1e-6) return std::vector<float>(x, x + n);
    const double ratio = to / from;
    const int outN = std::max(1, (int)std::floor(n * ratio));
    const double cutoff = std::min(1.0, ratio) * 0.96;   // of the input Nyquist
    const int Z = 24, taps = (int)std::ceil(Z / cutoff), P = 1024;
    std::vector<float> table((size_t)(P + 1) * (size_t)(2 * taps));
    for (int p = 0; p <= P; p++) for (int j = -taps + 1; j <= taps; j++) {
        const double d = (double)p / P - j;                       // distance from the tap, input samples
        const double u = d * cutoff, w = std::abs(d) / (taps + 1.0);
        const double sinc = std::abs(u) < 1e-9 ? 1.0 : std::sin(kPi * u) / (kPi * u);
        const double win = w >= 1 ? 0.0 : 0.42 + 0.5 * std::cos(kPi * w) + 0.08 * std::cos(2 * kPi * w);
        table[(size_t)p * (size_t)(2 * taps) + (size_t)(j + taps - 1)] = (float)(sinc * win * cutoff);
    }
    std::vector<float> y((size_t)outN);
    for (int i = 0; i < outN; i++) {
        const double t = i / ratio; const int c = (int)std::floor(t); const double f = t - c;
        const double pf = f * P; const int p = std::min(P - 1, (int)pf); const float fr = (float)(pf - p);
        const float* t0 = table.data() + (size_t)p * (size_t)(2 * taps); const float* t1 = t0 + 2 * taps;
        double s = 0;
        for (int j = -taps + 1; j <= taps; j++) {
            const int k = c + j; if (k < 0 || k >= n) continue;
            const int q = j + taps - 1;
            s += x[k] * (t0[q] + fr * (t1[q] - t0[q]));
        }
        y[(size_t)i] = (float)s;
    }
    return y;
}

// ---------------------------------------------------------------- rendering
namespace detail {
// exact-length offline pitch/time with Signalsmith Stretch
inline void tonalStretch(const std::vector<float> (&in)[2], int outLen, double sr, double semis, std::vector<float> (&out)[2]) {
    const int inLen = (int)in[0].size();
    signalsmith::stretch::SignalsmithStretch<float> s;
    s.presetDefault(2, (float)sr);
    s.setTransposeSemitones((float)semis, (float)(8000.0 / sr));
    const int inLat = s.inputLatency(), outLat = s.outputLatency();
    std::vector<float> pin[2]; for (int c = 0; c < 2; c++) { pin[c] = in[c]; pin[c].resize((size_t)inLen + inLat, 0.0f); }
    std::vector<float> o[2]; for (int c = 0; c < 2; c++) o[c].assign((size_t)outLen + outLat, 0.0f);
    const int seekN = std::min(inLat, inLen);
    { const float* ip[2] = { pin[0].data(), pin[1].data() }; s.seek(ip, seekN, (double)inLen / std::max(1, outLen)); }
    const int restIn = inLen + inLat - seekN;
    const int blocks = std::max(1, outLen / 1024);
    int ia = seekN, oa = 0;
    for (int b = 1; b <= blocks; b++) {
        const int ie = seekN + (int)((long long)restIn * b / blocks), oe = (int)((long long)outLen * b / blocks);
        const float* ip[2] = { pin[0].data() + ia, pin[1].data() + ia }; float* op[2] = { o[0].data() + oa, o[1].data() + oa };
        s.process(ip, ie - ia, op, oe - oa); ia = ie; oa = oe;
    }
    { float* op[2] = { o[0].data() + outLen, o[1].data() + outLen }; s.flush(op, outLat); }
    for (int c = 0; c < 2; c++) out[c].assign(o[c].begin() + outLat, o[c].end());
}

inline float hermite(const float* d, int len, double pos) {
    const int i = (int)pos; const float f = (float)(pos - i);
    auto at = [&](int k) { return d[clampv(k, 0, len - 1)]; };
    const float xm = at(i - 1), x0 = at(i), x1 = at(i + 1), x2 = at(i + 2);
    const float c1 = 0.5f * (x1 - xm), c2 = xm - 2.5f * x0 + 2 * x1 - 0.5f * x2, c3 = 0.5f * (x2 - xm) + 1.5f * (x0 - x1);
    return ((c3 * f + c2) * f + c1) * f + x0;
}

// Beat slicing: every hit keeps its own speed and is moved to its stretched time; gaps are left silent and
// overlaps cut with a short fade, so transients stay as sharp as the original. Pitch resamples each slice.
inline void beatStretch(const std::vector<float> (&in)[2], int outLen, double sr, double semis, std::vector<float> (&out)[2]) {
    const int inLen = (int)in[0].size();
    std::vector<float> mono((size_t)inLen); for (int i = 0; i < inLen; i++) mono[(size_t)i] = 0.5f * (in[0][(size_t)i] + in[1][(size_t)i]);
    std::vector<int> cuts = transients(mono.data(), inLen, sr, 0.6, 50);
    if (cuts.empty() || cuts[0] > (int)(0.01 * sr)) cuts.insert(cuts.begin(), 0); else cuts[0] = 0;
    const double factor = (double)outLen / std::max(1, inLen), rate = std::pow(2.0, semis / 12.0);
    const int fade = std::max(8, (int)(0.004 * sr)), fadeIn = std::max(2, (int)(0.0005 * sr));
    for (int c = 0; c < 2; c++) out[c].assign((size_t)outLen, 0.0f);
    for (size_t k = 0; k < cuts.size(); k++) {
        const int a = cuts[k], b = k + 1 < cuts.size() ? cuts[k + 1] : inLen;
        const int oa = (int)std::lround(a * factor), ob = k + 1 < cuts.size() ? (int)std::lround(b * factor) : outLen;
        const int window = ob - oa;
        const int playable = (int)std::floor((b - a) / rate);   // output samples this slice lasts
        const int L = std::min(window, playable);
        for (int i = 0; i < L && oa + i < outLen; i++) {
            float g = 1.0f;
            if (k > 0 && i < fadeIn) g *= (float)i / fadeIn;
            if (i > L - fade) g *= (float)(L - i) / fade;
            const double sp = a + i * rate;
            for (int ch = 0; ch < 2; ch++) out[ch][(size_t)(oa + i)] += g * hermite(in[ch].data(), inLen, sp);
        }
    }
}
} // namespace detail

inline std::unique_ptr<PadBuffer> renderPad(const std::shared_ptr<const SampleSet>& src, const RenderSpec& spec) {
    auto pb = std::make_unique<PadBuffer>();
    pb->src = src;
    if (!src || src->len <= 0) return pb;
    pb->sr = src->sr;
    const int a = clampv(std::min(spec.start, spec.end), 0, src->len - 1);
    const int b = clampv(std::max(spec.start, spec.end), a + 1, src->len);
    const int n = b - a;
    bool full = true;
    if (src->hasStems) for (int k = 0; k < kStems; k++) if (spec.stems[k] < 0.999f) full = false;
    const double factor = clampv(spec.factor(), 0.05, 20.0);
    const bool stretchIt = spec.time != TimeMode::repitch && (std::abs(factor - 1.0) > 1e-4 || std::abs(spec.semis) > 1e-4);
    pb->pitchBaked = spec.time != TimeMode::repitch;
    if (full && !spec.reverse && !stretchIt) {   // plays straight from the sample
        pb->L = src->ch[0].data() + a; pb->R = src->ch[1].data() + a; pb->len = n;
        return pb;
    }
    std::vector<float> mix[2];
    for (int c = 0; c < 2; c++) {
        mix[c].assign((size_t)n, 0.0f);
        if (full) std::copy(src->ch[c].begin() + a, src->ch[c].begin() + b, mix[c].begin());
        else for (int k = 0; k < kStems; k++) {
            const float g = spec.stems[k]; if (g <= 0) continue;
            const float* s = src->stem[k][c].data() + a;
            for (int i = 0; i < n; i++) mix[c][(size_t)i] += g * s[i];
        }
        if (spec.reverse) std::reverse(mix[c].begin(), mix[c].end());
    }
    if (stretchIt) {
        const int outLen = std::max(1, (int)std::lround(n * factor));
        std::vector<float> out[2];
        if (spec.algo == Algo::beats) detail::beatStretch(mix, outLen, src->sr, spec.semis, out);
        else detail::tonalStretch(mix, outLen, src->sr, spec.semis, out);
        for (int c = 0; c < 2; c++) pb->own[c] = std::move(out[c]);
    } else {
        for (int c = 0; c < 2; c++) pb->own[c] = std::move(mix[c]);
    }
    pb->L = pb->own[0].data(); pb->R = pb->own[1].data(); pb->len = (int)pb->own[0].size();
    return pb;
}

// ---------------------------------------------------------------- playback
struct PadPlay {
    double tune = 0;            // semitones (used when the buffer's pitch is not baked)
    PlayMode mode = PlayMode::oneShot;
    double attackMs = 0, decayMs = 1000, sustain = 1, releaseMs = 40;
    double level = 1, pan = 0, velSens = 0.8;
    int mute = 0;               // mute group, 0 = none
    bool mono = false;
    int note = 36;
};

class ChopEngine {
public:
    std::array<std::atomic<PadBuffer*>, kPads> buffers{};   // owned by the caller
    std::atomic<PadBuffer*> previewBuffer{ nullptr };
    std::array<PadPlay, kPads> pads{};
    std::array<std::atomic<float>, kPads> flash{};          // lights for the editor
    std::array<std::atomic<double>, kVoices> playheads{};   // -1 when idle: fraction of the buffer played, for display
    std::array<std::atomic<int>, kVoices> playheadPad{};
    bool keys = false; int keysPad = 0;                     // keys mode: every note plays one pad chromatically
    double volume = 1;

    void prepare(double sampleRate) { sr = sampleRate; allOff(); }
    void allOff() {
        pedal = false;
        for (auto& v : voices) stop(v);
        for (auto& p : playheads) p.store(-1.0);
    }

    // returns the last pad it started (-1 for none, or in keys mode)
    int noteOn(int note, float velocity) {
        if (keys) { start(keysPad, velocity, note - 60, note); return -1; }
        int hit = -1;
        for (int p = 0; p < kPads; p++) if (pads[(size_t)p].note == note) { start(p, velocity, 0, note); hit = p; }
        return hit;
    }
    // one pad, transposed, tagged with the note that ends it (controller pads, 16 Levels)
    void play(int pad, float velocity, int semis, int note) { if (pad >= 0 && pad < kPads) start(pad, velocity, semis, note); }
    void noteOff(int note) {
        for (auto& v : voices) if (v.active && v.note == note && !v.released && v.pad < kPads) {
            if (pads[(size_t)v.pad].mode == PlayMode::oneShot) continue;
            if (pedal) v.held = true; else release(v);
        }
    }
    // sustain pedal (CC64): held notes keep playing until it lifts
    void setPedal(bool down) {
        pedal = down;
        if (!down) for (auto& v : voices) if (v.active && v.held && !v.released) { v.held = false; release(v); }
    }
    double bendSemis = 0;                                   // pitch bend / joystick, all voices
    void trigger(int pad, float velocity) { start(pad, velocity, 0, -1); }
    void releasePad(int pad) { for (auto& v : voices) if (v.active && v.pad == pad && v.note == -1 && pads[(size_t)pad].mode != PlayMode::oneShot) release(v); }
    // the editor's audition of a region (uses the preview buffer)
    void preview(float velocity) {
        for (auto& v : voices) if (v.active && v.pad == kPreview) fadeOut(v);
        start(kPreview, velocity, 0, -2);
    }
    void stopPreview() { for (auto& v : voices) if (v.active && v.pad == kPreview) fadeOut(v); }

    void process(float* L, float* R, int n) {
        bendMul = bendSemis == 0 ? 1.0 : std::pow(2.0, bendSemis / 12.0);
        for (int vi = 0; vi < kVoices; vi++) {
            auto& v = voices[(size_t)vi];
            if (!v.active) continue;
            render(v, L, R, n);
            playheads[(size_t)vi].store(v.active ? v.pos / std::max(1, v.buf->len) : -1.0, std::memory_order_relaxed);
            playheadPad[(size_t)vi].store(v.pad, std::memory_order_relaxed);
        }
        if (volume != 1) for (int i = 0; i < n; i++) { L[i] *= (float)volume; R[i] *= (float)volume; }
    }
    int activeVoices() const { int c = 0; for (auto& v : voices) c += v.active; return c; }
    static constexpr int kPreview = kPads;   // voice pad index used for previews

private:
    struct Voice {
        bool active = false, released = false, choking = false, held = false;
        int pad = 0, note = 0; long age = 0;
        PadBuffer* buf = nullptr;
        double pos = 0, inc = 1;
        double env = 0; int stage = 0;   // 0 attack, 1 decay/sustain, 2 release
        double gL = 1, gR = 1, chokeGain = 1;
        bool loop = false;
        double attackStep = 1, decayCoef = 0, sustain = 1, releaseCoef = 0;
    };
    std::array<Voice, kVoices> voices{};
    double sr = 48000, bendMul = 1; long clock = 0; bool pedal = false;

    void stop(Voice& v) {
        if (v.active && v.buf) v.buf->users.fetch_sub(1, std::memory_order_acq_rel);
        v.active = false; v.buf = nullptr;
    }
    void release(Voice& v) { v.released = true; v.stage = 2; }
    void fadeOut(Voice& v) { v.choking = true; }
    double coef(double ms) const { return ms <= 0 ? 0 : std::exp(-1.0 / (ms * 0.001 * sr / 4.6)); }   // ~ -40 dB after ms

    void start(int pad, float velocity, int keyOffset, int note) {
        PadBuffer* b = pad == kPreview ? previewBuffer.load(std::memory_order_acquire) : buffers[(size_t)pad].load(std::memory_order_acquire);
        if (!b || b->len <= 1) return;
        const PadPlay& pp = pad == kPreview ? previewPlay : pads[(size_t)pad];
        if (pad != kPreview) {
            if (pp.mute > 0) for (auto& v : voices) if (v.active && v.pad < kPads && pads[(size_t)v.pad].mute == pp.mute) fadeOut(v);
            if (pp.mono) for (auto& v : voices) if (v.active && v.pad == pad) fadeOut(v);
            flash[(size_t)pad].store(1.0f, std::memory_order_relaxed);
        }
        Voice* slot = nullptr;
        for (auto& v : voices) if (!v.active) { slot = &v; break; }
        if (!slot) {   // steal the quietest, then the oldest
            for (auto& v : voices) if (!slot || v.choking > slot->choking || (v.env < slot->env && v.choking == slot->choking) || (v.env == slot->env && v.age < slot->age)) slot = &v;
            stop(*slot);
        }
        Voice& v = *slot;
        b->users.fetch_add(1, std::memory_order_acq_rel);
        v = Voice{};
        v.active = true; v.pad = pad; v.note = note; v.age = ++clock; v.buf = b;
        double semis = keyOffset + (b->pitchBaked ? 0.0 : pp.tune);
        v.inc = b->sr / sr * std::pow(2.0, semis / 12.0);
        v.loop = pp.mode == PlayMode::loop;
        const double vel = 1.0 - pp.velSens * (1.0 - std::pow((double)clampv(velocity, 0.0f, 1.0f), 1.5));
        const double pan = clampv(pp.pan, -1.0, 1.0);
        v.gL = pp.level * vel * std::cos((pan + 1) * kPi / 4) * std::sqrt(2.0);
        v.gR = pp.level * vel * std::sin((pan + 1) * kPi / 4) * std::sqrt(2.0);
        v.attackStep = pp.attackMs <= 0.05 ? 1.0 : 1.0 / (pp.attackMs * 0.001 * sr);
        v.decayCoef = coef(pp.decayMs); v.sustain = clampv(pp.sustain, 0.0, 1.0); v.releaseCoef = coef(pp.releaseMs);
        v.env = v.attackStep >= 1.0 ? 1.0 : 0.0; v.stage = v.attackStep >= 1.0 ? 1 : 0;
    }

    void render(Voice& v, float* L, float* R, int n) {
        const PadBuffer& b = *v.buf;
        const int len = b.len;
        const double fadeOutLen = std::max(8.0, 0.002 * b.sr), fadeInLen = std::max(2.0, 0.0003 * b.sr);
        const double chokeStep = 1.0 / (0.005 * sr);
        for (int i = 0; i < n; i++) {
            if (v.pos >= len) {
                if (v.loop && !v.released) v.pos -= len;
                else { stop(v); return; }
            }
            // envelope
            if (v.stage == 0) { v.env += v.attackStep; if (v.env >= 1) { v.env = 1; v.stage = 1; } }
            else if (v.stage == 1) v.env = v.sustain + (v.env - v.sustain) * v.decayCoef;
            else { v.env *= v.releaseCoef; if (v.env < 1e-4) { stop(v); return; } }
            if (v.choking) { v.chokeGain -= chokeStep; if (v.chokeGain <= 0) { stop(v); return; } }
            double edge = 1.0;
            if (v.loop) { const double d = std::min(v.pos, len - v.pos); if (d < fadeOutLen) edge = d / fadeOutLen; }
            else {
                if (v.pos < fadeInLen) edge = v.pos / fadeInLen;
                const double tail = len - v.pos; if (tail < fadeOutLen) edge = std::min(edge, tail / fadeOutLen);
            }
            const double g = v.env * v.chokeGain * std::min(1.0, edge);
            L[i] += (float)(g * v.gL * detail::hermite(b.L, len, v.pos));
            R[i] += (float)(g * v.gR * detail::hermite(b.R, len, v.pos));
            v.pos += v.inc * bendMul;
        }
    }
public:
    PadPlay previewPlay{};
};

} // namespace lgn::chop
