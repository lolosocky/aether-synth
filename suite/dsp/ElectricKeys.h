// LGN Keys' modelled instruments: a tine electric piano (Rhodes), a reed electric piano (Wurlitzer) and a tonewheel
// organ with a rotary speaker. (The acoustic pianos and the pipe organ in LGN Keys are real recordings.)
//
// Tine piano: a hammer strikes a tine. The tine rings at the note with a short, inharmonic "ding" partial above it
// (the tine's second bending mode, about 7x the fundamental), plus a soft thump. An electromagnetic pickup sits
// beside the tine, slightly off its centre line: its response is a sigmoid of the tine's position, so a soft note
// is almost a pure sine and a hard one folds over into the bark (asymmetric, rich in even harmonics). Character moves
// the pickup further off centre (more bark), Colour brings up the ding. A suitcase-style stereo tremolo follows.
//
// Reed piano: a hammer strikes a steel reed in front of an electrostatic pickup. The pickup's output goes as
// 1 / (gap - displacement), so the reed swinging towards the plate is louder than away from it: a reedy, nasal,
// odd-and-even growl when played hard. Its own amplitude tremolo.
//
// Tonewheel organ: nine drawbars (16', 5 1/3', 8', 4', 2 2/3', 2', 1 3/5', 1 1/3', 1'), each a near-sine tonewheel,
// with wheels above the top of the generator folding back an octave as on the real thing. Key click on every
// note, single-triggered third-harmonic percussion, and a rotary speaker: the signal splits at 800 Hz into a
// spinning treble horn (doppler shift through a moving delay, level and stereo swirl) and a slower bass drum,
// both speeding up and slowing down with the inertia of real rotors (the horn quickly, the drum lazily).
#pragma once
#include "Common.h"
#include <array>
#include <random>

namespace lgn {

class ElectricKeys {
public:
    // models: 0 tine piano, 1 reed piano, 2.. organ registrations (drawbars 0..8 per footage)
    enum Model { Tine = 0, Reed = 1, OrganFirst = 2 };
    static constexpr int kVoices = 48;
    struct Registration { std::array<int, 9> bars; bool perc; };
    static const std::vector<Registration>& registrations() {
        static const std::vector<Registration> r = {
            { { 8, 8, 8, 8, 0, 0, 0, 0, 0 }, false },   // gospel: 8888
            { { 8, 8, 8, 0, 0, 0, 0, 0, 0 }, true },    // jazz: 888 with third percussion
            { { 8, 8, 8, 8, 8, 8, 8, 8, 8 }, false },   // full organ
            { { 0, 0, 8, 3, 0, 0, 0, 0, 0 }, false },   // soft ballad: 0083
            { { 8, 0, 0, 0, 0, 0, 0, 0, 8 }, false },   // whistle: 16' and 1'
        };
        return r;
    }

    void prepare(double rate) {
        sr = rate;
        for (auto& v : voices) v.active = false;
        hornDelay[0].prepare((int)(0.004 * sr) + 8); hornDelay[1].prepare((int)(0.004 * sr) + 8);
        split[0].set(Svf::lowpass, sr, 800, 0.6); split[1].set(Svf::lowpass, sr, 800, 0.6);
        for (auto& f : split) f.reset();
        reedBody[0].set(Svf::bell, sr, 900, 0.8, 4); reedBody[1].set(Svf::bell, sr, 900, 0.8, 4);
        reedTop[0].set(Svf::lowpass, sr, 5200, 0.6); reedTop[1].set(Svf::lowpass, sr, 5200, 0.6);
        tineTop[0].set(Svf::lowpass, sr, 9000, 0.6); tineTop[1].set(Svf::lowpass, sr, 9000, 0.6);
        organTop[0].set(Svf::lowpass, sr, 7000, 0.6); organTop[1].set(Svf::lowpass, sr, 7000, 0.6);
        for (auto* fs : { &reedBody, &reedTop, &tineTop, &organTop }) for (auto& f : *fs) f.reset();
        bufT.assign(16384, 0.0); bufR.assign(16384, 0.0); bufO.assign(16384, 0.0);
        bufTR.assign(16384, 0.0); bufRR.assign(16384, 0.0); bufOR.assign(16384, 0.0);
        hornSpeed = slowHorn; drumSpeed = slowDrum;
    }
    // per block: character (bark / drive of the pickups), colour (ding / key click), tremolo depth and rate
    void setControls(double character, double colour, double trem, double tremHz, bool fastRotor) {
        ch = clampv(character, 0.0, 1.0); col = clampv(colour, 0.0, 1.0); tremDepth = clampv(trem, 0.0, 1.0); tremRate = tremHz; fast = fastRotor;
    }
    void setBend(double semis) { bendSemis = semis; }
    void setPedal(bool down) {
        pedalDown = down;
        if (!down) for (auto& v : voices) if (v.active && v.pedalHeld && !v.keyDown) { v.pedalHeld = false; v.releasing = true; }
    }

    void noteOn(int model, int key, int note, double vel, double gainDb, double pan, double cents) {
        Voice& v = freeVoice();
        v = Voice{};
        v.active = true; v.model = model; v.key = key; v.note = note; v.keyDown = true; v.order = ++counter;
        v.vel = clampv(vel, 0.0, 1.0); v.gain = dbToGain(gainDb); v.pan = clampv(pan + (note - 60) / 60.0 * 0.25, -1.0, 1.0); v.cents = cents;
        const double f = 440.0 * std::exp2((note - 69) / 12.0);
        v.f = f;
        if (model == Tine) {
            v.amp = 0.18 + 0.82 * std::pow(v.vel, 1.5);
            v.tau1 = clampv(6.5 * std::pow(110.0 / f, 0.55), 0.7, 9.0);
            v.tau2 = 0.05 + 0.18 * std::pow(110.0 / f, 0.3);
            v.ding = (0.12 + 0.5 * v.vel) * (0.3 + 1.4 * col);
            v.ratio2 = 7.05 + 0.15 * uni(rng);
        } else if (model == Reed) {
            v.amp = 0.15 + 0.85 * std::pow(v.vel, 1.2);
            v.tau1 = clampv(3.6 * std::pow(110.0 / f, 0.6), 0.45, 4.5);
            v.tau2 = 0.04;
            v.ding = 0.25 * v.vel * (0.4 + col);
            v.ratio2 = 6.27;
        } else {
            const auto& reg = registrations()[(size_t)clampv(model - OrganFirst, 0, (int)registrations().size() - 1)];
            static const double ratio[9] = { 0.5, 1.5, 1, 2, 3, 4, 5, 6, 8 };
            for (int b = 0; b < 9; b++) {
                double fr = f * ratio[b];
                while (fr > 5900) fr *= 0.5;           // the generator's top wheels fold back
                while (fr < 32.7 && b == 0) fr *= 2;    // and the bottom ones on the 16' below C1
                v.barF[(size_t)b] = fr;
                v.barA[(size_t)b] = reg.bars[(size_t)b] == 0 ? 0.0 : std::pow(10.0, (reg.bars[(size_t)b] - 8) * 3.0 / 20.0);
            }
            bool anyHeld = false; for (auto& o : voices) if (&o != &v && o.active && o.keyDown && o.model >= OrganFirst) anyHeld = true;
            v.perc = reg.perc && !anyHeld;     // single trigger: only when no other key is down
            v.amp = 1.0;
        }
        for (double& ph : v.phase) ph = uni(rng) * 0.5 + 0.5;
    }
    void noteOff(int key) {
        for (auto& v : voices) if (v.active && v.keyDown && v.key == key) {
            v.keyDown = false;
            if (pedalDown && v.model < OrganFirst) v.pedalHeld = true; else v.releasing = true;
        }
    }
    void allOff() { for (auto& v : voices) if (v.active) { v.keyDown = false; v.releasing = true; } }
    int activeVoices() const { int c = 0; for (auto& v : voices) c += v.active; return c; }
    void sounding(std::array<float, 128>& out) const {
        for (auto& v : voices) if (v.active && v.key >= 0 && v.key < 128) out[(size_t)v.key] = std::max(out[(size_t)v.key], (float)std::min(1.0, v.env * (v.releasing ? 0.6 : 1.0)));
    }

    // adds into L and R
    void process(float* L, float* R, int n) {
        if ((int)bufT.size() < n) return;
        std::fill(bufT.begin(), bufT.begin() + n, 0.0); std::fill(bufR.begin(), bufR.begin() + n, 0.0); std::fill(bufO.begin(), bufO.begin() + n, 0.0);
        std::fill(bufTR.begin(), bufTR.begin() + n, 0.0); std::fill(bufRR.begin(), bufRR.begin() + n, 0.0); std::fill(bufOR.begin(), bufOR.begin() + n, 0.0);
        bool any[3] = { false, false, false };
        const double bendMul = std::exp2(bendSemis / 12.0);
        for (auto& v : voices) {
            if (!v.active) continue;
            const int bus = v.model == Tine ? 0 : v.model == Reed ? 1 : 2;
            any[bus] = true;
            double* outL = bus == 0 ? bufT.data() : bus == 1 ? bufR.data() : bufO.data();
            double* outR = bus == 0 ? bufTR.data() : bus == 1 ? bufRR.data() : bufOR.data();
            const double pl = std::cos((v.pan + 1) * kPi / 4) * std::sqrt(2.0), pr = std::sin((v.pan + 1) * kPi / 4) * std::sqrt(2.0);
            const double fmul = bendMul * std::exp2(v.cents / 1200.0);
            for (int i = 0; i < n; i++) {
                const double y = v.model >= OrganFirst ? organSample(v, fmul) : v.model == Tine ? tineSample(v, fmul) : reedSample(v, fmul);
                if (!v.active) break;
                outL[i] += y * v.gain * pl; outR[i] += y * v.gain * pr;
            }
        }
        // tine bus: suitcase stereo tremolo (an auto-pan between the two speakers)
        if (any[0] || tailT > 0) {
            tailT = any[0] ? (int)(0.5 * sr) : tailT - n;
            for (int i = 0; i < n; i++) {
                tremPh += tremRate / sr; if (tremPh >= 1) tremPh -= 1;
                const double s = std::sin(2 * kPi * tremPh);
                const double l = tineTop[0].process(bufT[(size_t)i]) * (1 - 0.5 * tremDepth * (1 + s));
                const double r = tineTop[1].process(bufTR[(size_t)i]) * (1 - 0.5 * tremDepth * (1 - s));
                L[i] += (float)(l * 0.2); R[i] += (float)(r * 0.2);
            }
        }
        // reed bus: amplitude tremolo, the body's nasal midrange
        if (any[1] || tailR > 0) {
            tailR = any[1] ? (int)(0.5 * sr) : tailR - n;
            for (int i = 0; i < n; i++) {
                tremPh2 += tremRate / sr; if (tremPh2 >= 1) tremPh2 -= 1;
                const double a = 1 - tremDepth * 0.7 * (0.5 + 0.5 * std::sin(2 * kPi * tremPh2));
                L[i] += (float)(reedTop[0].process(reedBody[0].process(bufR[(size_t)i])) * a * 0.2);
                R[i] += (float)(reedTop[1].process(reedBody[1].process(bufRR[(size_t)i])) * a * 0.2);
            }
        }
        // organ bus: rotary speaker
        if (any[2] || tailO > 0) {
            tailO = any[2] ? (int)(1.5 * sr) : tailO - n;
            const double hornTarget = fast ? fastHorn : std::max(0.3, tremRate * 0.15);
            const double drumTarget = fast ? fastDrum : std::max(0.25, tremRate * 0.13);
            const double hornK = 1.0 - std::exp(-1.0 / (0.9 * sr)), drumK = 1.0 - std::exp(-1.0 / (3.5 * sr));
            const double depth = tremDepth;
            for (int i = 0; i < n; i++) {
                hornSpeed += (hornTarget - hornSpeed) * hornK; drumSpeed += (drumTarget - drumSpeed) * drumK;
                hornPh += hornSpeed / sr; if (hornPh >= 1) hornPh -= 1;
                drumPh += drumSpeed / sr; if (drumPh >= 1) drumPh -= 1;
                const double x = 0.5 * (bufO[(size_t)i] + bufOR[(size_t)i]) * 0.32;
                const double lo = split[0].process(x), hi = x - lo;
                // horn: two mics either side; doppler from a moving delay, swirl from level and pan
                const double hs = std::sin(2 * kPi * hornPh), hc = std::cos(2 * kPi * hornPh);
                hornDelay[0].push(hi);
                const double dl = (0.0012 + 0.0009 * hs * depth) * sr, dr = (0.0012 - 0.0009 * hs * depth) * sr;
                const double hl = hornDelay[0].read(dl) * (1 - 0.45 * depth * (0.5 + 0.5 * hc));
                const double hr = hornDelay[0].read(dr) * (1 - 0.45 * depth * (0.5 - 0.5 * hc));
                const double ds = std::sin(2 * kPi * drumPh);
                const double dlv = lo * (1 - 0.25 * depth * (0.5 + 0.5 * ds)), drv = lo * (1 - 0.25 * depth * (0.5 - 0.5 * ds));
                const double dry = x * (1 - depth);
                const double l = organTop[0].process(dry + depth * (hl + dlv)), r = organTop[1].process(dry + depth * (hr + drv));
                L[i] += (float)l; R[i] += (float)r;
            }
        }
    }

private:
    struct Voice {
        bool active = false, keyDown = false, pedalHeld = false, releasing = false, perc = false;
        int model = 0, key = -1, note = 60; uint64_t order = 0;
        double vel = 0.8, gain = 1, pan = 0, cents = 0, f = 440, amp = 1, tau1 = 3, tau2 = 0.1, ding = 0.3, ratio2 = 7;
        double t = 0, env = 0, rel = 1, thump = 0;
        std::array<double, 9> phase{}, barF{}, barA{};
        double percEnv = 1;
        uint32_t noise = 12345;
        double lp = 0, hp = 0, hpx = 0;
    };
    std::array<Voice, kVoices> voices{};
    double sr = 44100, ch = 0.5, col = 0.3, tremDepth = 0, tremRate = 5.5, bendSemis = 0; bool fast = false, pedalDown = false;
    double tremPh = 0, tremPh2 = 0.25, hornPh = 0, drumPh = 0.3, hornSpeed = 0.8, drumSpeed = 0.7;
    static constexpr double slowHorn = 0.8, slowDrum = 0.7, fastHorn = 6.8, fastDrum = 5.9;
    int tailT = 0, tailR = 0, tailO = 0;
    uint64_t counter = 0;
    std::array<Svf, 2> split{}, reedBody{}, reedTop{}, tineTop{}, organTop{};
    struct Line { std::vector<double> b; int w = 0; void prepare(int n) { b.assign((size_t)n, 0.0); w = 0; }
        void push(double x) { b[(size_t)w] = x; w = (w + 1) % (int)b.size(); }
        double read(double d) const { const int N = (int)b.size(); double p = w - 1 - d; while (p < 0) p += N; const int i = (int)p; const double fr = p - i; return b[(size_t)i] * (1 - fr) + b[(size_t)((i + 1) % N)] * fr; } };
    std::array<Line, 2> hornDelay;
    std::vector<double> bufT, bufR, bufO, bufTR, bufRR, bufOR;
    std::mt19937 rng{ 99 }; std::uniform_real_distribution<double> uni{ -1.0, 1.0 };

    Voice& freeVoice() {
        for (auto& v : voices) if (!v.active) return v;
        Voice* best = nullptr;
        for (auto& v : voices) if (v.releasing && (!best || v.env < best->env)) best = &v;
        if (!best) for (auto& v : voices) if (!best || v.order < best->order) best = &v;
        return *best;
    }
    static double white(uint32_t& s) { s = s * 1664525u + 1013904223u; return (double)(int32_t)s / 2147483648.0; }

    // envelope shared by the pianos: struck, decaying, damped on release
    bool pianoEnv(Voice& v, double& e1, double& e2) {
        v.t += 1.0 / sr;
        if (v.releasing) { v.rel *= std::exp(-1.0 / (0.09 * sr)); if (v.rel < 1e-4) { v.active = false; return false; } }
        e1 = std::exp(-v.t / v.tau1) * v.rel;
        e2 = std::exp(-v.t / v.tau2) * v.rel;
        v.env = e1;
        if (e1 < 1e-4) { v.active = false; return false; }
        return true;
    }

    double tineSample(Voice& v, double fmul) {
        double e1, e2;
        if (!pianoEnv(v, e1, e2)) return 0;
        const double w = 2 * kPi * v.f * fmul / sr;
        v.phase[0] += w; if (v.phase[0] > 2 * kPi) v.phase[0] -= 2 * kPi;
        v.phase[1] += w * v.ratio2; if (v.phase[1] > 2 * kPi) v.phase[1] -= 2 * kPi;
        // the tine's displacement at the pickup; a short attack so the hammer contact isn't a click
        const double atk = std::min(1.0, v.t * sr / 24.0);
        const double x = v.amp * atk * (e1 * std::sin(v.phase[0]) + v.ding * e2 * std::sin(v.phase[1]));
        // pickup: a sigmoid of position, off centre by q (more off centre = more bark)
        const double q = 0.15 + 0.75 * ch, h = 0.55;
        auto sig = [&](double z) { return z / std::sqrt(z * z + h * h); };
        double y = (sig(x + q) - sig(q)) * 1.25;
        // hammer thump
        if (v.t < 0.012) { v.lp += (white(v.noise) - v.lp) * 0.08; y += v.lp * (0.012 - v.t) / 0.012 * 0.35 * v.vel; }
        // DC from the asymmetric pickup
        v.hp = y - v.hpx + 0.9995 * v.hp; v.hpx = y;
        return v.hp;
    }

    double reedSample(Voice& v, double fmul) {
        double e1, e2;
        if (!pianoEnv(v, e1, e2)) return 0;
        const double w = 2 * kPi * v.f * fmul / sr;
        v.phase[0] += w; if (v.phase[0] > 2 * kPi) v.phase[0] -= 2 * kPi;
        v.phase[1] += w * v.ratio2; if (v.phase[1] > 2 * kPi) v.phase[1] -= 2 * kPi;
        v.phase[2] += w * 2; if (v.phase[2] > 2 * kPi) v.phase[2] -= 2 * kPi;
        const double atk = std::min(1.0, v.t * sr / 16.0);
        const double x = v.amp * atk * (e1 * (std::sin(v.phase[0]) + 0.08 * std::sin(v.phase[2])) + v.ding * e2 * std::sin(v.phase[1]));
        // electrostatic pickup: 1 / (gap - x)
        const double c = 0.3 + 0.45 * ch;
        const double den = std::max(0.25, 1.0 - c * x);
        double y = x / den;
        if (v.t < 0.008) { v.lp += (white(v.noise) - v.lp) * 0.15; y += v.lp * (0.008 - v.t) / 0.008 * 0.25 * v.vel; }
        v.hp = y - v.hpx + 0.9995 * v.hp; v.hpx = y;
        return v.hp * 0.9;
    }

    double organSample(Voice& v, double fmul) {
        v.t += 1.0 / sr;
        // tonewheel organs speak almost at once and stop almost at once
        if (v.releasing) { v.rel -= 1.0 / (0.012 * sr); if (v.rel <= 0) { v.active = false; return 0; } }
        else v.env = std::min(1.0, v.env + 1.0 / (0.004 * sr));
        double y = 0;
        for (int b = 0; b < 9; b++) {
            if (v.barA[(size_t)b] <= 0) continue;
            v.phase[(size_t)b] += 2 * kPi * v.barF[(size_t)b] * fmul / sr; if (v.phase[(size_t)b] > 2 * kPi) v.phase[(size_t)b] -= 2 * kPi;
            const double s = std::sin(v.phase[(size_t)b]);
            y += v.barA[(size_t)b] * (s + 0.02 * s * s);   // a wheel is not quite a pure sine
        }
        y *= 0.16;
        if (v.perc) {   // third harmonic, decaying
            v.percEnv *= std::exp(-1.0 / (0.28 * sr));
            y += 0.35 * v.percEnv * std::sin(3 * v.phase[2]);
        }
        // key click: the contacts closing
        if (v.t < 0.005) { const double nz = white(v.noise); v.lp += (nz - v.lp) * 0.5; y += (nz - v.lp) * (0.005 - v.t) / 0.005 * 0.25 * (0.3 + col); }
        return y * v.env * (v.releasing ? std::max(0.0, v.rel) : 1.0);
    }
};

} // namespace lgn
