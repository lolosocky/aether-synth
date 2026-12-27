// LGN Motion: automation as an instrument.
//
// Eight lanes, each a drawable curve that drives one of 23 effect targets (volume, pan, width, filters, vowel,
// drive, crush, phaser, flanger, chorus, ring, comb, pitch, tape speed, stutter, reverse, delay and reverb throws,
// dry/wet). A lane can loop with the song, play once at a bar (an automation clip that lives inside the plugin),
// follow held MIDI notes, or fire on every hit of the input.
// On top of the lanes sit twenty Moves: one-shot performance gestures (tape stop, stutter roll, filter dive,
// throws...) played from pads, piano-roll notes or one automatable parameter, quantised to the grid.
// An XY pad drives any two targets live, and everything it does is kept in a history so the last bars of a
// performance can be caught into lanes after the fact.
// Plain C++ (no JUCE) so it can be tested on its own.
#pragma once
#include "Common.h"
#include "Mod.h"
#include "Delay.h"
#include "Reverb.h"
#include <string>
#include <functional>
#include <atomic>
#include <cstdio>

namespace lgn::motion {

// ------------------------------------------------------------------ targets
enum Target { tVolume, tPan, tWidth, tLowpass, tHighpass, tReso, tBandpass, tVowel, tDrive, tCrush, tDownsample,
              tPhaser, tFlanger, tChorus, tRing, tComb, tPitch, tTape, tStutter, tReverse, tDelay, tReverb, tMix, tCount };

struct TargetInfo { const char* name; double neutral, lo, hi; bool multiply; };
inline const TargetInfo& info(int t) {
    // neutral: the value that leaves the sound untouched; lo/hi: a sensible default lane range
    static const TargetInfo k[tCount] = {
        { "Volume",      1.0, 0.0, 1.0, true },
        { "Pan",         0.5, 0.1, 0.9, false },
        { "Width",       0.5, 0.0, 1.0, false },
        { "Low-pass",    1.0, 0.35, 1.0, false },
        { "High-pass",   0.0, 0.0, 0.6, false },
        { "Resonance",   0.2, 0.2, 0.7, false },
        { "Band-pass",   0.0, 0.25, 0.8, false },
        { "Vowel",       0.0, 0.05, 1.0, false },
        { "Drive",       0.0, 0.0, 0.6, false },
        { "Bitcrush",    0.0, 0.0, 0.75, false },
        { "Downsample",  0.0, 0.0, 0.6, false },
        { "Phaser",      0.0, 0.0, 0.8, false },
        { "Flanger",     0.0, 0.0, 0.8, false },
        { "Chorus",      0.0, 0.0, 0.8, false },
        { "Ring Mod",    0.0, 0.0, 0.6, false },
        { "Comb",        0.0, 0.0, 0.7, false },
        { "Pitch",       0.5, 0.5, 0.25, false },
        { "Tape Speed",  1.0, 1.0, 0.0, false },
        { "Stutter",     0.0, 0.0, 0.4, false },
        { "Reverse",     0.0, 0.0, 0.6, false },
        { "Delay Throw", 0.0, 0.0, 0.8, false },
        { "Reverb Throw",0.0, 0.0, 0.8, false },
        { "Dry/Wet",     1.0, 0.0, 1.0, true },
    };
    return k[clampv(t, 0, (int)tCount - 1)];
}
inline const char* const kStutterNames[6] = { "1/4", "1/8", "1/16", "1/32", "1/64", "1/128" };
inline int stutterIndex(double v) { return v <= 0.02 ? -1 : std::min(5, (int)(v * 6.0)); }
inline double stutterValue(int idx) { return (idx + 0.5) / 6.0; }

// A readable description of a target value (for the editor's labels).
inline std::string describe(int t, double v) {
    char b[48];
    auto hz = [&](double f) { if (f >= 1000) std::snprintf(b, sizeof b, "%.1fk", f / 1000); else std::snprintf(b, sizeof b, "%.0f Hz", f); return std::string(b); };
    switch (t) {
        case tVolume: case tMix: std::snprintf(b, sizeof b, "%.0f%%", v * 100); return b;
        case tPan: if (std::abs(v - 0.5) < 0.01) return "C"; std::snprintf(b, sizeof b, "%.0f%s", std::abs(v - 0.5) * 200, v < 0.5 ? "L" : "R"); return b;
        case tWidth: std::snprintf(b, sizeof b, "%.0f%%", v * 200); return b;
        case tLowpass: return v >= 0.995 ? "open" : hz(20 * std::pow(1000.0, v));
        case tHighpass: return v <= 0.005 ? "open" : hz(20 * std::pow(1000.0, v));
        case tBandpass: return v <= 0.005 ? "off" : hz(150 * std::pow(60.0, v));
        case tVowel: { if (v <= 0.005) return "off"; const char* vw[] = { "A", "E", "I", "O", "U" }; return vw[std::min(4, (int)std::lround(v * 4))]; }
        case tPitch: std::snprintf(b, sizeof b, "%+.1f st", (v - 0.5) * 24); return b;
        case tTape: std::snprintf(b, sizeof b, "%.0f%% speed", v * 100); return b;
        case tStutter: { const int i = stutterIndex(v); return i < 0 ? "off" : kStutterNames[i]; }
        case tReverse: if (v <= 0.5) return "off"; std::snprintf(b, sizeof b, "%.1fx back", 1 + (v - 0.5) * 6); return b;
        case tRing: return v <= 0.005 ? "off" : hz(30 * std::pow(70.0, v));
        case tComb: return v <= 0.005 ? "off" : hz(80 * std::pow(30.0, v));
        default: std::snprintf(b, sizeof b, "%.0f%%", v * 100); return b;
    }
}

// ------------------------------------------------------------------ curves
// Points across one cycle (x 0..1, y 0..1) with a tension per segment (the bend from this point to the next,
// -1..1, 0 straight). Two points at the same x make a jump.
struct Curve {
    static constexpr int kMax = 128;
    struct Pt { float x = 0, y = 0, t = 0; };
    std::array<Pt, kMax> p{}; int n = 0;
    void clear() { n = 0; }
    bool add(double x, double y, double t = 0) { if (n >= kMax) return false; p[(size_t)n++] = { (float)clampv(x, 0.0, 1.0), (float)clampv(y, 0.0, 1.0), (float)clampv(t, -1.0, 1.0) }; return true; }
    static double bend(double u, double t) {
        if (std::abs(t) < 1e-4) return u;
        return t > 0 ? std::pow(u, 1.0 + t * 5.0) : 1.0 - std::pow(1.0 - u, 1.0 - t * 5.0);
    }
    double eval(double x, int& hint) const {
        if (n == 0) return 0;
        if (x <= p[0].x) return p[0].y;
        if (x >= p[(size_t)n - 1].x) return p[(size_t)n - 1].y;
        int i = clampv(hint, 0, n - 2);
        if (p[(size_t)i].x > x) i = 0;
        while (i < n - 2 && p[(size_t)i + 1].x <= x) i++;
        hint = i;
        const auto& a = p[(size_t)i]; const auto& b = p[(size_t)i + 1];
        if (b.x - a.x < 1e-9) return b.y;
        return a.y + (b.y - a.y) * bend((x - a.x) / (b.x - a.x), a.t);
    }
    double eval(double x) const { int h = 0; return eval(x, h); }
    // keep points sorted by x (stable, so jumps keep their order)
    void sort() { std::stable_sort(p.begin(), p.begin() + n, [](const Pt& a, const Pt& b) { return a.x < b.x; }); }
    // make the curve flat at y between a and b (a pencil stroke), keeping the rest of the curve as it was
    void setFlat(double a, double b, double y) {
        if (b <= a) return;
        const double yl = eval(a - 1e-7), yr = eval(b + 1e-7);
        Curve c; for (int i = 0; i < n; i++) if (p[(size_t)i].x < a - 1e-7 || p[(size_t)i].x > b + 1e-7) c.p[(size_t)c.n++] = p[(size_t)i];
        auto put = [&](double x, double v) { if (c.n < kMax) c.p[(size_t)c.n++] = { (float)x, (float)v, 0 }; };
        if (a > 1e-7 && std::abs(yl - y) > 1e-4) put(a, yl);
        put(a, y); put(b, y);
        if (b < 1 - 1e-7 && std::abs(yr - y) > 1e-4) put(b, yr);
        c.sort(); c.tidy(); *this = c;
    }
    // remove duplicates: more than two points at one x, and points on a straight line between neighbours
    void tidy() {
        if (n < 3) return;
        Curve c; c.p[0] = p[0]; c.n = 1;
        for (int i = 1; i < n - 1; i++) {
            const auto& a = c.p[(size_t)c.n - 1]; const auto& m = p[(size_t)i]; const auto& b = p[(size_t)i + 1];
            const bool sameX3 = std::abs(a.x - m.x) < 1e-7 && std::abs(m.x - b.x) < 1e-7;
            const bool straight = std::abs(a.t) < 1e-4 && std::abs(m.t) < 1e-4 && b.x - a.x > 1e-6 && m.x - a.x > 1e-6 && b.x - m.x > 1e-6
                                  && std::abs(a.y + (b.y - a.y) * (m.x - a.x) / (b.x - a.x) - m.y) < 1e-5;
            if (!sameX3 && !straight) c.p[(size_t)c.n++] = m;
        }
        c.p[(size_t)c.n++] = p[(size_t)n - 1]; *this = c;
    }
    void ensureEnds() {
        if (n == 0) { add(0, 0.5); add(1, 0.5); return; }
        sort();
        if (p[0].x > 0) { Curve c; c.add(0, p[0].y); for (int i = 0; i < n; i++) c.p[(size_t)c.n < kMax ? (size_t)c.n++ : (size_t)kMax - 1] = p[(size_t)i]; *this = c; }
        if (p[(size_t)n - 1].x < 1) { if (n < kMax) add(1, p[(size_t)n - 1].y); else p[(size_t)n - 1].x = 1; }
    }
};

// ------------------------------------------------------------------ shape library
struct Shape { std::string category, name; Curve c; };
class Shapes {
public:
    static const Shapes& get() { static const Shapes s; return s; }
    std::vector<Shape> list;
    int find(const std::string& name) const { for (size_t i = 0; i < list.size(); i++) if (list[i].name == name) return (int)i; return 0; }
private:
    static Curve steps(const std::vector<double>& v) {
        Curve c; const double w = 1.0 / (double)v.size();
        for (size_t i = 0; i < v.size(); i++) { c.add(i * w, v[i]); c.add((i + 1) * w, v[i]); }
        c.tidy(); return c;
    }
    static Curve sampled(const std::function<double(double)>& f, int k = 96) {
        Curve c; for (int i = 0; i <= k; i++) c.add((double)i / k, clampv(f((double)i / k), 0.0, 1.0)); return c;
    }
    // n repeats of a ramp per cycle (jumps between them)
    static Curve ramps(int k, double from, double to, double t = 0) {
        Curve c; for (int i = 0; i < k; i++) { c.add((double)i / k, from, t); c.add((double)(i + 1) / k, to); } return c;
    }
    // sidechain pumps: drop to `floor` at each beat and recover with a curve, `hold` of the step at the top
    static Curve pumps(int k, double floor, double rec, double t) {
        Curve c; for (int i = 0; i < k; i++) { const double a = (double)i / k, w = 1.0 / k; c.add(a, floor, t); c.add(a + w * rec, 1); c.add(a + w, 1); } return c;
    }
    static Curve gates(const std::string& pat, double duty = 0.92) {
        Curve c; const double w = 1.0 / (double)pat.size();
        for (size_t i = 0; i < pat.size(); i++) {
            const double a = i * w, v = pat[i] == 'x' ? 1.0 : pat[i] == 'o' ? 0.55 : 0.0;
            if (v > 0) { c.add(a, v); c.add(a + w * duty, v); c.add(a + w * duty, 0); c.add(a + w, 0); }
            else { c.add(a, 0); c.add(a + w, 0); }
        }
        c.tidy(); return c;
    }
    void add(const char* cat, const char* name, Curve c) { c.ensureEnds(); list.push_back({ cat, name, c }); }
    Shapes() {
        auto pi = kPi;
        add("Basic", "Ramp Up", ramps(1, 0, 1));
        add("Basic", "Ramp Down", ramps(1, 1, 0));
        add("Basic", "Curve Up", ramps(1, 0, 1, 0.55));
        add("Basic", "Curve Down", ramps(1, 1, 0, -0.55));
        add("Basic", "Sine", sampled([pi](double x) { return 0.5 - 0.5 * std::cos(2 * pi * x); }, 64));
        add("Basic", "Triangle", sampled([](double x) { return 1 - std::abs(2 * x - 1); }, 2));
        add("Basic", "Square", steps({ 1, 0 }));
        add("Basic", "Saw Up x4", ramps(4, 0, 1));
        add("Basic", "Saw Down x4", ramps(4, 1, 0));
        add("Basic", "Hold Top", steps({ 1 }));
        add("Basic", "Hold Middle", steps({ 0.5 }));
        add("Basic", "Hold Bottom", steps({ 0 }));
        add("Gates", "Gate 1/8", gates("xxxxxxxx", 0.55));
        add("Gates", "Gate 1/16", gates("xxxxxxxxxxxxxxxx", 0.5));
        add("Gates", "Trance Gate", gates("x.xx.xx.x.xx.xxx", 0.85));
        add("Gates", "Triplet Gate", gates("x.xx.xx.xx.x", 0.8));
        add("Gates", "3-3-2", gates("x..x..x.", 0.6));
        add("Gates", "Dilla Gate", sampled([](double x) { const double b = std::fmod(x * 4, 1.0); return (b < 0.18 || (b > 0.29 && b < 0.42) || (b > 0.5 && b < 0.68) || (b > 0.79 && b < 0.92)) ? 1.0 : 0.0; }, 96));
        add("Gates", "Off-Beat", gates(".x.x.x.x", 0.8));
        add("Gates", "Backbeat", gates(".x.x", 0.9));
        add("Gates", "Chop Short", gates("xxxx", 0.3));
        add("Gates", "Half Gate", steps({ 1, 0 }));
        add("Pumps", "Pump 1/4", pumps(4, 0.0, 0.7, 0.45));
        add("Pumps", "Pump 1/8", pumps(8, 0.0, 0.75, 0.4));
        add("Pumps", "Pump Soft", pumps(4, 0.45, 0.8, 0.3));
        add("Pumps", "Pump Hard", pumps(4, 0.0, 0.45, 0.6));
        add("Pumps", "Pump Triplet", pumps(6, 0.1, 0.7, 0.4));
        add("Builds", "Swell", ramps(1, 0, 1, 0.75));
        add("Builds", "Riser", sampled([](double x) { return std::pow(x, 2.6); }, 48));
        add("Builds", "Last Bar Build", sampled([](double x) { return x < 0.75 ? 0.0 : std::pow((x - 0.75) / 0.25, 1.6); }, 64));
        add("Builds", "Last Beat", steps({ 0, 0, 0, 1 }));
        add("Builds", "Drop At End", steps({ 1, 1, 1, 1, 1, 1, 1, 0 }));
        add("Builds", "Stairs Up 4", steps({ 0, 0.33, 0.66, 1 }));
        add("Builds", "Stairs Up 8", steps({ 0, 1. / 7, 2. / 7, 3. / 7, 4. / 7, 5. / 7, 6. / 7, 1 }));
        add("Builds", "Stairs Down 8", steps({ 1, 6. / 7, 5. / 7, 4. / 7, 3. / 7, 2. / 7, 1. / 7, 0 }));
        add("Builds", "Roll Up", steps({ 0.25, 0.25, 0.42, 0.42, 0.58, 0.75, 0.92, 0.92 }));
        add("Wobbles", "Wobble 1/4", sampled([pi](double x) { return 0.5 - 0.5 * std::cos(2 * pi * x * 4); }, 96));
        add("Wobbles", "Wobble 1/8", sampled([pi](double x) { return 0.5 - 0.5 * std::cos(2 * pi * x * 8); }, 127));
        add("Wobbles", "Wobble Triplet", sampled([pi](double x) { return 0.5 - 0.5 * std::cos(2 * pi * x * 6); }, 120));
        add("Wobbles", "Wobble Speed Up", sampled([pi](double x) { return 0.5 - 0.5 * std::cos(2 * pi * (2 * x + 6 * x * x)); }, 127));
        add("Wobbles", "Wobble Slow Down", sampled([pi](double x) { const double y = 1 - x; return 0.5 - 0.5 * std::cos(2 * pi * (8 - (2 * y + 6 * y * y))); }, 127));
        add("Wobbles", "Breath", sampled([pi](double x) { return 0.5 - 0.5 * std::cos(2 * pi * x); }, 48));
        add("Wobbles", "Tape Wow", sampled([pi](double x) { return 0.93 + 0.035 * std::sin(2 * pi * x * 2) + 0.025 * std::sin(2 * pi * x * 5 + 1); }, 96));
        add("Shapes", "Arc", sampled([pi](double x) { return std::sin(pi * x); }, 48));
        add("Shapes", "Dip", sampled([pi](double x) { return 1 - std::sin(pi * x); }, 48));
        add("Shapes", "Spike", sampled([](double x) { return std::exp(-x * 14); }, 48));
        add("Shapes", "Spikes x4", sampled([](double x) { return std::exp(-std::fmod(x * 4, 1.0) * 10); }, 120));
        add("Shapes", "Bounce", sampled([](double x) { const double k = std::fmod(x * 4, 1.0); return std::abs(std::sin(kPi * k)) * std::exp(-x * 2.5); }, 120));
        add("Shapes", "Heartbeat", sampled([](double x) { return std::max(std::exp(-std::pow((x - 0.1) * 30, 2)), 0.7 * std::exp(-std::pow((x - 0.25) * 30, 2))); }, 96));
        add("Shapes", "Zigzag 1/16", ramps(16, 1, 0));
        add("Shapes", "Half Up", steps({ 0, 1 }));
        add("Random", "Random Steps", steps({ 0.62, 0.13, 0.88, 0.37, 0.71, 0.05, 0.94, 0.48, 0.26, 0.81, 0.33, 0.58, 0.09, 0.77, 0.42, 0.99 }));
        add("Random", "Random 1/8", steps({ 0.3, 0.9, 0.55, 0.1, 0.75, 0.4, 1.0, 0.2 }));
        add("Random", "Smooth Random", sampled([](double x) { return 0.5 + 0.28 * std::sin(2 * kPi * x * 3 + 0.7) + 0.17 * std::sin(2 * kPi * x * 7 + 2.1) + 0.05 * std::sin(2 * kPi * x * 13); }, 127));
        add("Random", "Glitch", steps({ 0, 0, 0.9, 0, 0, 0, 0.6, 0.6, 0, 1, 0, 0, 0.3, 0, 0.8, 0.8 }));
    }
};

// ------------------------------------------------------------------ settings
enum LaneMode { lmLoop, lmOnce, lmNote, lmHit };
struct LaneSettings { bool on = false; int target = tVolume, shape = 0; double lenBeats = 4; int mode = lmLoop, startBar = 1; double lo = 0, hi = 1, smoothMs = 3; };
constexpr int kLanes = 8;
constexpr int kMoves = 20;
inline const char* const kMoveNames[kMoves] = {
    "Tape Stop", "Spin Back", "Stutter 1/8", "Stutter 1/16", "Stutter Roll",
    "Reverse", "Filter Dive", "Filter Rise", "Delay Throw", "Reverb Throw",
    "Crush", "Pitch Dive", "Gate 1/16", "Phone", "Riser",
    "Drop Out", "Scratch", "Half Speed", "Wobble", "Vowel Talk" };

struct Settings {
    std::array<LaneSettings, kLanes> lanes{};
    int moveParam = 0;            // 0 none, 1..kMoves held from the host parameter (pads)
    double quantBeats = 0.25;     // move start grid (0 = immediate)
    double moveLen = 1;           // sweep length multiplier
    bool xyOn = false; double x = 0.5, y = 0.5; int xt = -1, yt = -1;
    double delayBeats = 0.75, delayFb = 0.45, verbSize = 70, verbDecay = 3.2;
    double hitSens = 0.5, mix = 1, outDb = 0;
};

struct NoteEvent { int offset, note; bool on; };

// ------------------------------------------------------------------ the engine
class MotionDsp {
public:
    static constexpr int kSub = 16;
    // set by the host thread before process(): curves for lanes whose shape is Custom
    std::array<Curve, kLanes> custom{};

    // UI feeds
    std::array<std::atomic<float>, kLanes> uiPhase{}, uiValue{}, uiActive{};
    std::atomic<uint32_t> uiMoves{ 0 };
    std::array<std::atomic<float>, tCount> uiTarget{};

    void prepare(double rate) {
        sr = rate;
        int sz = 1; while (sz < (int)(12 * sr)) sz <<= 1;
        for (auto& b : ring) b.assign((size_t)sz, 0.0f);
        mask = sz - 1; W = -1;
        cur = Reader{}; ghost = Reader{}; xf = 0;
        for (auto& c : psLine) c.prepare((int)(0.12 * sr));
        psPhase = 0;
        for (auto& f : lp) f.reset();
        for (auto& f : hp) f.reset();
        for (auto& f : bp) f.reset();
        for (auto& v : vow) for (auto& f : v) f.reset();
        for (auto& c : combLine) c.prepare((int)(sr / 60) + 8);
        dsHold = { 0, 0 }; dsAcc = 0; ringPh = 0;
        ModParams ph; ph.mode = ModMode::phaser; ph.rateHz = 0.35; ph.depth = 0.75; ph.feedback = 0.55; ph.stages = 6; ph.mix = 0;
        ModParams fl; fl.mode = ModMode::flanger; fl.rateHz = 0.22; fl.depth = 0.7; fl.feedback = 0.6; fl.mix = 0;
        ModParams ch; ch.mode = ModMode::chorus; ch.rateHz = 0.8; ch.depth = 0.55; ch.voices = 3; ch.delayMs = 14; ch.mix = 0;
        modP = { ph, fl, ch };
        for (int i = 0; i < 3; i++) { mods[(size_t)i].set(modP[(size_t)i]); mods[(size_t)i].prepare(sr); }
        DelayParams dp; dp.mix = 1; dp.lowCutHz = 180; dp.highCutHz = 6500; dp.warmth = 0.3; dp.wow = 0.12; dp.mode = 1;
        delay.set(dp); delay.prepare(sr);
        VerbParams vp; vp.mix = 1; vp.sizePct = 70; vp.decayS = 3.2; vp.lowCutHz = 200; vp.preMs = 15;
        verb.set(vp); verb.prepare(sr);
        sendBuf[0].assign(4096, 0); sendBuf[1].assign(4096, 0); sendBuf2[0].assign(4096, 0); sendBuf2[1].assign(4096, 0);
        for (auto& l : lanes) l = LaneState{};
        for (auto& m : moves) m = MoveState{};
        sample = 0; freePpq = 0; lastPad = 0;
        fast.set(sr, 0.0008, 0.03); slow.set(sr, 0.12, 0.35); hitHold = 0; hitFlag = false;
        for (int t = 0; t < tCount; t++) { prevT[(size_t)t] = curT[(size_t)t] = info(t).neutral; }
        heldLow = 0;
    }
    double sampleRate() const { return sr; }

    // ch: 1 or 2 channels, processed in place. ppq/bpm/playing from the host.
    void process(float* const* ch, int nch, int n, const Settings& s, double hostPpq, double bpm, bool playing,
                 const NoteEvent* ev, int nev) {
        const double spb = sr * 60.0 / std::max(20.0, bpm);   // samples per beat
        if ((int)sendBuf[0].size() < n) for (auto* v : { &sendBuf[0], &sendBuf[1], &sendBuf2[0], &sendBuf2[1] }) v->assign((size_t)n, 0);
        double ppq0 = playing ? hostPpq : freePpq;
        // pads (the host parameter): a new value releases the old move and starts the new one
        if (s.moveParam != lastPad) {
            if (lastPad > 0) releaseMove(lastPad - 1, 1000 + lastPad);
            if (s.moveParam > 0) startMove(s.moveParam - 1, 1000 + s.moveParam, ppq0, spb, s, playing, 0);
            lastPad = s.moveParam;
        }
        // space settings
        {
            DelayParams dp; dp.mix = 1; dp.lowCutHz = 180; dp.highCutHz = 6500; dp.warmth = 0.3; dp.wow = 0.12; dp.mode = 1;
            dp.timeMs = clampv(s.delayBeats * 60000.0 / std::max(20.0, bpm), 20.0, 2000.0); dp.feedback = s.delayFb;
            delay.set(dp);
            VerbParams vp; vp.mix = 1; vp.sizePct = s.verbSize; vp.decayS = s.verbDecay; vp.lowCutHz = 200; vp.preMs = 15;
            verb.set(vp);
        }
        const double outG = dbToGain(s.outDb);
        int ei = 0;
        for (int pos = 0; pos < n; pos += kSub) {
            const int m = std::min(kSub, n - pos);
            // notes inside this sub-block
            while (ei < nev && ev[ei].offset < pos + m) { handleNote(ev[ei], ppq0 + pos / spb, spb, s, pos); ei++; }
            const double ppq = ppq0 + pos / spb;
            // hits are detected per sample below; a hit found in the last sub-block retriggers Hit lanes now
            if (hitFlag) { hitFlag = false; for (auto& l : lanes) l.hitStart = (double)sample; }
            computeTargets(s, ppq, spb, m);
            runAudio(ch, nch, pos, m, s, spb, outG);
            sample += m;
        }
        freePpq = (playing ? hostPpq : freePpq) + n / spb;
        // UI
        uint32_t mm = 0; for (auto& mv : moves) if (mv.id >= 0 && mv.weight > 0.01) mm |= 1u << mv.id;
        uiMoves.store(mm, std::memory_order_relaxed);
        for (int t = 0; t < tCount; t++) uiTarget[(size_t)t].store((float)curT[(size_t)t], std::memory_order_relaxed);
    }

private:
    // ---------------------------------------------------------------- lanes and moves
    struct LaneState { double sv = -1, w = 0; double noteStart = -1, hitStart = -1; int hint = 0; };
    struct MoveState { int id = -1, src = 0; double start = 0, minEnd = 0; bool held = false; double weight = 0, lastE = 0; };
    std::array<LaneState, kLanes> lanes{};
    std::array<MoveState, 8> moves{};
    int lastPad = 0, heldLow = 0; double xyW = 0, xs = 0.5, ys = 0.5;

    void startMove(int id, int src, double ppq, double spb, const Settings& s, bool playing, int offset) {
        double start = (double)sample + offset;
        if (playing && s.quantBeats > 0) {
            const double g = s.quantBeats, k = std::ceil(ppq / g - 1e-4) * g;
            start += std::max(0.0, (k - ppq) * spb);
        }
        // one slot per source; reuse the quietest
        MoveState* slot = nullptr;
        for (auto& mv : moves) if (mv.id < 0) { slot = &mv; break; }
        if (!slot) { slot = &moves[0]; for (auto& mv : moves) if (mv.weight < slot->weight) slot = &mv; }
        *slot = MoveState{ id, src, start, start + std::max(s.quantBeats, 0.25) * spb, true, 0, 0 };
    }
    void releaseMove(int id, int src) { for (auto& mv : moves) if (mv.id == id && mv.src == src) mv.held = false; }

    void handleNote(const NoteEvent& e, double ppq, double spb, const Settings& s, int pos) {
        if (e.note >= 60 && e.note < 60 + kMoves) {
            const int id = e.note - 60;
            if (e.on) startMove(id, 2000 + e.note, ppq, spb, s, false, e.offset - pos);   // notes are already placed in time
            else releaseMove(id, 2000 + e.note);
        } else if (e.note < 60) {
            if (e.on) { heldLow++; for (auto& l : lanes) l.noteStart = (double)sample + (e.offset - pos); }
            else { heldLow = std::max(0, heldLow - 1); if (heldLow == 0) for (auto& l : lanes) l.noteStart = -1; }
        }
    }

    // move gestures: e = beats since the move started, L = length multiplier; adds into dev/mul
    static double ramp(double e, double len) { return clampv(e / std::max(1e-6, len), 0.0, 1.0); }
    static void moveShape(int id, double e, double L, std::array<double, tCount>& v, std::array<bool, tCount>& used) {
        auto set = [&](int t, double x) { v[(size_t)t] = x; used[(size_t)t] = true; };
        switch (id) {
            case 0: set(tTape, std::pow(1 - ramp(e, 1.0 * L), 1.4)); break;                                   // Tape Stop
            case 1: set(tReverse, 0.6 + 0.4 * ramp(e, 0.5 * L)); break;                                        // Spin Back
            case 2: set(tStutter, stutterValue(1)); break;
            case 3: set(tStutter, stutterValue(2)); break;
            case 4: set(tStutter, stutterValue(std::min(4, 1 + (int)(e / (0.5 * L))))); break;                // Stutter Roll
            case 5: set(tReverse, 0.55); break;
            case 6: set(tLowpass, 1 - 0.68 * Curve::bend(ramp(e, 1.0 * L), -0.4)); set(tReso, 0.5); break;   // Filter Dive
            case 7: set(tHighpass, 0.62 * Curve::bend(ramp(e, 2.0 * L), 0.3)); set(tReso, 0.45); break;     // Filter Rise
            case 8: set(tDelay, 0.85); break;
            case 9: set(tReverb, 0.9); break;
            case 10: set(tCrush, 0.72); set(tDownsample, 0.45); break;
            case 11: set(tPitch, 0.5 - 0.5 * Curve::bend(ramp(e, 1.0 * L), 0.35)); break;                    // Pitch Dive
            case 12: { const double ph = std::fmod(e, 0.25) / 0.25; set(tVolume, ph < 0.5 ? clampv(std::min(ph, 0.5 - ph) / 0.06, 0.0, 1.0) : 0.0); break; }                             // Gate 1/16
            case 13: set(tBandpass, 0.47); set(tDrive, 0.35); break;                                           // Phone
            case 14: set(tHighpass, 0.55 * ramp(e, 4.0 * L)); set(tReverb, 0.75 * ramp(e, 4.0 * L)); set(tReso, 0.4); break; // Riser
            case 15: set(tVolume, 0); break;                                                                    // Drop Out
            case 16: { const bool back = std::fmod(e, 0.25) >= 0.125; if (back) set(tReverse, 0.7); else set(tTape, 0.8); break; }  // Scratch
            case 17: set(tTape, 0.5); break;                                                                    // Half Speed
            case 18: set(tLowpass, 0.62 + 0.25 * std::cos(2 * kPi * e * 2)); set(tReso, 0.55); break;        // Wobble (1/8)
            case 19: set(tVowel, 0.08 + 0.9 * (0.5 - 0.5 * std::cos(2 * kPi * e))); break;                  // Vowel Talk
            default: break;
        }
    }

    double laneCurve(const LaneSettings& ls, double x, LaneState& st) const {
        const auto& sh = Shapes::get().list;
        const Curve& c = (ls.shape >= 0 && ls.shape < (int)sh.size()) ? sh[(size_t)ls.shape].c : custom[(size_t)(&st - &lanes[0])];
        return c.eval(x, st.hint);
    }

    void computeTargets(const Settings& s, double ppq, double spb, int m) {
        prevT = curT;
        std::array<double, tCount> add{}; std::array<double, tCount> mul; mul.fill(1.0);
        const double subS = (double)m;
        for (int i = 0; i < kLanes; i++) {
            const auto& ls = s.lanes[(size_t)i]; auto& st = lanes[(size_t)i];
            const double len = std::max(1e-3, ls.lenBeats);
            double phase = 0; bool active = ls.on;
            switch (ls.mode) {
                case lmLoop: phase = std::fmod(std::fmod(ppq, len) + len, len) / len; break;
                case lmOnce: { const double local = ppq - (ls.startBar - 1) * 4.0; active = active && local >= 0 && local < len; phase = clampv(local / len, 0.0, 1.0); break; }
                case lmNote: { active = active && st.noteStart >= 0; const double e = (sample - st.noteStart) / spb; phase = st.noteStart >= 0 ? std::fmod(std::max(0.0, e), len) / len : 0; break; }
                case lmHit: { const double e = st.hitStart >= 0 ? (sample - st.hitStart) / spb : 1e9; active = active && e >= 0 && e < len; phase = clampv(e / len, 0.0, 1.0); break; }
            }
            const double raw = ls.lo + (ls.hi - ls.lo) * laneCurve(ls, phase, st);
            const double a = ls.smoothMs <= 0.05 ? 0.0 : std::exp(-subS / (ls.smoothMs * 0.001 * sr));
            st.sv = st.sv < 0 ? raw : raw + (st.sv - raw) * a;
            const double aw = std::exp(-subS / (0.004 * sr));
            st.w = (active ? 1.0 : 0.0) + (st.w - (active ? 1.0 : 0.0)) * aw;
            if (st.w < 1e-4 && !active) st.w = 0;
            const auto& ti = info(ls.target);
            if (st.w > 0) { if (ti.multiply) mul[(size_t)ls.target] *= 1 + st.w * (st.sv - 1); else add[(size_t)ls.target] += st.w * (st.sv - ti.neutral); }
            uiPhase[(size_t)i].store((float)phase, std::memory_order_relaxed);
            uiValue[(size_t)i].store((float)st.sv, std::memory_order_relaxed);
            uiActive[(size_t)i].store((float)st.w, std::memory_order_relaxed);
        }
        // XY pad
        {
            const double aw = std::exp(-subS / (0.006 * sr)), av = std::exp(-subS / (0.012 * sr));
            xyW = (s.xyOn ? 1.0 : 0.0) + (xyW - (s.xyOn ? 1.0 : 0.0)) * aw;
            if (xyW < 1e-4 && !s.xyOn) xyW = 0;
            if (xyW == 0) { xs = s.x; ys = s.y; } else { xs = s.x + (xs - s.x) * av; ys = s.y + (ys - s.y) * av; }
            if (xyW > 0) for (auto [t, v] : { std::pair{ s.xt, xs }, std::pair{ s.yt, ys } }) {
                if (t < 0 || t >= tCount) continue;
                const auto& ti = info(t);
                const bool sw = t == tTape || t == tStutter || t == tReverse;
                const double w = sw ? (xyW > 0.5 ? 1.0 : 0.0) : xyW;
                if (ti.multiply) mul[(size_t)t] *= 1 + w * (v - 1); else add[(size_t)t] += w * (v - ti.neutral);
            }
        }
        // moves
        for (auto& mv : moves) {
            if (mv.id < 0) continue;
            if (sample + m < mv.start) continue;    // waiting for its grid line
            const double e = std::max(0.0, (sample - mv.start) / spb);
            const bool on = mv.held || sample < mv.minEnd;
            const double aw = std::exp(-subS / ((on ? 0.003 : 0.010) * sr));
            mv.weight = (on ? 1.0 : 0.0) + (mv.weight - (on ? 1.0 : 0.0)) * aw;
            if (!on && mv.weight < 1e-3) { mv.id = -1; continue; }
            std::array<double, tCount> v{}; std::array<bool, tCount> used{};
            moveShape(mv.id, e, s.moveLen, v, used);
            for (int t = 0; t < tCount; t++) if (used[(size_t)t]) {
                const auto& ti = info(t);
                // time effects switch, they don't blend: they follow the move until it has faded halfway
                const bool sw = t == tTape || t == tStutter || t == tReverse;
                const double w = sw ? (mv.weight > 0.5 ? 1.0 : 0.0) : mv.weight;
                if (ti.multiply) mul[(size_t)t] *= 1 + w * (v[(size_t)t] - 1); else add[(size_t)t] += w * (v[(size_t)t] - ti.neutral);
            }
        }
        for (int t = 0; t < tCount; t++) {
            const auto& ti = info(t);
            curT[(size_t)t] = clampv(ti.multiply ? ti.neutral * mul[(size_t)t] : ti.neutral + add[(size_t)t], 0.0, 1.0);
        }
        curT[tMix] *= s.mix;
    }

    // ---------------------------------------------------------------- time engine (tape, stutter, reverse)
    enum RMode { rLive, rTape, rStutter, rReverse };
    struct Reader { int mode = rLive; double pos = 0, speed = 1, loopStart = 0, loopLen = 1, t = 0; int div = -1; };
    std::array<std::vector<float>, 2> ring; int mask = 0; long long W = -1;
    Reader cur, ghost; double xf = 0, xfStep = 0;

    float readAt(int c, double pos) const {
        const long long i = (long long)std::floor(pos); const float t = (float)(pos - (double)i);
        const auto& b = ring[(size_t)c];
        const float y1 = b[(size_t)(i & mask)];
        if (t == 0.0f) return y1;
        const float y0 = b[(size_t)((i - 1) & mask)], y2 = b[(size_t)((i + 1) & mask)], y3 = b[(size_t)((i + 2) & mask)];
        const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * t + c2) * t + c1) * t + y1;
    }
    // where a reader plays from now, and its window gain
    double readerPos(const Reader& r, double& gain) const {
        gain = 1;
        switch (r.mode) {
            case rStutter: {
                // each pass fades out at its end and the next fades in (the first pass is live audio, so no fade in)
                const double tm = std::fmod(r.t, r.loopLen), f = std::min(0.002 * sr, r.loopLen * 0.25);
                gain = std::min(1.0, std::min(r.t < r.loopLen ? 1.0 : tm / f, (r.loopLen - tm) / f));
                return r.loopStart + tm;
            }
            case rLive: return (double)W;
            default: return std::min(r.pos, (double)W);
        }
    }
    void advance(Reader& r) {
        switch (r.mode) {
            case rLive: r.pos = (double)W + 1; break;
            case rTape: r.pos += r.speed; break;
            case rReverse: r.pos -= r.speed; break;
            case rStutter: r.t += 1; break;
        }
    }
    void beginXfade(double ms) { ghost = cur; xf = 1; xfStep = 1.0 / std::max(1.0, ms * 0.001 * sr); }
    void switchTo(int mode, double speedOrRate, int div, double spb) {
        double g; const double here = readerPos(cur, g);
        const bool fromLive = cur.mode == rLive;
        Reader r; r.mode = mode;
        switch (mode) {
            case rLive: beginXfade(12); r.pos = (double)W; break;
            case rTape: if (!fromLive) beginXfade(6); r.pos = here; r.speed = speedOrRate; break;
            case rReverse: beginXfade(5); r.pos = here; r.speed = speedOrRate; break;
            case rStutter: {
                const double beats[6] = { 1, 0.5, 0.25, 0.125, 0.0625, 0.03125 };
                r.loopLen = std::max(32.0, beats[clampv(div, 0, 5)] * spb);
                if (cur.mode == rStutter) { beginXfade(3); r.loopStart = cur.loopStart; r.t = std::fmod(cur.t, r.loopLen); }
                else { if (!fromLive) beginXfade(4); r.loopStart = here; r.t = 0; }
                r.div = div; break;
            }
        }
        cur = r;
    }

    // ---------------------------------------------------------------- effects state
    double sr = 48000; long long sample = 0; double freePpq = 0;
    std::array<double, tCount> prevT{}, curT{};
    std::array<DelayLine, 2> psLine; double psPhase = 0;
    std::array<Svf, 2> lp, hp, bp; std::array<std::array<Svf, 3>, 2> vow;
    std::array<DelayLine, 2> combLine;
    std::array<double, 2> dsHold{}; double dsAcc = 0, ringPh = 0;
    std::array<ModDsp, 3> mods; std::array<ModParams, 3> modP;
    DelayDsp delay; VerbDsp verb;
    std::array<std::vector<float>, 2> sendBuf, sendBuf2;
    Follower fast, slow; int hitHold = 0; bool hitFlag = false;

    static void vowelFormants(double v, double f[3]) {
        static const double F[5][3] = { { 800, 1150, 2900 }, { 450, 1900, 2600 }, { 300, 2300, 3000 }, { 470, 800, 2700 }, { 330, 650, 2500 } };
        const double p = clampv(v, 0.0, 1.0) * 4; const int i = std::min(3, (int)p); const double t = p - i;
        for (int k = 0; k < 3; k++) f[k] = F[i][k] * std::pow(F[i + 1][k] / F[i][k], t);
    }

    void runAudio(float* const* ch, int nch, int pos, int m, const Settings& s, double spb, double outG) {
        const auto& A = prevT; const auto& B = curT;
        // filters: set once per sub-block from the newest values
        const double reso = B[tReso], q = 0.707 + std::pow(std::max(0.0, reso - 0.2), 2) * 18.0, comp = 1.0 / (1.0 + std::max(0.0, q - 1.0) * 0.1);
        const double lpF = 20 * std::pow(1000.0, B[tLowpass]), hpF = 20 * std::pow(1000.0, B[tHighpass]);
        // how far each effect is in: interpolated per sample between the last sub-block and this one
        auto onAmt = [](const std::array<double, tCount>& T, double out[8]) {
            out[0] = clampv((1 - T[tLowpass]) / 0.03, 0.0, 1.0); out[1] = clampv(T[tHighpass] / 0.03, 0.0, 1.0);
            out[2] = clampv(T[tBandpass] / 0.05, 0.0, 1.0); out[3] = clampv(T[tVowel] / 0.05, 0.0, 1.0);
            out[4] = clampv(T[tCrush] / 0.05, 0.0, 1.0); out[5] = clampv(T[tDownsample] / 0.05, 0.0, 1.0);
            out[6] = clampv(T[tRing] / 0.1, 0.0, 1.0); out[7] = clampv(T[tComb] / 0.06, 0.0, 1.0);
        };
        double onA[8], onB[8]; onAmt(A, onA); onAmt(B, onB);
        const double bpF = 150 * std::pow(60.0, B[tBandpass]);
        double vf[3]; vowelFormants(B[tVowel], vf);
        for (int c = 0; c < 2; c++) {
            lp[(size_t)c].set(Svf::lowpass, sr, lpF, q); hp[(size_t)c].set(Svf::highpass, sr, hpF, q);
            bp[(size_t)c].set(Svf::bandpass, sr, bpF, 1.6 + reso * 4);
            for (int k = 0; k < 3; k++) vow[(size_t)c][(size_t)k].set(Svf::bandpass, sr, vf[k], 7.0 + k * 2);
        }
        // time engine decisions for this sub-block
        const double tape = B[tTape], rev = B[tReverse]; const int sdiv = stutterIndex(B[tStutter]);
        int want = rLive; double wantSpeed = 1;
        if (rev > 0.5) { want = rReverse; wantSpeed = 1 + (rev - 0.5) * 6; }
        else if (sdiv >= 0) want = rStutter;
        else if (tape < 0.999) { want = rTape; wantSpeed = tape; }
        const double tapeA = A[tTape];
        // pitch shifter
        const double semisA = (A[tPitch] - 0.5) * 24, semisB = (B[tPitch] - 0.5) * 24;
        const double psWin = 0.05 * sr;
        // crush / downsample / ring / comb amounts
        const double bitsQ = std::pow(2.0, (16 - B[tCrush] * 13) - 1);
        const double dsH = 1 + B[tDownsample] * B[tDownsample] * 31;
        const double ringF = 30 * std::pow(70.0, B[tRing]);
        const double combD = sr / (80 * std::pow(30.0, B[tComb]));
        const double drvA = A[tDrive], drvB = B[tDrive];

        for (int i = 0; i < m; i++) {
            const int k = pos + i;
            const double u = (i + 1.0) / m;
            double on[8]; for (int q8 = 0; q8 < 8; q8++) on[q8] = onA[q8] + (onB[q8] - onA[q8]) * u;
            const double lpOn = on[0], hpOn = on[1], bpOn = on[2], vwOn = on[3], crushOn = on[4], dsOn = on[5], ringOn = on[6], combOn = on[7];
            double x[2] = { ch[0][k], nch > 1 ? ch[1][k] : ch[0][k] };
            const double dry[2] = { x[0], x[1] };
            // hit detection on the input
            {
                const double lvl = std::max(std::abs(x[0]), std::abs(x[1]));
                const double fa = fast.process(lvl), sl = slow.process(lvl);
                if (hitHold > 0) hitHold--;
                const double thr = 1.25 + (1 - s.hitSens) * 3.0;
                if (hitHold == 0 && fa > 0.01 && fa > sl * thr) { hitFlag = true; hitHold = (int)(0.08 * sr); }
            }
            // ---- time engine
            W++;
            ring[0][(size_t)(W & mask)] = (float)x[0]; ring[1][(size_t)(W & mask)] = (float)x[1];
            if (want != cur.mode || (want == rStutter && sdiv != cur.div)) switchTo(want, wantSpeed, sdiv, spb);
            if (cur.mode == rTape) cur.speed = clampv(tapeA + (tape - tapeA) * u, 0.0, 1.0);
            if (cur.mode == rReverse) cur.speed = wantSpeed;
            // a reader that has fallen too far behind comes back to live
            if (cur.mode != rLive && (double)W - std::min(cur.pos, (double)W) > (double)(mask + 1) - 2 * sr) switchTo(rLive, 1, -1, spb);
            if (cur.mode != rLive || xf > 0) {
                double g1; const double p1 = readerPos(cur, g1);
                double y[2] = { readAt(0, p1) * g1, readAt(1, p1) * g1 };
                if (xf > 0) {
                    double g0; const double p0 = readerPos(ghost, g0);
                    const double w = 0.5 - 0.5 * std::cos(kPi * xf);
                    for (int c = 0; c < 2; c++) y[c] = y[c] * (1 - w) + readAt(c, p0) * g0 * w;
                    advance(ghost); xf -= xfStep; if (xf < 0) xf = 0;
                }
                x[0] = y[0]; x[1] = y[1];
            }
            advance(cur);
            // ---- pitch
            const double semis = semisA + (semisB - semisA) * u;
            psLine[0].push((float)x[0]); psLine[1].push((float)x[1]);
            const double psMix = clampv(std::abs(semis) / 0.25, 0.0, 1.0);
            if (psMix > 0) {
                const double ratio = std::pow(2.0, semis / 12.0);
                psPhase += (1 - ratio) / psWin; psPhase -= std::floor(psPhase);
                const double ph2 = std::fmod(psPhase + 0.5, 1.0);
                const double d1 = 2 + psPhase * psWin, d2 = 2 + ph2 * psWin;
                const double g1 = std::pow(std::sin(kPi * psPhase), 2), g2 = std::pow(std::sin(kPi * ph2), 2);
                for (int c = 0; c < 2; c++) {
                    const double w = psLine[(size_t)c].read(d1) * g1 + psLine[(size_t)c].read(d2) * g2;
                    x[c] = x[c] * (1 - psMix) + w * psMix;
                }
            }
            // ---- drive
            const double drv = drvA + (drvB - drvA) * u;
            if (drv > 0.002) {
                const double g = dbToGain(drv * 36), norm = 0.4 / std::tanh(g * 0.4), mixD = clampv(drv / 0.03, 0.0, 1.0);
                for (double& v : x) v = v * (1 - mixD) + std::tanh(v * g) * norm * mixD;
            }
            // ---- crush and downsample
            if (crushOn > 0) for (double& v : x) v = v * (1 - crushOn) + std::round(v * bitsQ) / bitsQ * crushOn;
            if (dsOn > 0) {
                dsAcc += 1; if (dsAcc >= dsH) { dsAcc -= dsH; dsHold = { x[0], x[1] }; }
                for (int c = 0; c < 2; c++) x[c] = x[c] * (1 - dsOn) + dsHold[(size_t)c] * dsOn;
            } else { dsHold = { x[0], x[1] }; dsAcc = 0; }
            // ---- filters
            for (int c = 0; c < 2; c++) {
                double v = x[c];
                const double l = lp[(size_t)c].process(v); v = v * (1 - lpOn) + l * comp * lpOn;
                const double h = hp[(size_t)c].process(v); v = v * (1 - hpOn) + h * comp * hpOn;
                const double b = bp[(size_t)c].process(v); v = v * (1 - bpOn) + b * 2.1 * bpOn;
                double f = 0; for (int q3 = 0; q3 < 3; q3++) f += vow[(size_t)c][(size_t)q3].process(v) * (q3 == 0 ? 1.0 : q3 == 1 ? 0.6 : 0.3);
                v = v * (1 - vwOn) + f * 2.4 * vwOn;
                x[c] = v;
            }
            // ---- comb and ring
            for (int c = 0; c < 2; c++) {
                const double fb = combLine[(size_t)c].read(std::max(2.0, combD));
                const double y = x[c] + 0.78 * fb;
                combLine[(size_t)c].push((float)clampv(y, -4.0, 4.0));
                x[c] = x[c] * (1 - combOn) + y * 0.55 * combOn;
            }
            if (ringOn > 0) { ringPh += ringF / sr; ringPh -= std::floor(ringPh); const double car = std::sin(2 * kPi * ringPh); for (double& v : x) v = v * (1 - ringOn) + v * car * ringOn; }
            else ringPh = 0;
            ch[0][k] = (float)x[0]; if (nch > 1) ch[1][k] = (float)x[1];
            sendBuf2[0][(size_t)k] = (float)dry[0]; sendBuf2[1][(size_t)k] = (float)dry[1];   // keep the dry signal for the mix
        }
        // ---- modulation effects (block-wise on this sub-block)
        float* sub[2] = { ch[0] + pos, (nch > 1 ? ch[1] : ch[0]) + pos };
        float mono[kSub];
        float* subp[2] = { sub[0], nch > 1 ? sub[1] : mono };
        if (nch == 1) std::copy(sub[0], sub[0] + m, mono);
        const int mt[3] = { tPhaser, tFlanger, tChorus };
        for (int e = 0; e < 3; e++) {
            const double mx = B[(size_t)mt[e]];
            modP[(size_t)e].mix = mx * 0.5;   // an even blend is the deepest sweep
            mods[(size_t)e].set(modP[(size_t)e]);
            if (mx > 0.0005 || A[(size_t)mt[e]] > 0.0005) mods[(size_t)e].process(subp, 2, m);
        }
        if (nch == 1) for (int i = 0; i < m; i++) sub[0][i] = 0.5f * (subp[0][i] + subp[1][i]);
        // ---- volume, pan, width, sends, mix
        for (int i = 0; i < m; i++) {
            const int k = pos + i; const double u = (i + 1.0) / m;
            auto L = [&](int t) { return A[(size_t)t] + (B[(size_t)t] - A[(size_t)t]) * u; };
            double l = ch[0][k], r = nch > 1 ? ch[1][k] : l;
            const double vol = L(tVolume); l *= vol; r *= vol;
            const double pan = (L(tPan) - 0.5) * 2; l *= std::min(1.0, 1 - pan); r *= std::min(1.0, 1 + pan);
            const double wid = L(tWidth) * 2; { const double mid = 0.5 * (l + r), side = 0.5 * (l - r) * wid; l = mid + side; r = mid - side; }
            sendBuf[0][(size_t)k] = (float)(l * L(tDelay)); sendBuf[1][(size_t)k] = (float)(r * L(tDelay));
            ch[0][k] = (float)l; if (nch > 1) ch[1][k] = (float)r;
            vtmp[0][i] = (float)(l * L(tReverb)); vtmp[1][i] = (float)(r * L(tReverb));
        }
        { float* d[2] = { sendBuf[0].data() + pos, sendBuf[1].data() + pos }; delay.process(d, 2, m); }
        { float* d[2] = { vtmp[0].data(), vtmp[1].data() }; verb.process(d, 2, m); }
        for (int i = 0; i < m; i++) {
            const int k = pos + i; const double u = (i + 1.0) / m;
            const double mix = A[tMix] + (B[tMix] - A[tMix]) * u;
            double l = ch[0][k] + sendBuf[0][(size_t)k] + vtmp[0][i];
            double r = (nch > 1 ? ch[1][k] : ch[0][k]) + sendBuf[1][(size_t)k] + vtmp[1][i];
            if (nch == 1) l = 0.5 * (l + r);
            l = sendBuf2[0][(size_t)k] * (1 - mix) + l * mix;
            r = sendBuf2[1][(size_t)k] * (1 - mix) + r * mix;
            const double og = lastOutG + (outG - lastOutG) * u;
            ch[0][k] = (float)(l * og); if (nch > 1) ch[1][k] = (float)(r * og);
        }
        lastOutG = outG;
    }
    double lastOutG = 1;
    std::array<std::array<float, kSub>, 2> vtmp{};
};

} // namespace lgn::motion
