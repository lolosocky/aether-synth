// LGN Gagaku engine (no JUCE): the shō's pipes and aitake chords, a note-by-note sample bank, and a modeled
// free-reed voice that fills any note the recordings don't cover.
//
// Sample rule: every recording plays only notes within kMaxStretch semitones of the pitch it was recorded at.
// Pitching further changes the instrument's body tone, so a note with no recording in reach falls back to
// the modeled reed instead of a stretched sample.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <memory>
#include <random>
#include <string>
#include <vector>

namespace gk {

constexpr int kMaxStretch = 2;          // semitones a recording may be pitched up or down
constexpr int kPipes = 17;
constexpr int kChords = 11;
constexpr float kPi = 3.14159265358979f;

// The 17 pipes in ring order as drawn on the play screen (index 0 faces the player). midi -1: silent pipe.
// Pitches are the shō's 15 sounding pipes, A4 up to F#6, at gagaku pitch (A = 430 Hz by default).
struct Pipe { const char* kanji; const char* name; int midi; };
inline const std::array<Pipe, kPipes>& pipes() {
    static const std::array<Pipe, kPipes> p{ {
        { u8"千", "sen", 90 }, { u8"十", "ju", 79 }, { u8"下", "ge", 78 }, { u8"乙", "otsu", 76 }, { u8"工", "ku", 73 },
        { u8"美", "bi", 80 }, { u8"一", "ichi", 71 }, { u8"八", "hachi", 88 }, { u8"也", "ya", -1 }, { u8"言", "gon", 85 },
        { u8"七", "shichi", 83 }, { u8"行", "gyo", 81 }, { u8"上", "jo", 86 }, { u8"凢", "bo", 74 }, { u8"乞", "kotsu", 69 },
        { u8"毛", "mo", -1 }, { u8"比", "hi", 84 } } };
    return p;
}
inline int pipeForMidi(int m) {
    for (int i = 0; i < kPipes; i++) if (pipes()[(size_t)i].midi == m) return i;
    return -1;
}
// The shō only has its 15 pitches: a key between two pipes plays the nearer one (the lower on a tie).
inline int nearestPipe(int m) {
    int best = -1, bd = 99;
    for (int i = 0; i < kPipes; i++) {
        const int pm = pipes()[(size_t)i].midi;
        if (pm < 0) continue;
        const int d = std::abs(pm - m);
        if (d < bd || (d == bd && pm < pipes()[(size_t)best].midi)) { bd = d; best = i; }
    }
    return best;
}

// The aitake: the cluster chords of tōgaku, named after the pipe of their fundamental. Pitches (sounding):
// kotsu A, ichi B, ku C#, and gyō and the sōjō jū as five-note chords follow the published gagaku sources;
// the other voicings follow common charts and can be revised here.
struct Chord { const char* kanji; const char* name; std::vector<int> midi; };
inline const std::array<Chord, kChords>& chords() {
    static const std::array<Chord, kChords> c{ {
        { u8"乞", "kotsu",  { 69, 71, 76, 81, 83, 88 } },
        { u8"一", "ichi",   { 71, 74, 76, 81, 83, 88 } },
        { u8"工", "ku",     { 73, 76, 78, 81, 83, 85 } },
        { u8"凢", "bo",     { 74, 76, 81, 83, 86, 88 } },
        { u8"乙", "otsu",   { 76, 78, 81, 83, 85, 88 } },
        { u8"下", "ge",     { 78, 81, 83, 85, 88, 90 } },
        { u8"十", "ju",     { 78, 79, 81, 83, 85, 88 } },
        { u8"美", "bi",     { 80, 81, 83, 85, 88, 90 } },
        { u8"行", "gyo",    { 81, 83, 86, 88, 90 } },
        { u8"比", "hi",     { 71, 76, 81, 83, 84, 88 } },
        { u8"十", "soju",   { 79, 81, 83, 86, 88 } } } };
    return c;
}

// ------------------------------------------------------------------ recordings
struct Zone {
    std::vector<float> l, r;     // r empty for mono
    double rate = 48000;         // the recording's sample rate
    int root = 60;               // pitch it was recorded at
    int lo = -1, hi = -1;        // keys it plays; -1: worked out from its neighbours
    int loVel = 0, hiVel = 127;
    int rr = 0;                  // round-robin slot (0 = only take)
    int breath = 0;              // shō: 0 either, 1 out-breath (blown), 2 in-breath (drawn)
    double tuneCents = 0;        // fine correction
    int64_t loopStart = -1, loopEnd = -1;
    float gain = 1;
    size_t frames() const { return l.size(); }
};

class Bank {
public:
    std::string name;            // where it came from, for the UI
    std::vector<Zone> zones;
    // Fill in missing key ranges: each recording reaches halfway to its neighbours in its velocity layer,
    // never more than kMaxStretch away from its own pitch.
    void finish() {
        std::vector<size_t> idx(zones.size());
        for (size_t i = 0; i < idx.size(); i++) idx[i] = i;
        std::sort(idx.begin(), idx.end(), [&](size_t a, size_t b) { return zones[a].root < zones[b].root; });
        for (auto i : idx) {
            auto& z = zones[i];
            int below = -999, above = 999;
            for (auto j : idx) {
                const auto& o = zones[j];
                if (j == i || o.loVel > z.hiVel || o.hiVel < z.loVel || o.breath != z.breath) continue;
                if (o.root < z.root) below = std::max(below, o.root);
                if (o.root > z.root) above = std::min(above, o.root);
            }
            if (z.lo < 0) z.lo = below > -999 ? below + (z.root - below) / 2 + 1 : z.root - kMaxStretch;
            if (z.hi < 0) z.hi = above < 999 ? z.root + (above - z.root) / 2 : z.root + kMaxStretch;
            z.lo = std::max(z.lo, z.root - kMaxStretch);
            z.hi = std::min(z.hi, z.root + kMaxStretch);
        }
    }
    // The recording for a note, or nullptr when none is within reach (the modeled voice plays it then).
    const Zone* find(int note, int vel, int breath) {
        const Zone* pick[16]; int n = 0;
        for (int pass = 0; pass < 2 && n == 0; pass++)
            for (auto& z : zones) {
                if (note < z.lo || note > z.hi || vel < z.loVel || vel > z.hiVel) continue;
                if (pass == 0 && z.breath != 0 && z.breath != breath) continue;
                if (n < 16) pick[n++] = &z;
            }
        if (n == 0) return nullptr;
        // prefer the recording closest in pitch, then rotate through its takes
        int bestD = 99;
        for (int i = 0; i < n; i++) bestD = std::min(bestD, std::abs(pick[i]->root - note));
        const Zone* takes[16]; int t = 0;
        for (int i = 0; i < n; i++) if (std::abs(pick[i]->root - note) == bestD) takes[t++] = pick[i];
        std::sort(takes, takes + t, [](const Zone* a, const Zone* b) { return a->rr < b->rr; });
        return takes[(rrCounter++) % t];
    }
    bool covers(int note) const {
        for (auto& z : zones) if (note >= z.lo && note <= z.hi) return true;
        return false;
    }
private:
    unsigned rrCounter = 0;
};

// ------------------------------------------------------------------ modeled reed
// The shō's tone, measured from real playing: the solo shō opening of a recorded Etenraku (the pipes enter one
// by one there, so each can be heard alone) fitted pipe by pipe. A shō pipe's fundamental is quiet; harmonics
// 2 to 4 carry the tone about 10 dB above it, the 5th is still strong, and from the 7th up it falls away fast.
// dB per harmonic, harmonic 1 first.
// GENERATED-SHO-TABLES-BEGIN
inline const std::array<float, 14>& shoHarmonics() {
    static const std::array<float, 14> g{ 0.0f, 10.0f, 9.2f, 8.8f, 4.4f, -0.6f, -12.1f, -21.5f, -31.7f, -33.9f, -29.8f, -37.0f, -46.0f, -55.0f };
    return g;
}
// How each measured pipe differs from that average (each bamboo pipe and reed is a little different).
// Pipes that weren't heard alone get a small fixed fingerprint of their own instead.
inline float shoPipeDeviation(int midi, int h) {
    static const std::array<float, 14> d71{ -4.0f, -2.8f, -5.7f, -7.0f, -6.4f, 0.8f, 6.9f, 2.2f, 1.4f, 2.8f, 14.4f, 2.4f, 0.2f, 0.1f };
    static const std::array<float, 14> d74{ -5.9f, -7.2f, -5.3f, 0.3f, 3.1f, -0.8f, 11.5f, 8.9f, 2.2f, 0.4f, -1.4f, -1.4f, -0.1f, 0.0f };
    static const std::array<float, 14> d76{ -2.3f, 4.7f, -12.6f, 5.7f, 5.6f, 2.9f, -5.0f, -2.3f, -1.9f, -3.4f, -2.4f, -0.9f, -0.4f, -0.2f };
    static const std::array<float, 14> d78{ -3.9f, 2.6f, -0.7f, 1.5f, -6.3f, -7.9f, -4.2f, -2.1f, -2.1f, -0.8f, -0.3f, -0.1f, 0.0f, 0.0f };
    static const std::array<float, 14> d81{ -0.1f, 0.4f, 0.7f, -0.3f, 4.2f, 5.1f, -4.4f, -2.9f, -1.1f, -0.4f, -0.2f, -0.1f, 0.0f, 0.0f };
    static const std::array<float, 14> d83{ -0.0f, -2.6f, 6.1f, -0.1f, 1.2f, 4.6f, 2.7f, -0.4f, -0.1f, -0.1f, 0.0f, 0.0f, 0.0f, 0.0f };
    if (h < 1 || h > 14) return 0;
    switch (midi) {
        case 71: return d71[(size_t)h - 1]; case 74: return d74[(size_t)h - 1]; case 76: return d76[(size_t)h - 1];
        case 78: return d78[(size_t)h - 1]; case 81: return d81[(size_t)h - 1]; case 83: return d83[(size_t)h - 1];
        default: {
            uint32_t x = (uint32_t)midi * 2654435761u ^ (uint32_t)h * 40503u; x ^= x >> 13; x *= 1274126177u; x ^= x >> 16;
            return ((float)(x % 1000) / 999.0f - 0.5f) * 5.0f;   // +-2.5 dB
        }
    }
}
// GENERATED-SHO-TABLES-END
// Pipes aren't equally loud. Measured on the Etenraku shō relative to the average pipe; the rest get a small
// fixed offset of their own.
inline float shoPipeLevelDb(int midi) {
    switch (midi) {
        case 71: return 3.4f; case 74: return 5.9f; case 76: return -0.6f;
        case 81: return -6.5f; case 83: return -2.1f; case 78: return -10.0f * 0.5f;
        default: { uint32_t x = (uint32_t)midi * 2246822519u; x ^= x >> 15; return ((float)(x % 1000) / 999.0f - 0.5f) * 3.0f; }
    }
}
// A shō is tuned by pure fifths from A (Pythagorean), not equal temperament: cents away from equal temperament
// for each pitch class. The real recordings measure this way (B4 to D5 is the narrow 32:27 third).
inline float pythagoreanCents(int midi) {
    static const float c[12] = { -5.87f /*C*/, 7.82f /*C#*/, -1.96f /*D*/, -7.82f /*Eb*/, 1.96f /*E*/, -3.91f /*F*/,
                                 5.87f /*F#*/, -3.91f /*G*/, 9.78f /*G#*/, 0.0f /*A*/, -5.87f /*Bb*/, 3.91f /*B*/ };
    return c[((midi % 12) + 12) % 12];
}
class ReedTable {
public:
    static constexpr int kSize = 2048;
    std::array<float, kSize + 1> t{};
    // midi picks the measured harmonic table; bright 0.55 is the measured tone, lower is a softer reed, higher a harder one.
    void build(float freq, double sr, float bright, int breath, int midi) {
        std::fill(t.begin(), t.end(), 0.0f);
        const float tilt = (bright - 0.55f) * 9.0f - (breath == 2 ? 1.2f : 0.0f);   // dB per octave of harmonic number
        const int maxH = std::max(1, (int)std::min(48.0, (sr * 0.45) / freq));
        for (int h = 1; h <= maxH; h++) {
            float db = h <= 14 ? shoHarmonics()[(size_t)h - 1] + shoPipeDeviation(midi, h) : -55.7f - 7.0f * (h - 14);
            db += tilt * std::log2((float)h);
            const float hz = h * freq;
            if (hz > 9000) db -= 12.0f * std::log2(hz / 9000.0f);
            float a = std::pow(10.0f, (db - tilt * 1.5f) / 20.0f);   // keep loudness steady as the reed gets brighter or softer
            // rotate a phasor instead of calling sin per sample
            const double w = 2 * 3.141592653589793 * h / kSize, ph = h * 0.37;
            double c = std::cos(ph), s = std::sin(ph);
            const double cw = std::cos(w), sw = std::sin(w);
            for (int i = 0; i < kSize; i++) { t[(size_t)i] += a * (float)s; const double c2 = c * cw - s * sw; s = s * cw + c * sw; c = c2; }
        }
        // one fixed scale for every pipe (the measured average tone peaks near 1), so the measured
        // differences between pipes survive
        for (int i = 0; i < kSize; i++) t[(size_t)i] *= 0.085f;
        t[kSize] = t[0];
    }
    float read(double ph) const {
        const double x = ph * kSize; const int i = (int)x; const float f = (float)(x - i);
        return t[(size_t)i] + f * (t[(size_t)i + 1] - t[(size_t)i]);
    }
};

// Every pipe's tone at a few brightness steps for both breath directions, built when the sample rate is set.
// A voice reads the two steps around its brightness and blends them.
class ReedTables {
public:
    static constexpr int kSteps = 6;
    void build(double sr) {
        for (int p = 0; p < kPipes; p++) {
            const int m = pipes()[(size_t)p].midi;
            if (m < 0) continue;
            const float f = 430.0f * std::pow(2.0f, (m - 69) / 12.0f);
            for (int b = 0; b < 2; b++) for (int k = 0; k < kSteps; k++) tab[(size_t)p][(size_t)b][(size_t)k].build(f, sr, k / float(kSteps - 1), b + 1, m);
        }
    }
    float read(int pipe, int breath, float bright, double ph) const {
        const float x = std::clamp(bright, 0.0f, 1.0f) * (kSteps - 1);
        const int k = std::min(kSteps - 2, (int)x); const float f = x - k;
        const auto& row = tab[(size_t)pipe][(size_t)(breath == 2 ? 1 : 0)];
        return row[(size_t)k].read(ph) * (1 - f) + row[(size_t)k + 1].read(ph) * f;
    }
private:
    std::array<std::array<std::array<ReedTable, kSteps>, 2>, kPipes> tab;
};

struct Biquad {
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void bandpass(float f, float q, double sr) {
        const float w = 2 * kPi * f / (float)sr, al = std::sin(w) / (2 * q), c = std::cos(w), a0 = 1 + al;
        b0 = al / a0; b1 = 0; b2 = -al / a0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
    }
    void highpass(float f, float q, double sr) {
        const float w = 2 * kPi * f / (float)sr, al = std::sin(w) / (2 * q), c = std::cos(w), a0 = 1 + al;
        b0 = (1 + c) / 2 / a0; b1 = -(1 + c) / a0; b2 = b0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
    }
    void lowpass(float f, float q, double sr) {
        const float w = 2 * kPi * f / (float)sr, al = std::sin(w) / (2 * q), c = std::cos(w), a0 = 1 + al;
        b0 = (1 - c) / 2 / a0; b1 = (1 - c) / a0; b2 = b0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
    }
    float tick(float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
};

// ------------------------------------------------------------------ voices
struct Settings {
    float air = 0.3f;         // breath noise 0..1
    float buzz = 0.55f;       // reed brightness 0..1
    float tune = 430;         // A in Hz
    float pressure = 1;       // mod wheel: 0..1, 1 = full breath
    float attack = 0.045f;    // seconds for a reed to speak (real pipes: 20-60 ms, then a slow swell)
    float release = 0.28f;
    float roll = 0.6f;        // how spread out a chord's pipes are as they enter (0 = all at once)
    bool pythagorean = true;  // tune like a real shō (pure fifths)
};

// Smoothed random wobble for one pipe, measured from held shō pipes: about 1 dB of level and 4 cents of pitch,
// mostly around 8-10 Hz with a slower drift under it. Runs at a control rate of one step per 32 samples.
struct Wobble {
    float am = 0, fm = 0;            // dB, cents
    float hz = 8.5f;                 // centre of the quick wobble
    void reset(uint32_t seed) { rng.seed(seed); a1 = a2 = f1 = f2 = s1 = s2 = 0; }
    void step(double sr) {
        std::normal_distribution<float> n(0, 1);
        const double k = 32.0 / sr;
        // two-pole resonant noise near 8.5 Hz, scaled to unit spread
        const double w = 2 * 3.141592653589793 * hz * k, r = std::exp(-2 * 3.141592653589793 * 0.47 * hz * k);
        const double b1 = 2 * r * std::cos(w), b2 = -r * r;
        const double var = (1 + r * r) / ((1 - r * r) * ((1 + r * r) * (1 + r * r) - 4 * r * r * std::cos(w) * std::cos(w)));
        const float g = (float)(1.0 / std::sqrt(var));
        const float na = (float)(b1 * a1 + b2 * a2) + n(rng); a2 = a1; a1 = na;
        const float nf = (float)(b1 * f1 + b2 * f2) + n(rng); f2 = f1; f1 = nf;
        // slow drift (~1 Hz), also unit spread
        const float c = (float)(1 - std::exp(-2 * 3.141592653589793 * 0.9 * k)), gs = std::sqrt((2 - c) / c);
        s1 += c * (n(rng) - s1); s2 += c * (n(rng) - s2);
        // measured on held pipes: ~1 dB and ~4 cents in all
        am = na * g * 0.8f + s1 * gs * 0.55f;
        fm = nf * g * 3.3f + s2 * gs * 1.5f;
    }
private:
    std::minstd_rand rng{ 1 };
    float a1 = 0, a2 = 0, f1 = 0, f2 = 0, s1 = 0, s2 = 0;
};

class Voice {
public:
    int pipe = -1, note = -1; bool held = false, active = false; int breath = 1;
    uint32_t age = 0;
    void start(int pipeIndex, int midi, float velocity, const Zone* z, int breathDir, double sr, uint32_t stamp, int delaySamples = 0) {
        pipe = pipeIndex; note = midi; vel = velocity; zone = z; breath = breathDir; held = true; active = true;
        age = stamp; pos = 0; env = 0; swell = 0; relFrom = -1; this->sr = sr; delay = std::max(0, delaySamples);
        std::uniform_real_distribution<float> u(-1, 1);
        detune = std::pow(2.0f, u(rng) * 1.5f / 1200.0f);
        ph1 = (u(rng) + 1) * 0.5;
        wob.reset(stamp * 7919u + (uint32_t)midi); ctl = 0;
        noiseHp.highpass(450, 0.6f, sr); noiseLp.lowpass(4800, 0.6f, sr);
    }
    void stop() { held = false; }
    void kill() { active = false; held = false; pipe = -1; }
    // Adds into out (stereo). pan: -1..1.
    void render(float* L, float* R, int n, const Settings& s, float pan, const ReedTables& tables) {
        if (!active) return;
        const double freq = 440.0 * std::pow(2.0, (note - 69) / 12.0) * (s.tune / 440.0);
        const float atk = 1.0f / (float)std::max(1.0, s.attack * sr), rel = 1.0f / (float)std::max(1.0, s.release * sr);
        const float gl = std::sqrt(0.5f * (1 - pan)), gr = std::sqrt(0.5f * (1 + pan));
        if (zone) {
            const auto& z = *zone;
            const double step = std::pow(2.0, (note - z.root) / 12.0 + z.tuneCents / 1200.0) * (s.tune / 430.0) * z.rate / sr;
            const float g = z.gain * (0.25f + 0.75f * vel) * (0.55f + 0.45f * s.pressure);
            const int64_t len = (int64_t)z.frames();
            for (int i = 0; i < n; i++) {
                if (held) env = std::min(1.0f, env + 1.0f / (float)(0.004 * sr)); else env -= rel;
                if (env <= 0 && !held) { kill(); return; }
                const int64_t ip = (int64_t)pos;
                if (ip + 2 >= len) { if (z.loopEnd > z.loopStart && z.loopStart >= 0) pos = (double)z.loopStart; else { kill(); return; } }
                const float f = (float)(pos - (double)ip);
                const float a = cubic(z.l, ip, f), b = z.r.empty() ? a : cubic(z.r, ip, f);
                L[i] += a * g * env * gl * 1.41f; R[i] += b * g * env * gr * 1.41f;
                pos += step;
                if (z.loopEnd > z.loopStart && z.loopStart >= 0 && pos >= (double)z.loopEnd) pos -= (double)(z.loopEnd - z.loopStart);
            }
            return;
        }
        // modeled reed
        const float bright = std::clamp(s.buzz * (0.8f + 0.2f * s.pressure), 0.0f, 1.0f);
        const double cents = (s.pythagorean ? pythagoreanCents(note) : 0.0) + (breath == 2 ? -2.5 : 0.0);
        const double f0 = freq * detune * std::pow(2.0, cents / 1200.0);
        const float level = 0.08f * std::pow(10.0f, shoPipeLevelDb(note) / 20.0f) * (0.35f + 0.65f * vel) * (0.35f + 0.65f * s.pressure);
        // measured: a pipe reaches -3 dB within 20-60 ms of speaking, then swells the last 3 dB over ~1.3 s
        const float swellRate = 1.0f / (float)(2.0 * sr);
        std::uniform_real_distribution<float> u(-1, 1);
        for (int i = 0; i < n; i++) {
            if (delay > 0) { delay--; if (!held) { kill(); return; } continue; }
            if (held) { env += (1 - env) * atk * 2.2f; swell = std::min(1.0f, swell + swellRate); }
            else {
                if (relFrom < 0) relFrom = env;
                env -= env * rel * 3.0f + rel * 0.02f;
            }
            if (!held && env <= 0.0005f) { kill(); return; }
            if ((ctl++ & 31) == 0) {
                wob.step(sr);
                // swell: 0.71 (-3 dB) up to full, eased
                const float sw = 0.71f + 0.29f * swell;
                gainNow = sw * std::pow(10.0f, wob.am / 20.0f);
                // a released pipe rises in pitch as it dies (measured +70 to +200 cents)
                const float chirp = relFrom > 0 ? 140.0f * (1 - std::clamp(env / relFrom, 0.0f, 1.0f)) : 0.0f;
                stepNow = f0 * std::pow(2.0, (wob.fm + chirp) / 1200.0) / sr;
            }
            ph1 += stepNow; if (ph1 >= 1) ph1 -= 1;
            const float tone = tables.read(pipe, breath, bright, ph1);
            const float noise = noiseLp.tick(noiseHp.tick(u(rng))) * (0.75f + 0.25f * (float)std::sin(2 * kPi * ph1));
            const float x = (tone * env * gainNow + noise * s.air * 0.3f * std::sqrt(env)) * level;
            L[i] += x * gl * 1.41f; R[i] += x * gr * 1.41f;
        }
    }
private:
    static float cubic(const std::vector<float>& d, int64_t i, float f) {
        const float y0 = d[(size_t)std::max<int64_t>(0, i - 1)], y1 = d[(size_t)i], y2 = d[(size_t)i + 1], y3 = d[(size_t)i + 2];
        const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2 * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * f + c2) * f + c1) * f + y1;
    }
    const Zone* zone = nullptr;
    float vel = 1, env = 0, swell = 0, relFrom = -1, detune = 1, gainNow = 0.71f;
    double pos = 0, sr = 48000, ph1 = 0, stepNow = 0;
    int delay = 0; uint32_t ctl = 0;
    Wobble wob;
    Biquad noiseHp, noiseLp;
    std::minstd_rand rng{ 12345 };
};

// ------------------------------------------------------------------ the shō
// One voice per pipe (a pipe can't sound twice), plus spares so a released pipe can ring out while it's replayed.
class Sho {
public:
    static constexpr int kVoices = 40;
    Settings set;
    bool flipBreath = true;
    std::shared_ptr<Bank> bank;   // set from the message thread under the plugin's lock
    void prepare(double rate) {
        if (rate != builtRate) { tables->build(rate); builtRate = rate; }
        sr = rate; for (auto& v : voices) v.kill(); heldCount = 0; breath = 1; pipeHeld = {}; heldByChord = {};
    }

    void pipeOn(int pipeIndex, float velocity, int delaySamples = 0) {
        if (pipeIndex < 0 || pipeIndex >= kPipes || pipes()[(size_t)pipeIndex].midi < 0) return;
        if (pipeHeld[(size_t)pipeIndex]) return;
        if (heldCount == 0 && flipBreath && everPlayed) breath = breath == 1 ? 2 : 1;   // a new breath each time the shō is lifted
        everPlayed = true;
        pipeHeld[(size_t)pipeIndex] = true; heldCount++;
        const int m = pipes()[(size_t)pipeIndex].midi;
        const Zone* z = bank ? bank->find(m, (int)std::lround(velocity * 127), breath) : nullptr;
        voiceFor().start(pipeIndex, m, velocity, z, breath, sr, ++stamp, delaySamples);
        publish();
    }
    void pipeOff(int pipeIndex) {
        if (pipeIndex < 0 || pipeIndex >= kPipes || !pipeHeld[(size_t)pipeIndex]) return;
        pipeHeld[(size_t)pipeIndex] = false; heldCount = std::max(0, heldCount - 1);
        for (auto& v : voices) if (v.active && v.held && v.pipe == pipeIndex) v.stop();
        publish();
    }
    // A chord: pipes it shares with the chord already sounding keep sounding (that's how a shō player moves).
    void chordOn(int c, float velocity) {
        if (c < 0 || c >= kChords) return;
        std::array<bool, kPipes> want{};
        for (int m : chords()[(size_t)c].midi) if (int p = pipeForMidi(m); p >= 0) want[(size_t)p] = true;
        for (int p = 0; p < kPipes; p++) if (pipeHeld[(size_t)p] && !want[(size_t)p] && heldByChord[(size_t)p]) { pipeOff(p); heldByChord[(size_t)p] = false; }
        // A player's fingers don't land at once: in real recordings a chord's pipes speak lowest first,
        // 60-170 ms apart (about half a second for a full aitake). New pipes only; held ones keep sounding.
        std::vector<int> fresh;
        for (int p = 0; p < kPipes; p++) if (want[(size_t)p] && !pipeHeld[(size_t)p]) fresh.push_back(p);
        std::sort(fresh.begin(), fresh.end(), [](int a, int b) { return pipes()[(size_t)a].midi < pipes()[(size_t)b].midi; });
        std::uniform_real_distribution<float> gap(0.06f, 0.17f);
        double at = 0;
        for (size_t i = 0; i < fresh.size(); i++) {
            if (i > 0) at += gap(rollRng) * set.roll * (fresh.size() > 3 ? 1.0f : 0.7f);
            pipeOn(fresh[i], velocity, (int)(at * sr)); heldByChord[(size_t)fresh[i]] = true;
        }
        chordNow.store(c);
    }
    void chordOff(int c) {
        if (c < 0 || c >= kChords || chordNow.load() != c) return;
        for (int p = 0; p < kPipes; p++) if (heldByChord[(size_t)p]) { heldByChord[(size_t)p] = false; pipeOff(p); }
        chordNow.store(-1);
    }
    void allOff() { for (int p = 0; p < kPipes; p++) { heldByChord[(size_t)p] = false; pipeOff(p); } chordNow.store(-1); }
    void render(float* L, float* R, int n) {
        for (auto& v : voices) {
            if (!v.active) continue;
            const float pan = v.pipe >= 0 ? 0.5f * std::sin(2 * kPi * v.pipe / kPipes) : 0;
            v.render(L, R, n, set, pan, *tables);
        }
        uint32_t sounding = 0;
        for (auto& v : voices) if (v.active && v.pipe >= 0) sounding |= 1u << v.pipe;
        soundingMask.store(sounding);
    }
    int breathNow() const { return breath; }
    // for the UI
    std::atomic<uint32_t> heldMask{ 0 }, soundingMask{ 0 };
    std::atomic<int> chordNow{ -1 };
private:
    Voice& voiceFor() {
        for (auto& v : voices) if (!v.active) return v;
        Voice* oldest = &voices[0];
        for (auto& v : voices) if (!v.held && v.age < oldest->age) oldest = &v;
        if (oldest->held) for (auto& v : voices) if (v.age < oldest->age) oldest = &v;
        return *oldest;
    }
    void publish() {
        uint32_t m = 0; for (int p = 0; p < kPipes; p++) if (pipeHeld[(size_t)p]) m |= 1u << p;
        heldMask.store(m);
    }
    std::array<Voice, kVoices> voices;
    std::array<bool, kPipes> pipeHeld{}, heldByChord{};
    int heldCount = 0, breath = 1; bool everPlayed = false;
    uint32_t stamp = 0;
    std::minstd_rand rollRng{ 777 };
    double sr = 48000, builtRate = 0;
    std::unique_ptr<ReedTables> tables = std::make_unique<ReedTables>();
};

// ------------------------------------------------------------------ naming recordings
// Reads a pitch out of a file name: "C#4", "Db3", "A-1", "sho_A4_v2_rr3", or a bare MIDI number ("069").
// Middle C is C4 (MIDI 60). Returns -1 if there is none.
inline int noteFromName(const std::string& s) {
    static const int base[7] = { 9, 11, 0, 2, 4, 5, 7 };   // A B C D E F G
    int found = -1;
    for (size_t i = 0; i < s.size(); i++) {
        char c = (char)std::toupper((unsigned char)s[i]);
        if (c < 'A' || c > 'G') continue;
        if (i > 0 && std::isalpha((unsigned char)s[i - 1])) continue;   // inside a word
        size_t j = i + 1; int acc = 0;
        if (j < s.size() && (s[j] == '#' || s[j] == 's')) { acc = 1; j++; }
        else if (j < s.size() && s[j] == 'b') { acc = -1; j++; }
        bool neg = false;
        if (j < s.size() && s[j] == '-') { neg = true; j++; }
        if (j >= s.size() || !std::isdigit((unsigned char)s[j])) continue;
        const int oct = s[j] - '0';
        if (j + 1 < s.size() && std::isdigit((unsigned char)s[j + 1])) continue;   // a number, not an octave
        found = (neg ? -oct : oct) * 12 + 12 + base[c - 'A'] + acc;
    }
    if (found >= 0) return found;
    // a bare MIDI number of 2-3 digits, in piano range
    for (size_t i = 0; i < s.size(); i++) {
        if (!std::isdigit((unsigned char)s[i]) || (i > 0 && std::isalnum((unsigned char)s[i - 1]))) continue;
        size_t j = i; int v = 0;
        while (j < s.size() && std::isdigit((unsigned char)s[j])) v = v * 10 + (s[j++] - '0');
        if (j - i >= 2 && j - i <= 3 && v >= 21 && v <= 108 && (j == s.size() || !std::isalnum((unsigned char)s[j]))) return v;
    }
    return -1;
}
// "_rr2" / "_take3" -> 2 / 3, "_v2" / "_vel3" -> layer, "_in" / "_out" -> breath
inline int tagNumber(const std::string& s, const char* tag) {
    std::string low = s; for (auto& c : low) c = (char)std::tolower((unsigned char)c);
    const std::string t(tag);
    for (size_t p = low.find(t); p != std::string::npos; p = low.find(t, p + 1)) {
        if (p > 0 && std::isalpha((unsigned char)low[p - 1])) continue;
        size_t j = p + t.size(); int v = 0; bool any = false;
        while (j < low.size() && std::isdigit((unsigned char)low[j])) { v = v * 10 + (low[j++] - '0'); any = true; }
        if (any) return v;
    }
    return 0;
}
inline int breathTag(const std::string& s) {
    std::string low = s; for (auto& c : low) c = (char)std::tolower((unsigned char)c);
    auto has = [&](const char* w) {
        const std::string t(w);
        for (size_t p = low.find(t); p != std::string::npos; p = low.find(t, p + 1)) {
            const bool l = p == 0 || !std::isalpha((unsigned char)low[p - 1]), r = p + t.size() >= low.size() || !std::isalpha((unsigned char)low[p + t.size()]);
            if (l && r) return true;
        }
        return false;
    };
    if (has("in") || has("inhale") || has("draw")) return 2;
    if (has("out") || has("exhale") || has("blow")) return 1;
    return 0;
}

} // namespace gk
