// LGN Pixel: an 8-bit lead synthesizer.
// Two chip channels per voice play stepped console waveforms (NES-style pulses at 12.5/25/50% duty, the 4-bit
// triangle, a stepped saw, Game Boy-style 32-step wavetables and LFSR noise). Every step edge is band-limited
// (polyBLEP), so the waves keep their stepped character without the high notes folding into mush.
// Motion runs on a console frame clock (50/60/120/240 Hz), the way tracker music is made: a fast chip arpeggio
// that fakes chords on one voice, duty-cycle sweeps, a pitch sweep on the attack, delayed vibrato, all optionally
// stepped per frame. Envelopes can step in 16 volume levels like the hardware.
// Playing: poly, mono or legato with glide, Chord Lock (one key plays a chord, fixed or in a key), and the Cascade
// arpeggiator, whose gate can run past the next step so notes overlap into a falling wash.
// Sound: console colour (Clean, NES, Game Boy, C64, Arcade), bit depth and sample-rate crush, a filter and drive.
// Effects: Twin (detuned doubler), a tempo-synced chip echo whose repeats degrade, reverb, width and a limiter.
#pragma once
#include "Common.h"
#include "Reverb.h"
#include <cstring>

namespace lgn {

namespace px {
constexpr int kTab = 32;            // every wave is 32 steps
constexpr int kVoices = 16;
constexpr int kCtl = 16;            // control-rate block, samples
inline double frac(double x) { return x - std::floor(x); }
inline double mtof(double m) { return 440.0 * std::pow(2.0, (m - 69.0) / 12.0); }

enum Wave { pulse12, pulse25, pulse50, triangle, saw, sine, organ, bell, reed, hollow, growl, noise, metal, waveCount };
inline const char* const* waveNames() { static const char* n[] = { "Pulse 12", "Pulse 25", "Pulse 50", "Triangle", "Saw", "Sine", "Organ", "Bell", "Reed", "Hollow", "Growl", "Noise", "Metal" }; return n; }
inline bool isPulse(int w) { return w >= pulse12 && w <= pulse50; }
inline bool isNoise(int w) { return w == noise || w == metal; }

// The 32-step tables, each with its mean removed (so a thin pulse has no DC) and scaled to about +-1.
struct Tables {
    float t[waveCount][kTab];
    Tables() {
        auto quant4 = [](double x) { return std::round(clampv(x, -1.0, 1.0) * 7.5 + 7.5); };   // 0..15
        for (int w = 0; w < waveCount; w++) {
            double v[kTab];
            for (int i = 0; i < kTab; i++) {
                const double x = 2 * kPi * (i + 0.5) / kTab;
                switch (w) {
                    case pulse12: v[i] = i < 4 ? 1 : -1; break;
                    case pulse25: v[i] = i < 8 ? 1 : -1; break;
                    case pulse50: v[i] = i < 16 ? 1 : -1; break;
                    case triangle: { const int k = i < 16 ? 15 - i : i - 16; v[i] = (k - 7.5) / 7.5; break; }          // the NES 4-bit triangle
                    case saw: v[i] = ((i / 2) - 7.5) / 7.5; break;                                                     // 16-level ramp
                    case sine: v[i] = (quant4(std::sin(x)) - 7.5) / 7.5; break;
                    case organ: v[i] = (quant4((std::sin(x) + 0.5 * std::sin(2 * x) + 0.33 * std::sin(3 * x) + 0.2 * std::sin(4 * x)) / 1.45) - 7.5) / 7.5; break;
                    case bell: v[i] = (quant4((std::sin(x) + 0.55 * std::sin(4 * x) + 0.3 * std::sin(7 * x)) / 1.45) - 7.5) / 7.5; break;
                    case reed: { double s = 0; for (int h = 1; h <= 7; h++) s += std::sin(h * x) / h * (h % 2 ? 1.0 : 0.55); v[i] = (quant4(s / 1.35) - 7.5) / 7.5; break; }
                    case hollow: v[i] = (quant4(0.55 * (i < 16 ? 1 : -1) + 0.45 * (i < 16 ? (i - 8) / -8.0 : (i - 24) / 8.0)) - 7.5) / 7.5; break;
                    case growl: v[i] = (quant4(std::sin(x + 1.7 * std::sin(x))) - 7.5) / 7.5; break;
                    default: v[i] = 0; break;   // noise channels do not read a table
                }
            }
            double m = 0; for (double a : v) m += a; m /= kTab;
            for (int i = 0; i < kTab; i++) t[w][i] = (float)(v[i] - m);
        }
    }
};
inline const Tables& tables() { static const Tables T; return T; }

// Band-limited playback of a 32-step table: each step edge gets a polyBLEP correction spread over the sample
// before and the sample after it, so the output runs one sample late.
struct StepOsc {
    double ph = 0; float held = 0;
    void reset(double p = 0) { ph = p; held = 0; }
    float next(const float* tab, double inc) {
        inc = std::min(inc, 0.45);
        const double p1 = ph + inc;
        int k = (int)(ph * kTab) + 1;
        float prev = tab[(k - 1) & (kTab - 1)], out = held, corr = 0;
        for (int guard = 0; guard < kTab + 1; guard++) {
            const double edge = (double)k / kTab;
            if (edge > p1) break;
            const float v = tab[k & (kTab - 1)], h = v - prev;
            if (h != 0.0f) { const float d = (float)((p1 - edge) / inc); out += h * d * d * 0.5f; corr -= h * (1 - d) * (1 - d) * 0.5f; }
            prev = v; k++;
        }
        ph = p1 >= 1.0 ? p1 - std::floor(p1) : p1;
        held = tab[(int)(ph * kTab) & (kTab - 1)] + corr;
        return out;
    }
};

// NES-style noise: a 15-bit LFSR clocked from the note. Long mode hisses; short mode (tap 6) loops and rings metallic.
struct ChipNoise {
    uint32_t reg = 1; double ph = 0; float out = 1;
    float next(double clockPerSample, bool shortMode) {
        ph += clockPerSample;
        int steps = 0;
        while (ph >= 1.0 && steps < 64) {
            ph -= 1.0; steps++;
            const uint32_t fb = (reg ^ (reg >> (shortMode ? 6 : 1))) & 1u;
            reg = (reg >> 1) | (fb << 14);
        }
        if (ph >= 1.0) ph -= std::floor(ph);
        out = (reg & 1u) ? 1.0f : -1.0f;
        return out * 0.7f;
    }
};

// Step lengths for the arpeggiator and the echo, in beats.
inline const std::vector<std::pair<const char*, double>>& divs() {
    static const std::vector<std::pair<const char*, double>> d = { { "1/64", 1.0 / 16 }, { "1/32", 0.125 }, { "1/16T", 1.0 / 6 }, { "1/16", 0.25 }, { "1/16D", 0.375 },
        { "1/8T", 1.0 / 3 }, { "1/8", 0.5 }, { "1/8D", 0.75 }, { "1/4T", 2.0 / 3 }, { "1/4", 1.0 }, { "1/4D", 1.5 }, { "1/2", 2.0 }, { "1 Bar", 4.0 } };
    return d;
}
inline const char* const* chordNames() { static const char* n[] = { "Off", "Major", "Minor", "7th", "Maj 7", "Min 7", "Sus 2", "Sus 4", "Power", "Add 9", "Min 9", "Octaves", "Key Triads", "Key 7ths" }; return n; }
constexpr int kChords = 14;
inline const std::vector<int>& chordShape(int c) {
    static const std::vector<std::vector<int>> s = { { 0 }, { 0, 4, 7 }, { 0, 3, 7 }, { 0, 4, 7, 10 }, { 0, 4, 7, 11 }, { 0, 3, 7, 10 }, { 0, 2, 7 }, { 0, 5, 7 },
        { 0, 7, 12 }, { 0, 4, 7, 14 }, { 0, 3, 7, 10, 14 }, { 0, 12 } };
    return s[(size_t)clampv(c, 0, (int)s.size() - 1)];
}
inline const char* const* chipArpNames() { static const char* n[] = { "Off", "Octave", "Fifth", "Power", "Major", "Minor", "Maj 7", "Min 7", "Sus 4", "Dim", "Trill", "2 Octaves" }; return n; }
constexpr int kChipArps = 12;
inline const std::vector<int>& chipArpShape(int c) {
    static const std::vector<std::vector<int>> s = { { 0 }, { 0, 12 }, { 0, 7 }, { 0, 7, 12 }, { 0, 4, 7 }, { 0, 3, 7 }, { 0, 4, 7, 11 }, { 0, 3, 7, 10 }, { 0, 5, 7 }, { 0, 3, 6 }, { 0, 2 }, { 0, 12, 24 } };
    return s[(size_t)clampv(c, 0, (int)s.size() - 1)];
}
inline const char* const* consoleNames() { static const char* n[] = { "Clean", "NES", "Game Boy", "C64", "Arcade" }; return n; }
// the first eight of the suite's scales
constexpr int kKeyScales = 8;
} // namespace px

struct PxChan { int wave = px::pulse50, octave = 0, semi = 0; double fine = 0, level = 1; int duty = 0; };

struct PixelParams {
    PxChan a, b{ px::pulse12, 0, 0, 8, 0, 0 };
    double split = 0.3;                                          // channel A leans left, B right
    double att = 0.002, dec = 0.3, sus = 0.7, rel = 0.12; bool steps = true; double vel = 0.5;
    int tick = 1; bool frameSteps = true;                        // frame clock: 0 50 Hz, 1 60 Hz, 2 120 Hz, 3 240 Hz
    int chipArp = 0, chipArpSpeed = 2, chipArpDir = 0;           // dir: 0 up, 1 down, 2 ping-pong
    int dutySpeed = 4;
    double sweep = 0, sweepTime = 0.08;                          // semitones the attack starts away from the note
    double vibDepth = 0, vibRate = 5.5, vibDelay = 0.25;          // depth in semitones
    int mode = 0; double glide = 0.06, bendRange = 2;           // mode: 0 poly, 1 mono, 2 legato
    int chord = 0, key = 0, scale = 0, voicing = 0;             // voicing: 0 close, 1 open, 2 wide
    int arp = 0, arpDiv = 3, arpOct = 1; double arpGate = 0.6, arpSwing = 0;   // arp: 0 off 1 up 2 down 3 up-down 4 random 5 played
    int console = 1; double bits = 16, rateHz = 48000; int fType = 0; double cutoff = 9000, res = 0.15, drive = 0;   // fType: 0 off 1 low 2 band 3 high
    double twin = 0, twinDetune = 0.5;
    double echoMix = 0, echoFb = 0.35; int echoDiv = 7; bool echoCrush = true, pingPong = true;
    double verbMix = 0, verbSize = 0.4, width = 1; bool limiter = true; double volumeDb = 0;
};

class PixelDsp {
public:
    struct View { int notes[px::kVoices]; int count = 0; int waveA = 0, waveB = 0; double env = 0; int arpStep = -1; };

    void prepare(double rate) {
        sr = rate;
        for (auto& v : voices) v = Voice{};
        for (auto& d : echo) d.prepare((int)(4.2 * sr) + 64);
        for (auto& d : twinLine) d.prepare((int)(0.05 * sr) + 64);
        verb.prepare(sr);
        volS.setTime(sr, 0.03); volS.reset(dbToGain(p.volumeDb));
        cutS.setTime(sr, 0.01); cutS.reset(p.cutoff);
        echoTimeS.setTime(sr, 0.15); echoTimeS.reset(echoSamples());
        keys.clear(); clock = 0; nextStep = 0; arpRunning = false;
        limGain = 1; limAtt = std::exp(-1.0 / (0.001 * sr));
        resetBus();
    }
    void set(const PixelParams& np) {
        const bool arpWas = p.arp > 0;
        p = np;
        if (arpWas && p.arp == 0) { releaseSource(kArpSrc); arpRunning = false; }
        if (!arpWas && p.arp > 0 && !keys.empty()) { releaseAllKeys(); arpStart(); }
    }
    void setTransport(double ppq, double tempo, bool playing) {
        bpm = clampv(tempo, 20.0, 400.0);
        hostPlaying = playing;
        if (playing) { clock = ppq; if (clock < lastBeat - 1e-6 || clock > nextStep + 8) resync = true; }
        blockSample = 0;
    }

    // ------------------------------------------------ MIDI
    void noteOn(int note, double velocity) {
        keys.erase(std::remove_if(keys.begin(), keys.end(), [&](const Key& k) { return k.note == note; }), keys.end());
        keys.push_back({ note, clampv(velocity, 0.0, 1.0) });
        lastVel = keys.back().vel;
        if (p.arp > 0) { if (!arpRunning) arpStart(); return; }
        if (p.mode == 0) { for (int n : expand(note)) startVoice(n, lastVel, note); return; }
        monoTo(keys.back(), true);
    }
    void noteOff(int note) {
        const auto it = std::find_if(keys.begin(), keys.end(), [&](const Key& k) { return k.note == note; });
        if (it == keys.end()) return;
        const bool wasLast = &*it == &keys.back();
        keys.erase(it);
        if (p.arp > 0) { if (keys.empty()) arpRunning = false; return; }
        if (p.mode == 0) { releaseSource(note); return; }
        if (keys.empty()) releaseSource(kMonoSrc);
        else if (wasLast) monoTo(keys.back(), false);
    }
    void pitchBend(double v) { bend = clampv(v, -1.0, 1.0); }
    void modWheel(double v) { wheel = clampv(v, 0.0, 1.0); }
    // every note lets go through its normal release (cutting them dead would click)
    void allNotesOff() { keys.clear(); arpRunning = false; for (auto& v : voices) release(v); }

    // ------------------------------------------------ audio
    void process(float* L, float* R, int n) {
        std::fill(L, L + n, 0.0f); std::fill(R, R + n, 0.0f);
        const auto& T = px::tables();
        // channel pans: A leans left by split, B right (equal power)
        const double panA = -p.split, panB = p.split;
        const float gAL = (float)std::sqrt(0.5 * (1 - panA)), gAR = (float)std::sqrt(0.5 * (1 + panA));
        const float gBL = (float)std::sqrt(0.5 * (1 - panB)), gBR = (float)std::sqrt(0.5 * (1 + panB));
        for (int i0 = 0; i0 < n; i0 += px::kCtl) {
            const int m = std::min(px::kCtl, n - i0);
            // the arpeggiator runs sample-accurate on the beat clock
            for (int i = 0; i < m; i++) { arpTick(); beatAdvance(); }
            std::fill(osL.begin(), osL.begin() + 2 * m, 0.0f); std::fill(osR.begin(), osR.begin() + 2 * m, 0.0f);
            for (auto& v : voices) {
                if (!v.on) continue;
                control(v, m);
                const float* ta = T.t[v.waveA]; const float* tb = T.t[v.waveB];
                const bool na = px::isNoise(v.waveA), nb = px::isNoise(v.waveB);
                const float la = (float)p.a.level, lb = (float)p.b.level;
                // the oscillators run at twice the rate; one decimator for the whole mix removes what is left of aliasing
                for (int i = 0; i < m; i++) {
                    const double g = envStep(v);
                    if (g <= 0 && v.stage == 4) { v.on = false; break; }
                    const float ag = (float)(g * v.velGain * 0.3);
                    for (int j = 0; j < 2; j++) {
                        float sa = 0, sb = 0;
                        if (la > 0) sa = na ? v.nA.next(v.clkA, v.waveA == px::metal) : v.oA.next(ta, v.incA);
                        if (lb > 0) sb = nb ? v.nB.next(v.clkB, v.waveB == px::metal) : v.oB.next(tb, v.incB);
                        sa *= la * ag; sb *= lb * ag;
                        osL[(size_t)(2 * i + j)] += sa * gAL + sb * gBL; osR[(size_t)(2 * i + j)] += sa * gAR + sb * gBR;
                    }
                }
            }
            for (int i = 0; i < m; i++) {
                L[i0 + i] = (float)downL.downsample(osL[(size_t)(2 * i)], osL[(size_t)(2 * i + 1)]);
                R[i0 + i] = (float)downR.downsample(osR[(size_t)(2 * i)], osR[(size_t)(2 * i + 1)]);
            }
        }
        bus(L, R, n);
        blockSample += n;
    }

    View view() const {
        View w; int best = -1; double bestAge = 1e9;
        for (auto& v : voices) if (v.on && v.stage < 3) {
            if (w.count < px::kVoices) w.notes[w.count++] = (int)std::lround(v.target);
            if (v.age < bestAge) { bestAge = v.age; best = (int)(&v - voices.data()); }
        }
        if (best >= 0) { const auto& v = voices[(size_t)best]; w.waveA = v.waveA; w.waveB = v.waveB; w.env = v.env; }
        else { w.waveA = p.a.wave; w.waveB = p.b.wave; }
        w.arpStep = arpRunning ? arpIdx : -1;
        return w;
    }
    double echoSamples() const { return clampv(px::divs()[(size_t)clampv(p.echoDiv, 0, (int)px::divs().size() - 1)].second * 60.0 / bpm, 0.02, 4.0) * sr; }

    // which notes Chord Lock plays for a key
    std::vector<int> expand(int note) const {
        std::vector<int> out;
        if (p.chord <= 0) { out.push_back(note); return out; }
        if (p.chord >= 12) {   // in key: stack thirds of the scale on the key's degree (the key snaps down into the scale)
            const int mask = scales()[(size_t)clampv(p.scale, 0, px::kKeyScales - 1)].mask;
            std::vector<int> deg; for (int s = 0; s < 12; s++) if (mask & (1 << s)) deg.push_back(s);
            if (deg.empty()) deg.push_back(0);
            const int rel = ((note - p.key) % 12 + 12) % 12;
            int idx = 0; for (int k = 0; k < (int)deg.size(); k++) if (deg[(size_t)k] <= rel) idx = k;
            const int base = note - (rel - deg[(size_t)idx]);
            const int count = p.chord == 13 ? 4 : 3, D = (int)deg.size();
            for (int c = 0; c < count; c++) {
                const int j = idx + 2 * c;
                out.push_back(base - deg[(size_t)idx] + deg[(size_t)(j % D)] + 12 * (j / D));
            }
        } else for (int iv : px::chordShape(p.chord)) out.push_back(note + iv);
        if (out.size() >= 3 && p.voicing == 1) out[1] += 12;                       // open: the second note up an octave
        if (out.size() >= 2 && p.voicing == 2) out.insert(out.begin(), out[0] - 12); // wide: add the root an octave down
        for (auto& o : out) o = clampv(o, 0, 127);
        return out;
    }

private:
    struct Key { int note; double vel; };
    static constexpr int kMonoSrc = -1000, kArpSrc = -2000;
    struct Voice {
        bool on = false; int stage = 4; int src = 0; int64_t order = 0;
        double target = 60, pitch = 60, vel = 1, velGain = 1, env = 0, relFrom = 0, age = 0, gainS = 0;
        double tickPh = 0; int ticks = 0, arpI = 0, dutyI = 0, dutyDir = 1; double frameMod = 0, vibPh = 0;
        int waveA = px::pulse50, waveB = px::pulse12; int64_t offIn = -1;
        double incA = 0, incB = 0, clkA = 0, clkB = 0;
        px::StepOsc oA, oB; px::ChipNoise nA, nB;
    };

    // ------------------------------------------------ voices
    Voice& freeVoice() {
        Voice* best = nullptr;
        for (auto& v : voices) if (!v.on) return v;
        for (auto& v : voices) if (v.stage == 3 && (!best || v.order < best->order)) best = &v;
        if (best) return *best;
        for (auto& v : voices) if (!best || v.order < best->order) best = &v;
        return *best;
    }
    void trigger(Voice& v, int note, double velocity, int src, bool keepPitch) {
        const bool wasOn = v.on && v.stage < 4;
        const double from = v.pitch;
        v.on = true; v.stage = 0; v.src = src; v.order = ++orderCounter; v.target = note; v.vel = velocity;
        v.velGain = 1.0 - p.vel * (1.0 - velocity);
        v.pitch = (keepPitch && wasOn) ? from : (double)note;
        if (!wasOn) { v.env = 0; v.gainS = 0; }
        v.relFrom = 0; v.age = 0; v.tickPh = 0; v.ticks = 0; v.arpI = 0; v.dutyI = 0; v.dutyDir = 1; v.frameMod = p.sweep; v.vibPh = 0; v.offIn = -1;
        if (!wasOn) { v.oA.reset(0); v.oB.reset(0); }
        v.waveA = p.a.wave; v.waveB = p.b.wave;
    }
    void startVoice(int note, double velocity, int src) {
        // the same note from the same key retriggers its own voice
        for (auto& v : voices) if (v.on && v.stage < 4 && v.src == src && (int)std::lround(v.target) == note) { trigger(v, note, velocity, src, false); return; }
        trigger(freeVoice(), note, velocity, src, false);
    }
    // mono and legato: one group of voices (one per chord note) that glides from key to key
    void monoTo(const Key& k, bool fresh) {
        const auto notes = expand(k.note);
        std::vector<Voice*> group;
        for (auto& v : voices) if (v.on && v.stage < 3 && v.src == kMonoSrc) group.push_back(&v);
        std::sort(group.begin(), group.end(), [](Voice* a, Voice* b) { return a->target < b->target; });
        const bool legato = p.mode == 2 && !group.empty();
        for (size_t i = 0; i < notes.size(); i++) {
            if (i < group.size()) {
                auto& v = *group[i];
                if (legato || !fresh) { v.target = notes[i]; if (p.glide <= 0.0005) v.pitch = v.target; v.src = kMonoSrc; if (fresh) v.vel = k.vel; }
                else { trigger(v, notes[i], k.vel, kMonoSrc, true); }
            } else {
                auto& v = freeVoice();
                trigger(v, notes[i], k.vel, kMonoSrc, false);
                if (!group.empty() && p.glide > 0.0005) v.pitch = group.back()->pitch;
            }
        }
        for (size_t i = notes.size(); i < group.size(); i++) release(*group[i]);
        if (p.glide <= 0.0005) for (auto& v : voices) if (v.src == kMonoSrc) v.pitch = v.target;
    }
    void release(Voice& v) { if (v.on && v.stage < 3) { v.stage = 3; v.relFrom = v.env; } }
    void releaseSource(int src) { for (auto& v : voices) if (v.src == src) release(v); }
    void releaseAllKeys() { for (auto& v : voices) if (v.src != kArpSrc) release(v); }

    double envStep(Voice& v) {
        switch (v.stage) {
            case 0: v.env += 1.0 / (std::max(p.att, 0.0005) * sr); if (v.env >= 1) { v.env = 1; v.stage = 1; } break;
            case 1: v.env -= (1.0 - p.sus) / (std::max(p.dec, 0.001) * sr); if (v.env <= p.sus) { v.env = p.sus; v.stage = 2; } break;
            case 2: v.env = p.sus; break;
            case 3: v.env -= std::max(v.relFrom, 0.05) / (std::max(p.rel, 0.002) * sr); if (v.env <= 0) { v.env = 0; v.stage = 4; } break;
            default: v.env = 0; break;
        }
        if (v.offIn > 0 && --v.offIn == 0) release(v);
        double g = v.env;
        if (p.steps) g = std::ceil(g * 15.0 - 1e-9) / 15.0;   // 16 volume levels, like the hardware
        // a short smoother keeps the steps from clicking while keeping their staircase
        v.gainS += (g - v.gainS) * smoothK;
        return v.stage == 4 && v.gainS < 1e-4 ? 0.0 : v.gainS;
    }

    void onTick(Voice& v) {
        v.ticks++;
        const int as = std::max(1, p.chipArpSpeed);
        if (p.chipArp > 0 && v.ticks % as == 0) v.arpI++;
        if (v.ticks % std::max(1, p.dutySpeed) == 0) v.dutyI++;
        v.frameMod = pitchMod(v);
    }
    double pitchMod(const Voice& v) const {
        double m = 0;
        if (std::abs(p.sweep) > 1e-6 && v.age < p.sweepTime) m += p.sweep * (1.0 - v.age / std::max(p.sweepTime, 1e-3));
        const double depth = p.vibDepth + wheel * 0.6;
        if (depth > 1e-6 && v.age > p.vibDelay) m += depth * std::min(1.0, (v.age - p.vibDelay) / 0.2) * std::sin(2 * kPi * v.vibPh);
        return m;
    }
    static int dutyWave(int base, int motion, int step) {
        if (motion <= 0 || !px::isPulse(base)) return base;
        static const int up[3] = { px::pulse12, px::pulse25, px::pulse50 };
        const int start = base - px::pulse12;
        switch (motion) {
            case 1: return up[(start + step) % 3];
            case 2: return up[((start - step) % 3 + 3) % 3];
            case 3: { const int seq[4] = { 0, 1, 2, 1 }; return up[seq[(start + step) % 4]]; }
            default: { uint32_t h = (uint32_t)step * 2654435761u + (uint32_t)start * 40503u; return up[(h >> 16) % 3]; }
        }
    }
    void control(Voice& v, int m) {
        const double dt = m / sr;
        static const double tickHz[4] = { 50, 60, 120, 240 };
        v.tickPh += dt * tickHz[clampv(p.tick, 0, 3)];
        while (v.tickPh >= 1.0) { v.tickPh -= 1.0; onTick(v); }
        v.age += dt;
        v.vibPh = px::frac(v.vibPh + dt * p.vibRate);
        // glide: exponential, about the set time to arrive
        if (p.glide > 0.0005) v.pitch += (v.target - v.pitch) * (1.0 - std::exp(-dt * 4.0 / p.glide));
        else v.pitch = v.target;
        const double mod = p.frameSteps ? v.frameMod : pitchMod(v);
        double arpSt = 0;
        if (p.chipArp > 0) {
            const auto& s = px::chipArpShape(p.chipArp); const int L = (int)s.size();
            int i = v.arpI;
            if (p.chipArpDir == 1) i = L - 1 - (i % L);
            else if (p.chipArpDir == 2 && L > 1) { const int per = 2 * L - 2; const int k = i % per; i = k < L ? k : per - k; }
            arpSt = s[(size_t)(((i % L) + L) % L)];
        }
        const double pitch = v.pitch + mod + arpSt + bend * p.bendRange;
        v.waveA = dutyWave(p.a.wave, p.a.duty, v.dutyI); v.waveB = dutyWave(p.b.wave, p.b.duty, v.dutyI);
        const double fa = px::mtof(pitch + 12 * p.a.octave + p.a.semi + p.a.fine / 100.0), fb = px::mtof(pitch + 12 * p.b.octave + p.b.semi + p.b.fine / 100.0);
        const double sr2 = 2 * sr;
        v.incA = fa / sr2; v.incB = fb / sr2;
        // noise is clocked 16x the note, so it moves with the keys like the NES noise periods
        v.clkA = std::min(fa * 16.0, sr2) / sr2; v.clkB = std::min(fb * 16.0, sr2) / sr2;
    }

    // ------------------------------------------------ Cascade arpeggiator
    double stepBeats() const { return px::divs()[(size_t)clampv(p.arpDiv, 0, (int)px::divs().size() - 1)].second; }
    double stepStart(int64_t k) const { return k * stepBeats() + ((k & 1) ? p.arpSwing * 0.33 * stepBeats() : 0.0); }
    double beatNow() const { return clock; }
    void beatAdvance() { clock += bpm / 60.0 / sr; }
    void arpStart() {
        if (!hostPlaying) clock = 0;
        stepK = (int64_t)std::floor(clock / stepBeats() + 1e-9);
        arpIdx = 0; arpRunning = true;
        fireArp();
        nextStep = stepStart(stepK + 1); lastBeat = clock; resync = false;
    }
    void arpTick() {
        if (!arpRunning || p.arp == 0) return;
        if (resync) { stepK = (int64_t)std::floor(clock / stepBeats()) - 1; nextStep = stepStart(stepK + 1); resync = false; }
        lastBeat = clock;
        if (clock >= nextStep) { stepK++; fireArp(); nextStep = stepStart(stepK + 1); }
    }
    std::vector<int> arpPool() const {
        std::vector<int> pool;
        for (auto& k : keys) for (int n : expand(k.note)) if (std::find(pool.begin(), pool.end(), n) == pool.end()) pool.push_back(n);
        if (p.arp != 5) std::sort(pool.begin(), pool.end());
        std::vector<int> seq;
        for (int o = 0; o < clampv(p.arpOct, 1, 4); o++) for (int n : pool) if (n + 12 * o <= 127) seq.push_back(n + 12 * o);
        return seq;
    }
    void fireArp() {
        if (keys.empty()) { arpRunning = false; return; }
        const auto seq = arpPool(); const int m = (int)seq.size();
        if (m == 0) return;
        int note;
        switch (p.arp) {
            case 2: note = seq[(size_t)(m - 1 - arpIdx % m)]; break;
            case 3: { if (m == 1) { note = seq[0]; break; } const int per = 2 * m - 2, k = arpIdx % per; note = seq[(size_t)(k < m ? k : per - k)]; break; }
            case 4: { rng = rng * 1664525u + 1013904223u; note = seq[(size_t)((rng >> 8) % (uint32_t)m)]; break; }
            default: note = seq[(size_t)(arpIdx % m)]; break;
        }
        arpIdx++;
        const double gateBeats = stepBeats() * clampv(p.arpGate, 0.05, 8.0);
        const int64_t len = std::max<int64_t>(16, (int64_t)(gateBeats * 60.0 / bpm * sr));
        if (p.mode == 0) {
            auto& v = freeVoice(); trigger(v, note, lastVel, kArpSrc, false); v.offIn = len;
        } else {
            // mono arp: one voice that glides (legato keeps the envelope going)
            Voice* mv = nullptr;
            for (auto& v : voices) if (v.on && v.stage < 3 && v.src == kArpSrc) { mv = &v; break; }
            if (mv && p.mode == 2) { mv->target = note; if (p.glide <= 0.0005) mv->pitch = note; mv->offIn = len; }
            else { auto& v = mv ? *mv : freeVoice(); trigger(v, note, lastVel, kArpSrc, mv != nullptr); v.offIn = len; }
        }
    }

    // ------------------------------------------------ bus: console, crush, filter, drive, effects
    void resetBus() {
        for (int c = 0; c < 2; c++) { hp1[c] = 0; hpx[c] = 0; for (auto& f : conLp[c]) f.reset(); flt[c].reset(); holdV[c] = 0; for (auto& f : echoLp[c]) f.reset(); echoHp[c].reset(); }
        downL.reset(); downR.reset(); dc1[0] = dc1[1] = dcx[0] = dcx[1] = 0; dcA = std::exp(-2 * kPi * 8.0 / sr);
        holdPh = 1; for (auto& d : echo) d.reset(); for (auto& d : twinLine) d.reset(); verb.reset(); twinPh = 0; filterCounter = 0;
        smoothK = 1.0 - std::exp(-1.0 / (0.0004 * sr));
    }
    static double softClip(double x) {
        const double a = std::abs(x), k = 0.75, room = 0.99 - k;
        if (a <= k) return x;
        return std::copysign(k + room * std::tanh((a - k) / room), x);
    }
    void updateFilters() {
        const int con = clampv(p.console, 0, 4);
        const double lpHz[5] = { 20000, 14000, 9500, 7000, 11000 }, hpHz[5] = { 5, 90, 60, 25, 40 };
        hpA = std::exp(-2 * kPi * hpHz[con] / sr);
        for (int c = 0; c < 2; c++) {
            conLp[c][0].set(Svf::lowpass, sr, std::min(lpHz[con], sr * 0.45), con == 3 ? 0.95 : 0.707);
            conLp[c][1].set(Svf::lowpass, sr, std::min(lpHz[con] * 1.3, sr * 0.45), 0.6);
            const double cut = cutS.y;
            const Svf::Type ft = p.fType == 2 ? Svf::bandpass : p.fType == 3 ? Svf::highpass : Svf::lowpass;
            flt[c].set(ft, sr, clampv(cut, 20.0, sr * 0.45), 0.5 + 12.0 * p.res * p.res);
            echoLp[c][0].set(Svf::lowpass, sr, p.echoCrush ? 3800 : 7000, 0.6);
            echoLp[c][1].set(Svf::lowpass, sr, p.echoCrush ? 5000 : 9000, 0.6);
            echoHp[c].set(Svf::highpass, sr, 180, 0.6);
        }
    }
    void bus(float* L, float* R, int n) {
        const int con = clampv(p.console, 0, 4);
        // console bit depth and rate floor (Arcade: an 8-bit, 22 kHz DAC), then the user's crush on top
        const double bits = std::min(p.bits, con == 4 ? 8.0 : 16.0);
        const double rate = std::min(p.rateHz, con == 4 ? 22050.0 : sr);
        const bool crushBits = bits < 15.9, crushRate = rate < sr - 1;
        const double q = std::pow(2.0, bits - 1);
        const double holdInc = rate / sr;
        const double driveG = 1.0 + p.drive * 6.0;
        for (int i = 0; i < n; i++) {
            if ((filterCounter++ & 31) == 0) { cutS.next(p.cutoff); updateFilters(); } else cutS.next(p.cutoff);
            double x[2] = { L[i], R[i] };
            for (int c = 0; c < 2; c++) {
                double s = x[c];
                // console colour
                if (con == 1) s = s * 1.2 / (1.0 + 0.35 * std::abs(s));          // the 2A03's non-linear mixer squashes loud sums
                else if (con == 3) s = std::tanh(s * 1.5) / 1.5 * 1.15;           // SID warmth
                else if (con == 2) s = s * 1.1;
                if (con > 0) {
                    const double y = s - hpx[c] + hpA * hp1[c]; hpx[c] = s; hp1[c] = y; s = y;   // DC-blocking high-pass (the output capacitor)
                    s = conLp[c][0].process(s); if (con == 2 || con == 3) s = conLp[c][1].process(s);
                }
                x[c] = s;
            }
            if (crushRate) {
                holdPh += holdInc;
                if (holdPh >= 1.0) { holdPh -= std::floor(holdPh); holdV[0] = x[0]; holdV[1] = x[1]; }
                x[0] = holdV[0]; x[1] = holdV[1];
            }
            for (int c = 0; c < 2; c++) {
                double s = x[c];
                if (crushBits) s = std::round(s * q) / q;
                if (p.fType > 0) s = flt[c].process(s);
                if (p.drive > 0.001) s = std::tanh(s * driveG) / std::sqrt(driveG);
                { const double y = s - dcx[c] + dcA * dc1[c]; dcx[c] = s; dc1[c] = y; s = y; }   // drive and crush can leave DC: block it
                x[c] = s;
            }
            L[i] = (float)x[0]; R[i] = (float)x[1];
        }
        // Twin: a detuned double on each side (vibrato-free chorus, pitch held by opposite modulation)
        if (p.twin > 0.001) {
            const double rate = 0.15 + 1.6 * p.twinDetune;
            const double depth = (0.0008 + 0.004 * p.twinDetune) * sr;
            for (int i = 0; i < n; i++) {
                twinPh = px::frac(twinPh + rate / sr);
                const double mid = 0.5 * (L[i] + R[i]);
                for (int c = 0; c < 2; c++) {
                    twinLine[c].push((float)mid);
                    const double ph = twinPh + (c ? 0.5 : 0.0);
                    const double tri = 1.0 - 4.0 * std::abs(px::frac(ph) - 0.5);
                    const double d = 0.012 * sr + depth * tri;
                    const double wet = twinLine[c].read(d);
                    (c == 0 ? L[i] : R[i]) += (float)(wet * p.twin * 0.9);
                }
            }
        }
        // chip echo: repeats lose bits and top end as they fade
        if (p.echoMix > 0.001 || !echoClear) {
            const double fb = clampv(p.echoFb, 0.0, 0.95);
            for (int i = 0; i < n; i++) {
                const double d = std::max(4.0, echoTimeS.next(echoSamples()));
                double y[2] = { echo[0].read(d), echo[1].read(d) };
                for (int c = 0; c < 2; c++) {
                    double s = echoHp[c].process(echoLp[c][1].process(echoLp[c][0].process(y[c])));
                    if (p.echoCrush) s = std::round(s * 48.0) / 48.0;
                    y[c] = s;
                }
                const double inL = L[i], inR = R[i];
                if (p.pingPong) { echo[0].push((float)(0.5 * (inL + inR) + y[1] * fb)); echo[1].push((float)(y[0] * fb)); }
                else { echo[0].push((float)(inL + y[0] * fb)); echo[1].push((float)(inR + y[1] * fb)); }
                L[i] = (float)(inL + y[0] * p.echoMix); R[i] = (float)(inR + y[1] * p.echoMix);
            }
            echoClear = p.echoMix <= 0.001;
            if (echoClear) for (auto& e : echo) e.reset();
        }
        float* ch[2] = { L, R };
        if (p.verbMix > 0.001) {
            VerbParams vp; vp.mix = p.verbMix; vp.sizePct = 20 + 80 * p.verbSize; vp.decayS = 0.5 + 5.0 * p.verbSize * p.verbSize; vp.lowCutHz = 200; vp.dampHz = 6500; vp.preMs = 10;
            vp.character = p.verbSize > 0.6 ? VerbDsp::hall : VerbDsp::plate;
            verb.set(vp); verb.process(ch, 2, n); verbClear = false;
        } else if (!verbClear) { verb.reset(); verbClear = true; }
        // width, volume, limiter
        const double ceil = dbToGain(-0.5), rel = std::exp(-1.0 / (0.08 * sr));
        for (int i = 0; i < n; i++) {
            const double m = 0.5 * (L[i] + R[i]), s = 0.5 * (L[i] - R[i]) * p.width;
            double l = m + s, r = m - s;
            const double v = volS.next(dbToGain(p.volumeDb));
            l *= v; r *= v;
            if (p.limiter) {
                const double pk = std::max(std::abs(l), std::abs(r));
                const double want = pk > ceil ? ceil / pk : 1.0;
                limGain = want < limGain ? want + (limGain - want) * limAtt : 1 + (limGain - 1) * rel;
                limGain = std::min(limGain, 1.0);
                l = softClip(l * limGain); r = softClip(r * limGain);
            }
            L[i] = (float)l; R[i] = (float)r;
        }
    }

    PixelParams p; double sr = 48000, bpm = 120;
    std::array<Voice, px::kVoices> voices{}; int64_t orderCounter = 0;
    std::vector<Key> keys; double lastVel = 0.8, bend = 0, wheel = 0, smoothK = 0.05;
    // arp clock
    double clock = 0, nextStep = 0, lastBeat = 0; int64_t stepK = 0; int arpIdx = 0; bool arpRunning = false, hostPlaying = false, resync = false; uint32_t rng = 12345; int64_t blockSample = 0;
    // bus
    double hp1[2]{}, hpx[2]{}, hpA = 0.99, dc1[2]{}, dcx[2]{}, dcA = 0.999, holdV[2]{}, holdPh = 1, twinPh = 0, limGain = 1, limAtt = 0.9; uint32_t filterCounter = 0;
    Svf conLp[2][2], flt[2], echoLp[2][2], echoHp[2];
    std::array<DelayLine, 2> echo, twinLine; bool echoClear = true, verbClear = true;
    VerbDsp verb; Smooth volS, cutS, echoTimeS;
    Oversampler2x downL, downR; std::array<float, 2 * px::kCtl> osL{}, osR{};
};

} // namespace lgn
