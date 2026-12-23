// LGN Halo: a warm analog-style polysynth for pads, chords and stabs (Juno, Prophet and OB territory).
//
//   2 oscillators (sine > triangle > saw > pulse, morphing) + sub (square, an octave down) + noise
//   > unison (1-4 per osc, spread across the stereo field) with slow per-voice analog drift
//   > filter per voice (24 or 12 dB ladder low-pass, state-variable high-pass or band-pass) with its own envelope,
//     key tracking and velocity
//   > amp envelope (RC-curved ADSR) and velocity
//   > LFO with a fade-in delay: vibrato, filter sweep, pulse-width and tremolo
//   > drive > ensemble chorus (I, II, I+II) > tempo-synced delay > reverb > width > volume
// Poly (up to 16 voices), mono, or legato with glide.
#pragma once
#include "Haze.h"
#include "Mod.h"
#include "Delay.h"
#include "Reverb.h"

namespace lgn {

struct HaloParams {
    double wave1 = 2, wave2 = 2, pw = 0.5, oct2 = 0, semi2 = 0, detune2 = 7, mix2 = 0.5, sub = 0, noise = 0;
    int unison = 2; double spread = 0.35, drift = 0.3;
    int fType = 0; double cutoff = 2500, res = 0.15, envAmt = 0.3, keyTrack = 0.5, velFilter = 0.3, fDrive = 0.2;
    HzEnv fEnv{ 0.005, 0.6, 0.4, 0.5 }, aEnv{ 0.01, 0.4, 0.85, 0.6 };
    double velAmp = 0.5;
    int lfoShape = 0; double lfoHz = 4.5, lfoDelay = 0.4, vib = 0, lfoFilter = 0, lfoPwm = 0, lfoAmp = 0;
    int mode = 0; double glideMs = 0; int voices = 12; double bendRange = 2;
    int chorus = 1; double drive = 0, delayMix = 0, delayMs = 375, delayFb = 0.35, verbMix = 0.15, verbSize = 0.55, width = 1, volumeDb = 0;
};

class HaloDsp {
public:
    static constexpr int kVoices = 16, kUni = 4;
    void prepare(double rate) {
        sr = rate;
        for (auto& v : voices) v = Voice{};
        chorus.prepare(sr); delay.prepare(sr); verb.prepare(sr);
        keys.clear(); keyOrder = 0; lfoPh = 0; shPrev = 0; lfoBuf.reserve(16384);
        set(p); setFx();
    }
    void set(const HaloParams& np) { const bool fx = np.chorus != p.chorus; p = np; for (auto& v : voices) { v.fEnv.set(p.fEnv, sr); v.aEnv.set(p.aEnv, sr); } if (fx) setFx(); }
    void setBend(double semis) { bend = semis; }
    void setWheel(double w) { wheel = clampv(w, 0.0, 1.0); }
    void setPedal(bool down) {
        pedal = down;
        if (!down) for (auto& v : voices) if (v.active && v.pedalHeld) { v.pedalHeld = false; v.release(); }
    }

    void noteOn(int note, double vel) {
        keys.push_back({ note, vel, ++keyOrder });
        if (p.mode == 0) {
            Voice& v = steal(note);
            start(v, note, vel, false);
        } else {
            Voice& v = voices[0];
            const bool legato = p.mode == 2 && v.active && v.gate;
            if (v.active && (p.glideMs > 0.5 || legato)) { v.glideFrom = v.pitch; v.glideT = 0; }
            else v.glideT = 1;
            start(v, note, vel, legato);
        }
    }
    void noteOff(int note) {
        for (size_t i = 0; i < keys.size(); i++) if (keys[i].note == note) { keys.erase(keys.begin() + (long)i); break; }
        if (p.mode != 0) {
            Voice& v = voices[0];
            if (v.active && v.note == note) {
                if (!keys.empty()) {   // fall back to the newest key still down
                    const auto k = keys.back();
                    v.glideFrom = v.pitch; v.glideT = 0;
                    start(v, k.note, v.vel, true);
                } else if (pedal) v.pedalHeld = true; else v.release();
            }
            return;
        }
        for (auto& v : voices) if (v.active && v.gate && v.note == note) { if (pedal) v.pedalHeld = true; else v.release(); }
    }
    void allOff() { keys.clear(); for (auto& v : voices) if (v.active) v.release(); }
    int activeVoices() const { int c = 0; for (auto& v : voices) c += v.active; return c; }
    void sounding(std::array<float, 128>& out) const { out.fill(0); for (auto& v : voices) if (v.active && v.note >= 0 && v.note < 128) out[(size_t)v.note] = std::max(out[(size_t)v.note], (float)v.aEnv.v); }

    void process(float* L, float* R, int n, double bpm) {
        for (int i = 0; i < n; i++) { L[i] = 0; R[i] = 0; }
        // LFO (shared, like a vintage poly's single LFO)
        if (lfoBuf.size() < (size_t)n) lfoBuf.resize((size_t)n);
        for (int i = 0; i < n; i++) {
            lfoPh += p.lfoHz / sr;
            if (lfoPh >= 1) { lfoPh -= 1; shPrev = rng.next(); }
            double l;
            switch (p.lfoShape) {
                case 0: l = std::sin(2 * kPi * lfoPh); break;
                case 1: l = 1 - 4 * std::abs(lfoPh - 0.5); break;
                case 2: l = 2 * lfoPh - 1; break;
                case 3: l = lfoPh < 0.5 ? 1 : -1; break;
                default: l = shPrev; break;
            }
            lfoBuf[(size_t)i] = l;
        }
        for (auto& v : voices) if (v.active) render(v, L, R, n);
        // effects
        if (p.drive > 0.005 || driveNow > 1e-4) {   // drive glides (20 ms) and blends in from clean, so it never steps
            const double ease = 1 - std::exp(-1.0 / (0.02 * sr));
            for (int i = 0; i < n; i++) {
                driveNow += (p.drive - driveNow) * ease;
                const double k = 1 + 6 * driveNow * driveNow, comp = 1 / std::tanh(std::min(3.0, k * 0.4)) * 0.4, wet = std::min(1.0, driveNow / 0.02);
                L[i] = (float)(L[i] + (std::tanh(L[i] * k) * comp - L[i]) * wet); R[i] = (float)(R[i] + (std::tanh(R[i] * k) * comp - R[i]) * wet);
            }
        }
        float* ch[2] = { L, R };
        if (p.chorus > 0) chorus.process(ch, 2, n);
        DelayParams dp; dp.timeMs = p.delayMs; dp.feedback = p.delayFb; dp.mix = p.delayMix; dp.lowCutHz = 200; dp.highCutHz = 6000; dp.warmth = 0.3; dp.wow = 0.1; dp.mode = DelayDsp::pingPong;
        (void)bpm;
        delay.set(dp); if (p.delayMix > 0.001 || delayTail > 0) { delay.process(ch, 2, n); delayTail = p.delayMix > 0.001 ? (int)(4 * sr) : delayTail - n; }
        VerbParams vp; vp.character = VerbDsp::hall; vp.sizePct = 30 + 65 * p.verbSize; vp.decayS = 1.0 + 4.5 * p.verbSize; vp.preMs = 18; vp.dampHz = 6000; vp.lowCutHz = 200; vp.mix = p.verbMix; vp.modPct = 40;
        verb.set(vp); if (p.verbMix > 0.001 || verbTail > 0) { verb.process(ch, 2, n); verbTail = p.verbMix > 0.001 ? (int)(8 * sr) : verbTail - n; }
        const double volT = dbToGain(p.volumeDb), wT = p.width;
        if (volNow < 0) { volNow = volT; wNow = wT; }
        const double ease = 1 - std::exp(-1.0 / (0.02 * sr));   // 20 ms: turning or automating them never zippers
        for (int i = 0; i < n; i++) {
            volNow += (volT - volNow) * ease; wNow += (wT - wNow) * ease;
            const double vol = volNow, w = wNow;
            const double mid = 0.5 * (L[i] + R[i]), side = 0.5 * (L[i] - R[i]) * w;
            auto soft = [](double x) { const double a = std::abs(x); return a < 0.8 ? x : std::copysign(0.8 + 0.19 * std::tanh((a - 0.8) / 0.19), x); };
            L[i] = (float)soft((mid + side) * vol); R[i] = (float)soft((mid - side) * vol);
        }
    }
    void setFx() {
        ModParams mp; mp.mode = ModMode::chorus; mp.voices = 2; mp.spreadDeg = 180; mp.feedback = 0; mp.toneHz = 9000; mp.mix = 0.5;
        switch (p.chorus) {
            case 1: mp.rateHz = 0.5; mp.depth = 0.45; mp.delayMs = 9; break;      // I
            case 2: mp.rateHz = 0.83; mp.depth = 0.65; mp.delayMs = 10; break;    // II
            default: mp.rateHz = 6.5; mp.depth = 0.18; mp.delayMs = 8; break;     // I+II: a fast, shallow shimmer
        }
        chorus.set(mp);
    }

private:
    struct Voice {
        bool active = false, gate = false, pedalHeld = false;
        int note = -1; double vel = 0.8; uint64_t order = 0;
        double pitch = 60, glideFrom = 60, glideT = 1, age = 0;
        std::array<double, kUni> ph1{}, ph2{}; double phSub = 0;
        double drift = 0, driftT = 0, driftTarget = 0;
        hz::Adsr fEnv, aEnv;
        std::array<hz::Ladder, 2> lad; std::array<hz::Svf2, 2> svf;
        double g = 0.1, gTarget = 0.1, velG = -1; int ctr = 0;   // velG: the velocity gain, eased so a replayed key never steps
        double pan = 0;
        void release() { gate = false; fEnv.gateOff(); aEnv.gateOff(); }
    };
    std::array<Voice, kVoices> voices{};
    struct Key { int note; double vel; uint64_t order; };
    std::vector<Key> keys; uint64_t keyOrder = 0, counter = 0;
    HaloParams p; double sr = 44100, bend = 0, wheel = 0, volNow = -1, wNow = 1, driveNow = 0; bool pedal = false;
    double lfoPh = 0, shPrev = 0; std::vector<double> lfoBuf;
    hz::Rng rng;
    ModDsp chorus; DelayDsp delay; VerbDsp verb; int delayTail = 0, verbTail = 0;

    Voice& steal(int note) {
        const int maxV = clampv(p.voices, 1, kVoices);
        for (int i = 0; i < maxV; i++) if (voices[(size_t)i].active && voices[(size_t)i].note == note) return voices[(size_t)i];   // same key: reuse
        for (int i = 0; i < maxV; i++) if (!voices[(size_t)i].active) return voices[(size_t)i];
        Voice* best = nullptr;
        for (int i = 0; i < maxV; i++) { auto& v = voices[(size_t)i]; if (!v.gate && (!best || v.aEnv.v < best->aEnv.v)) best = &v; }
        if (!best) for (int i = 0; i < maxV; i++) { auto& v = voices[(size_t)i]; if (!best || v.order < best->order) best = &v; }
        return *best;
    }
    void start(Voice& v, int note, double vel, bool legato) {
        const bool fresh = !v.active;
        v.note = note; v.order = ++counter;
        if (!legato) v.vel = vel;
        if (fresh) {
            v.pitch = note; v.glideFrom = note; v.glideT = 1;
            for (int u = 0; u < kUni; u++) { v.ph1[(size_t)u] = 0.5 + 0.5 * rng.next(); v.ph2[(size_t)u] = 0.5 + 0.5 * rng.next(); }
            v.drift = rng.next() * 0.5; v.driftTarget = rng.next();
            for (auto& l : v.lad) l.reset(); for (auto& s : v.svf) s.reset();
            v.age = 0; v.fEnv.v = 0; v.aEnv.v = 0; v.velG = -1;
        }
        v.pan = (note % 2 ? 1 : -1) * 0.18 + (note - 60) / 48.0 * 0.15;
        v.active = true; v.gate = true; v.pedalHeld = false;
        v.fEnv.set(p.fEnv, sr); v.aEnv.set(p.aEnv, sr);
        if (!legato) { v.fEnv.gateOn(); v.aEnv.gateOn(); v.age = 0; }
        else if (v.aEnv.stage == hz::Adsr::release || v.aEnv.stage == hz::Adsr::idle) { v.fEnv.gateOn(); v.aEnv.gateOn(); }
    }

    void render(Voice& v, float* L, float* R, int n) {
        const int U = clampv(p.unison, 1, kUni);
        const double glideRate = p.glideMs > 0.5 ? 1.0 / (p.glideMs * 0.001 * sr) : 1.0;
        const double velA = 1 - p.velAmp * (1 - v.vel), velEase = 1 - std::exp(-1.0 / (0.003 * sr));
        const double uniNorm = 1.0 / std::sqrt((double)U);
        const double o2 = 12 * p.oct2 + p.semi2 + p.detune2 / 100.0;
        const double l1 = std::sqrt(1 - clampv(p.mix2, 0.0, 1.0)), l2 = std::sqrt(clampv(p.mix2, 0.0, 1.0));
        const double panL = std::cos((v.pan * p.width + 1) * kPi / 4) * std::sqrt(2.0), panR = std::sin((v.pan * p.width + 1) * kPi / 4) * std::sqrt(2.0);
        // per block: each unison voice's pitch ratios (spread, osc 2 offset), the filter's drive makeup and damping
        std::array<double, kUni> ra{}, rb{};
        for (int u = 0; u < U; u++) {
            const double off = U == 1 ? 0.0 : (2.0 * u / (U - 1) - 1);
            const double cents = off * p.spread * 30;
            ra[(size_t)u] = std::exp2(cents / 1200.0); rb[(size_t)u] = std::exp2((o2 + cents / 100.0) / 12.0);
        }
        const double drv = 1 + 2.5 * p.fDrive, drvOut = 1.6 / std::sqrt(drv);
        const double svfK = 2.0 - 1.9 * std::pow(p.res, 0.6);
        for (int i = 0; i < n; i++) {
            // pitch: glide, bend, vibrato (fading in after the LFO delay), drift
            if (v.glideT < 1) { v.glideT = std::min(1.0, v.glideT + glideRate); }
            const double gt = v.glideT; v.pitch = v.glideFrom + (v.note - v.glideFrom) * (1 - (1 - gt) * (1 - gt));
            v.age += 1.0 / sr;
            const double lfoFade = clampv((v.age - p.lfoDelay) / std::max(0.05, p.lfoDelay * 0.6 + 0.05), 0.0, 1.0);
            const double lfo = lfoBuf[(size_t)i] * (p.lfoDelay < 0.01 ? 1.0 : lfoFade);
            const double vibAmt = p.vib + wheel * 0.35;
            if ((++v.ctr & 63) == 0) {   // slow analog drift: a new random target now and then
                v.driftT += 64.0 / sr;
                if (v.driftT > 1.7) { v.driftT = 0; v.driftTarget = rng.next(); }
                v.drift += (v.driftTarget - v.drift) * (64.0 / sr) * 0.8;
            }
            const double semis = v.pitch + bend + vibAmt * 0.5 * lfo + p.drift * 0.12 * v.drift;
            const double f1 = 440.0 * std::exp2((semis - 69) / 12.0);
            const double pw = clampv(p.pw + p.lfoPwm * 0.4 * lfo, 0.05, 0.95);
            double sL = 0, sR = 0;
            for (int u = 0; u < U; u++) {
                const double off = U == 1 ? 0.0 : (2.0 * u / (U - 1) - 1);   // -1..1
                const double fa = f1 * ra[(size_t)u], fb = f1 * rb[(size_t)u];
                const double da = std::min(0.45, fa / sr), db = std::min(0.45, fb / sr);
                double& pa = v.ph1[(size_t)u]; double& pb = v.ph2[(size_t)u];
                pa += da; if (pa >= 1) pa -= 1;
                pb += db; if (pb >= 1) pb -= 1;
                const double s = l1 * hz::morph(p.wave1, pa, da, pw) + l2 * hz::morph(p.wave2, pb, db, pw);
                const double pan = U == 1 ? 0.0 : off * 0.8;
                sL += s * (1 - pan) * 0.5 * uniNorm * 2; sR += s * (1 + pan) * 0.5 * uniNorm * 2;
            }
            // sub (square an octave down) and noise
            const double dsub = std::min(0.45, f1 * 0.5 / sr);
            v.phSub += dsub; if (v.phSub >= 1) v.phSub -= 1;
            const double sub = p.sub * hz::shape(3, v.phSub, dsub, 0.5) * 0.8;
            const double nz = p.noise * rng.next() * 0.5;
            sL += sub + nz; sR += sub + nz;
            // filter
            const double fe = v.fEnv.next();
            if ((v.ctr & 7) == 0) {
                const double oct = p.envAmt * 6.0 * fe + p.keyTrack * (v.pitch - 60) / 12.0 + p.velFilter * 2.0 * (v.vel - 0.7) + p.lfoFilter * 2.0 * lfo;
                const double fc = clampv(p.cutoff * std::exp2(oct), 25.0, sr * 0.45);
                v.gTarget = std::tan(kPi * fc / sr);
            }
            v.g += (v.gTarget - v.g) * 0.3;
            double yL, yR;
            if (p.fType <= 1) {
                const double G = v.g / (1 + v.g);
                yL = v.lad[0].process(sL * 0.5 * drv, G, p.res * 4.0, 0.5, p.fType == 1) * drvOut;
                yR = v.lad[1].process(sR * 0.5 * drv, G, p.res * 4.0, 0.5, p.fType == 1) * drvOut;
            } else {
                const double k = svfK;
                double lp, bp, hp;
                v.svf[0].tick(sL, v.g, k, lp, bp, hp); yL = p.fType == 2 ? hp : bp * 1.4;
                v.svf[1].tick(sR, v.g, k, lp, bp, hp); yR = p.fType == 2 ? hp : bp * 1.4;
            }
            // amp
            const double ae = v.aEnv.next();
            const double trem = 1 - p.lfoAmp * 0.5 * (1 + lfo);
            if (v.velG < 0) v.velG = velA;
            v.velG += (velA - v.velG) * velEase;
            const double gain = ae * v.velG * trem * 0.44;
            L[i] += (float)(yL * gain * panL); R[i] += (float)(yR * gain * panR);
            if (v.aEnv.stage == hz::Adsr::idle) { v.active = false; v.gate = false; break; }
        }
    }
};

} // namespace lgn
