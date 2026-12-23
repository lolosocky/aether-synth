// LGN Filter: two multimode filters (fifteen models, from clean state-variable slopes to ladder, diode and MS-20 style
// screaming resonance, combs, vowels and a phaser stage), routed single, serial, parallel, left/right or mid/side, with a
// one-knob DJ mode. Cutoff is driven by an LFO (seven shapes, tempo sync, stereo phase), an envelope follower (own input
// or the sidechain), a sixteen-step sequencer, MIDI keytracking and a MIDI-triggered ADSR. Optional 2x oversampling,
// automatic gain, stereo spread and a resonance guard that keeps self-oscillation from running away.
#pragma once
#include "Common.h"
#include <array>
#include <complex>
#include <atomic>
#include <random>

namespace lgn {

enum FilterModel { fmLp12, fmLp24, fmLadder, fmDiode, fmMs20, fmHp12, fmHp24, fmBp12, fmBp24, fmNotch, fmPeak, fmCombPlus, fmCombMinus, fmVowel, fmPhase, fmCount };
inline const char* const* filterModelNames() {
    static const char* const n[] = { "LP 12", "LP 24", "Ladder", "Diode", "MS-20", "HP 12", "HP 24", "BP 12", "BP 24", "Notch", "Peak", "Comb +", "Comb -", "Vowel", "Phase" };
    return n;
}
enum FilterRouting { frSingle, frSerial, frParallel, frStereo, frMidSide };

struct FilterSlot {
    int model = fmLadder; double cutoffHz = 1000, res = 0.3, drive = 0; bool on = true;
};
struct FilterSettings {
    bool dj = false; double djPos = 0;          // DJ mode: one knob, low-pass to the left, high-pass to the right
    int routing = frSingle;
    FilterSlot a, b; double bMod = 1;           // how much of the modulation reaches B (-1 .. 1: negative sweeps it the other way)
    bool linkB = false; double linkOct = 1;     // B follows A's cutoff, this many octaves apart
    double spreadOct = 0;                       // left lower / right higher
    // LFO
    int lfoShape = 0; double lfoHz = 1; bool lfoSync = false; double lfoBeats = 1; double lfoOct = 0, lfoStereo = 0;
    // envelope follower
    double envAtkMs = 10, envRelMs = 150, envSens = 0.5, envOct = 0; bool envSide = false;
    // steps
    std::array<double, 16> steps{}; int numSteps = 16; double stepBeats = 0.25, stepGlide = 0.1, stepOct = 0;
    // MIDI
    double keytrack = 0, adsrA = 5, adsrD = 300, adsrS = 0, adsrR = 300, adsrOct = 0;
    bool hq = false, autoGain = true;
    double mix = 1, outputDb = 0;
};

namespace flt {
// one filter, one channel, run at the (possibly oversampled) rate fs
struct Core {
    double s1 = 0, s2 = 0, s3 = 0, s4 = 0;           // general state (SVF pair / ladder stages)
    double t1 = 0, t2 = 0;                           // second SVF stage
    double ap[6] = {}, apFb = 0;                     // phase stage
    std::array<std::array<double, 2>, 3> vow{};      // vowel formants (ic1, ic2)
    std::vector<float> comb; int cw = 0; double combLp = 0, warm = 1;
    void prepare(double fs) { comb.assign((size_t)(fs / 18.0) + 8, 0.0f); reset(); }
    void reset() { s1 = s2 = s3 = s4 = t1 = t2 = 0; for (auto& a : ap) a = 0; apFb = 0; for (auto& v : vow) v = { 0, 0 }; std::fill(comb.begin(), comb.end(), 0.0f); cw = 0; combLp = 0; warm = 0; }

    // one SVF step (Simper). Returns lp / bp / hp.
    static void svf(double x, double g, double k, double& ic1, double& ic2, double& lp, double& bp, double& hp) {
        const double a1 = 1 / (1 + g * (g + k)), a2 = g * a1, a3 = g * a2;
        const double v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2;
        lp = v2; bp = v1; hp = x - k * v1 - v2;
    }

    // cutHz and res (0..1) may change every sample; drive (0..1) adds gain into the nonlinear models
    double process(int model, double x, double cutHz, double res, double drive, double fs) {
        cutHz = clampv(cutHz, 16.0, fs * 0.45);
        const double g = std::tan(kPi * cutHz / fs);
        const double dg = 1 + drive * drive * 15;     // drive gain into the shaper (up to about +24 dB)
        switch (model) {
            case fmLp12: case fmHp12: case fmBp12: case fmNotch: case fmPeak: {
                const double k = 2 - 1.96 * res;   // Q from 0.5 to 25
                double lp, bp, hp; const double xin = drive > 0.001 ? std::tanh(x * dg) / std::sqrt(dg) : x;
                svf(xin, g, k, s1, s2, lp, bp, hp);
                if (model == fmLp12) return lp;
                if (model == fmHp12) return hp;
                if (model == fmBp12) return bp * k;
                if (model == fmNotch) return lp + hp;
                return x + bp * k * (1 + 7 * res);  // peak: a resonant boost up to +18 dB
            }
            case fmLp24: case fmHp24: case fmBp24: {
                // two SVFs (Butterworth spacing at low resonance); the resonance goes into the second
                const double k2 = 1.848 - 1.8 * res, k1 = 0.765;
                double lp, bp, hp, lp2, bp2, hp2; const double xin = drive > 0.001 ? std::tanh(x * dg) / std::sqrt(dg) : x;
                svf(xin, g, k1, s1, s2, lp, bp, hp);
                const double mid = model == fmLp24 ? lp : model == fmHp24 ? hp : bp * k1;
                svf(mid, g, k2, t1, t2, lp2, bp2, hp2);
                return model == fmLp24 ? lp2 : model == fmHp24 ? hp2 : bp2 * k2;
            }
            case fmLadder: case fmDiode: {
                // zero-delay ladder: four one-pole stages, tanh at the input (Moog) or at every stage (diode, 303-ish)
                const double G = g / (1 + g);
                const double k = res * (model == fmLadder ? 4.1 : 3.3);
                const double G2 = G * G, G4 = G2 * G2;
                const double S = G * G2 * (1 - G) * s1 + G2 * (1 - G) * s2 + G * (1 - G) * s3 + (1 - G) * s4;
                double u = (x * dg * (1 + 0.6 * k) - k * S) / (1 + k * G4);   // bass kept up as resonance rises
                u = std::tanh(u);
                double y = u; double* st[4] = { &s1, &s2, &s3, &s4 };
                for (int i = 0; i < 4; i++) {
                    double in = y;
                    if (model == fmDiode && i > 0) in = std::tanh(in * 1.3) / 1.3;
                    const double v = (in - *st[i]) * G, o = v + *st[i]; *st[i] = o + v; y = o;
                }
                if (model == fmDiode) y = 0.75 * y + 0.25 * s3;   // between 18 and 24 dB, thinner bass like a 303
                return y / std::max(1.0, std::sqrt(dg) * 0.8);
            }
            case fmMs20: {
                // Sallen-Key style: the resonance path saturates, so it screams and grits instead of ringing clean
                const double k = 2 - 1.99 * res;
                double lp, bp, hp; svf(std::tanh(x * dg) / std::sqrt(dg) * 1.2, g, k, s1, s2, lp, bp, hp);
                s1 = std::tanh(s1 * 0.9) / 0.9;   // clip the band state: the MS-20 growl
                return lp;
            }
            case fmCombPlus: case fmCombMinus: {
                // a comb tuned to the cutoff (the fundamental), resonance is the feedback, damped a little
                const int n = (int)comb.size();
                const double d = clampv(fs / cutHz, 2.0, (double)n - 3);
                double rp = cw - d; while (rp < 0) rp += n;
                const int i0 = (int)rp; const double fr = rp - i0;
                const double a = comb[(size_t)i0], b = comb[(size_t)((i0 + 1) % n)];
                const double dl = a + (b - a) * fr;
                const double fb = (model == fmCombPlus ? 1 : -1) * (0.3 + 0.68 * res);
                combLp += (dl - combLp) * 0.6;
                warm = std::min(1.0, warm + 1.0 / (0.004 * fs));   // after a reset the echoes swell in rather than arriving as a step
                const double w = std::tanh(x * dg) / std::sqrt(dg) * (warm * warm * (3 - 2 * warm)) + fb * combLp;
                comb[(size_t)cw] = (float)w; cw = (cw + 1) % n;
                return 0.5 * (x + dl) * (1 - 0.4 * res);
            }
            case fmVowel: {
                static const double F[5][3] = { { 730, 1090, 2440 }, { 530, 1840, 2480 }, { 270, 2290, 3010 }, { 570, 840, 2410 }, { 300, 870, 2240 } };
                const double pos = clampv(std::log2(cutHz / 60.0) / 8.4, 0.0, 1.0) * 4.0;
                const int i = std::min(3, (int)pos); const double f = pos - i;
                const double q = 4 + 14 * res; double sum = 0;
                const double xin = std::tanh(x * dg) / std::sqrt(dg);
                for (int kk = 0; kk < 3; kk++) {
                    const double hz = F[i][kk] * (1 - f) + F[i + 1][kk] * f;
                    double lp, bp, hp; svf(xin, std::tan(kPi * std::min(hz, fs * 0.45) / fs), 1.0 / q, vow[(size_t)kk][0], vow[(size_t)kk][1], lp, bp, hp);
                    sum += bp / q * (kk == 0 ? 2.0 : kk == 1 ? 1.4 : 0.8) * std::sqrt(q);
                }
                return sum;
            }
            case fmPhase: default: {
                // six first-order all-passes at the cutoff with feedback, mixed with the input: a phaser's notches
                const double a = (1 - g) / (1 + g);
                double y = x + apFb * (0.85 * res);
                for (auto& st : ap) { const double o = -a * y + st; st = y + a * o; y = o; }
                apFb = y;
                return 0.5 * (x + y);
            }
        }
    }
};

// analog-prototype magnitude of a model at frequency f (for the display); s = j f / fc
inline double magnitude(int model, double f, double fc, double res, double fs) {
    using C = std::complex<double>;
    const C s(0, f / fc);
    switch (model) {
        case fmLp12: case fmHp12: case fmBp12: case fmNotch: case fmPeak: case fmMs20: {
            const double k = model == fmMs20 ? 2 - 1.99 * res : 2 - 1.96 * res;
            const C den = s * s + k * s + 1.0;
            if (model == fmLp12 || model == fmMs20) return std::abs(1.0 / den);
            if (model == fmHp12) return std::abs(s * s / den);
            if (model == fmBp12) return std::abs(k * s / den);
            if (model == fmNotch) return std::abs((s * s + 1.0) / den);
            return std::abs(1.0 + k * s / den * (1 + 7 * res));
        }
        case fmLp24: case fmHp24: case fmBp24: {
            const double k1 = 0.765, k2 = 1.848 - 1.8 * res;
            const C d1 = s * s + k1 * s + 1.0, d2 = s * s + k2 * s + 1.0;
            if (model == fmLp24) return std::abs(1.0 / (d1 * d2));
            if (model == fmHp24) return std::abs(s * s * s * s / (d1 * d2));
            return std::abs(k1 * s * k2 * s / (d1 * d2));
        }
        case fmLadder: case fmDiode: {
            const double k = res * (model == fmLadder ? 4.1 : 3.3);
            const C p = 1.0 + s; const C d = model == fmLadder ? p * p * p * p + k : p * p * p * (1.0 + 0.33 * s) + k;
            return std::abs((1 + 0.6 * k) / d);
        }
        case fmCombPlus: case fmCombMinus: {
            const double fb = (model == fmCombPlus ? 1 : -1) * (0.3 + 0.68 * res);
            const C z = std::exp(C(0, -2 * kPi * f / fc));
            return std::abs(0.5 * (1.0 + z / (1.0 - fb * 0.6 * z)) * (1 - 0.4 * res));
        }
        case fmVowel: {
            static const double F[5][3] = { { 730, 1090, 2440 }, { 530, 1840, 2480 }, { 270, 2290, 3010 }, { 570, 840, 2410 }, { 300, 870, 2240 } };
            const double pos = clampv(std::log2(fc / 60.0) / 8.4, 0.0, 1.0) * 4.0;
            const int i = std::min(3, (int)pos); const double fr = pos - i;
            const double q = 4 + 14 * res; C sum = 0;
            for (int kk = 0; kk < 3; kk++) {
                const double hz = F[i][kk] * (1 - fr) + F[i + 1][kk] * fr; const C ss(0, f / hz);
                sum += (ss / q) / (ss * ss + ss / q + 1.0) * (kk == 0 ? 2.0 : kk == 1 ? 1.4 : 0.8) * std::sqrt(q);
            }
            return std::abs(sum);
        }
        case fmPhase: default: {
            const C a = (1.0 - s) / (1.0 + s); C y = std::pow(a, 6);
            y = y / (1.0 - 0.85 * res * y);
            return std::abs(0.5 * (1.0 + y));
        }
    }
    (void)fs;
}
} // namespace flt

class FilterDsp {
public:
    void prepare(double rate) {
        sr = rate;
        for (auto& c : cores) for (auto& k : c) k.prepare(sr * 2);
        for (auto& o : osUp) o.reset();
        for (auto& o : osDown) o.reset();
        latency = measureLatency();
        for (auto& d : dry) d.assign(64, 0.0f);
        dpos = 0; env = 0; adsr = 0; adsrStage = 0; held = 0; lfoPh = 0; seqPos = 0; seqNow = 0; shVal = shPrev = 0; shNext = rnd(); gainNow = 1;
        inRms = outRms = 1e-4; modNow = 0;
        for (auto& c : cutS) c = -1;
        hqNow = p.hq;
    }
    void set(const FilterSettings& np) { p = np; }
    int latencySamples() const { return p.hq ? latency : 0; }

    // MIDI: keytrack and the ADSR
    void noteOn(int note, double) { lastNote = note; held++; adsrStage = 1; }
    void noteOff(int) { if (held > 0) held--; if (held == 0) adsrStage = 4; }
    void allNotesOff() { held = 0; adsrStage = 4; }

    // ppq: the host position (when playing); bpm for free-running sync
    void process(float* const* ch, int nch, int n, const float* const* side, int nside, double ppq, double bpm, bool playing) {
        if (p.hq != hqNow) {   // the oversampling switch: start the chain fresh (the host fades the output around it)
            for (auto& c : cores) for (auto& k : c) k.reset();
            for (auto& o : osUp) o.reset();
            for (auto& o : osDown) o.reset();
            hqNow = p.hq;
        }
        // a model change: the new model starts from rest (its old state would ring out as a burst after the host's fade)
        if (modelA() != lastModelA) { for (auto& k : cores[0]) k.reset(); lastModelA = modelA(); }
        if (p.b.model != lastModelB) { for (auto& k : cores[1]) k.reset(); lastModelB = p.b.model; }
        const double fs = p.hq ? sr * 2 : sr;
        const double envA = std::exp(-1.0 / (std::max(0.1, p.envAtkMs) * 0.001 * sr)), envR = std::exp(-1.0 / (std::max(1.0, p.envRelMs) * 0.001 * sr));
        const double cutEase = 1 - std::exp(-1.0 / (0.004 * sr));
        const double gEase = 1 - std::exp(-1.0 / (0.35 * sr));
        const double mixEase = 1 - std::exp(-1.0 / (0.02 * sr));
        const double ppqPerSample = bpm / 60.0 / sr;
        const double outT = dbToGain(p.outputDb);
        for (int i = 0; i < n; i++) {
            const double inL = ch[0][i], inR = nch > 1 ? ch[1][i] : inL;
            // ---- modulation (one value per sample, both channels; the LFO's right side can be phase-shifted)
            double lfoL = 0, lfoR = 0;
            if (p.lfoOct != 0) {
                double ph;
                if (p.lfoSync && playing) ph = (ppq + i * ppqPerSample) / std::max(0.0625, p.lfoBeats);
                else { lfoPh += (p.lfoSync ? bpm / 60.0 / std::max(0.0625, p.lfoBeats) : p.lfoHz) / sr; ph = lfoPh; }
                lfoL = lfo(ph); lfoR = lfo(ph + p.lfoStereo);
            }
            // envelope follower: the sidechain when asked for and present, otherwise the input
            double lvl;
            if (p.envSide && nside > 0) lvl = std::max(std::abs((double)side[0][i]), nside > 1 ? std::abs((double)side[1][i]) : 0.0);
            else lvl = std::max(std::abs(inL), std::abs(inR));
            env = lvl > env ? lvl + (env - lvl) * envA : lvl + (env - lvl) * envR;
            const double envN = std::min(1.0, std::sqrt(env * (0.5 + 15 * p.envSens * p.envSens)));
            // step sequencer
            double seq = 0;
            if (p.stepOct != 0) {
                double sp;
                if (playing) sp = (ppq + i * ppqPerSample) / std::max(0.0625, p.stepBeats);
                else { seqPos += bpm / 60.0 / std::max(0.0625, p.stepBeats) / sr; sp = seqPos; }
                const int ns = clampv(p.numSteps, 1, 16);
                sp = std::fmod(sp, (double)ns); if (sp < 0) sp += ns;
                const int k = (int)sp; const double fr = sp - k;
                const double a = p.steps[(size_t)k], b = p.steps[(size_t)((k + 1) % ns)];
                const double gl = std::max(0.001, p.stepGlide);
                seq = fr < 1 - gl ? a : a + (b - a) * smoothstep((fr - (1 - gl)) / gl);
                seqNow = seq;
            }
            // MIDI ADSR
            advanceAdsr();
            const double key = held > 0 || adsrStage == 4 ? (lastNote - 60) / 12.0 * p.keytrack : 0.0;
            const double base = p.envOct * envN + p.stepOct * seq + p.adsrOct * adsr + key;
            double modL = base + p.lfoOct * lfoL, modR = base + p.lfoOct * lfoR;
            modNow = 0.5 * (modL + modR);
            // ---- cutoffs (eased over 4 ms so a jump in a mod source never clicks)
            double cA[2], cB[2];
            for (int c = 0; c < 2; c++) {
                const double m = c == 0 ? modL : modR, spread = (c == 0 ? -0.5 : 0.5) * p.spreadOct;
                double a, b;
                if (p.dj) {
                    // DJ: the left half sweeps a low-pass down from 20 kHz, the right half a high-pass up from 20 Hz
                    const double x = p.djPos;
                    a = x < 0 ? 20000.0 * std::pow(2.0, x * 8.6) : 20.0 * std::pow(2.0, x * 9.0);
                    b = a;
                } else { a = p.a.cutoffHz; b = p.linkB ? p.a.cutoffHz * std::pow(2.0, p.linkOct) : p.b.cutoffHz; }
                const double tA = std::log2(clampv(a * std::pow(2.0, m + spread), 16.0, 22000.0));
                const double tB = std::log2(clampv(b * std::pow(2.0, m * p.bMod + spread), 16.0, 22000.0));
                if (cutS[c] < 0) { cutS[c] = tA; cutS[c + 2] = tB; }
                cutS[c] += (tA - cutS[c]) * cutEase; cutS[c + 2] += (tB - cutS[c + 2]) * cutEase;
                cA[c] = std::pow(2.0, cutS[c]); cB[c] = std::pow(2.0, cutS[c + 2]);
            }
            uiCutA = (float)cA[0]; uiCutB = (float)cB[0];
            // ---- the filters
            double yL, yR;
            if (p.hq) {
                double aL, bL, aR, bR; osUp[0].upsample(inL, aL, bL); osUp[1].upsample(inR, aR, bR);
                double oL1, oR1, oL2, oR2;
                route(aL, aR, cA, cB, fs, oL1, oR1); route(bL, bR, cA, cB, fs, oL2, oR2);
                yL = osDown[0].downsample(oL1, oL2); yR = osDown[1].downsample(oR1, oR2);
            } else route(inL, inR, cA, cB, fs, yL, yR);
            // ---- automatic gain: match the wet level to the input over ~1 s (never more than +-12 dB)
            if (p.autoGain) {
                inRms += (0.5 * (inL * inL + inR * inR) - inRms) * gEase * 0.3;
                outRms += (0.5 * (yL * yL + yR * yR) - outRms) * gEase * 0.3;
                const double target = inRms > 1e-7 && outRms > 1e-9 ? clampv(std::sqrt(inRms / outRms), 0.25, 4.0) : gainNow;
                gainNow += (target - gainNow) * gEase * 0.05;
            } else gainNow += (1 - gainNow) * gEase;
            yL *= gainNow; yR *= gainNow;
            // ---- resonance guard: a soft ceiling so self-oscillation never runs away
            yL = guard(yL); yR = guard(yR);
            // ---- dry/wet (the dry is delayed to match when oversampling)
            double dL = inL, dR = inR;
            if (p.hq && latency > 0) {
                dry[0][(size_t)dpos] = (float)inL; dry[1][(size_t)dpos] = (float)inR;
                const int rp = (dpos - latency + 64) % 64; dL = dry[0][(size_t)rp]; dR = dry[1][(size_t)rp]; dpos = (dpos + 1) % 64;
            }
            mixNow += (p.mix - mixNow) * mixEase;
            if (outG < 0) outG = outT; outG += (outT - outG) * mixEase; const double out = outG;
            ch[0][i] = (float)((dL + (yL - dL) * mixNow) * out);
            if (nch > 1) ch[1][i] = (float)((dR + (yR - dR) * mixNow) * out);
        }
        uiEnv = (float)std::min(1.0, std::sqrt(env * (0.5 + 15 * p.envSens * p.envSens)));
        uiMod = (float)modNow; uiSeq = (float)seqNow; uiAdsr = (float)adsr;
    }

    // for the display
    std::atomic<float> uiCutA{ 1000 }, uiCutB{ 1000 }, uiEnv{ 0 }, uiMod{ 0 }, uiSeq{ 0 }, uiAdsr{ 0 };
    double sampleRate() const { return sr; }

private:
    static double smoothstep(double x) { x = clampv(x, 0.0, 1.0); return x * x * (3 - 2 * x); }
    double rnd() { return dist(rng); }
    double lfo(double ph) {
        double f = ph - std::floor(ph);
        switch (p.lfoShape) {
            case 0: return std::sin(2 * kPi * f);
            case 1: return 1 - 4 * std::abs(f - 0.5);
            case 2: return 2 * f - 1;
            case 3: return 1 - 2 * f;
            case 4: { const double e = 0.02; return f < 0.5 ? (f < e ? -std::cos(kPi * f / e) : 1.0) : (f < 0.5 + e ? std::cos(kPi * (f - 0.5) / e) : -1.0); }   // square, rounded edges
            case 5: case 6: default: {
                const int cyc = (int)std::floor(ph);
                if (cyc != lastCycle) { lastCycle = cyc; shPrev = shNext; shNext = rnd(); }
                if (p.lfoShape == 5) { const double e = 0.03; return f < e ? shPrev + (shNext - shPrev) * smoothstep(f / e) : shNext; }   // sample & hold (1 ms-ish slew)
                return shPrev + (shNext - shPrev) * smoothstep(f);   // smooth random
            }
        }
    }
    void advanceAdsr() {
        const double dt = 1.0 / sr;
        switch (adsrStage) {
            case 1: adsr += dt / std::max(0.0005, p.adsrA * 0.001); if (adsr >= 1) { adsr = 1; adsrStage = 2; } break;
            case 2: adsr = p.adsrS + (adsr - p.adsrS) * std::exp(-dt / std::max(0.001, p.adsrD * 0.001 / 4.6)); break;
            case 4: adsr *= std::exp(-dt / std::max(0.001, p.adsrR * 0.001 / 4.6)); if (adsr < 1e-4) { adsr = 0; adsrStage = 0; } break;
            default: break;
        }
    }
    static double guard(double x) { const double a = std::abs(x); return a < 0.9 ? x : (x > 0 ? 1 : -1) * (0.9 + 0.35 * std::tanh((a - 0.9) / 0.35)); }

    void route(double l, double r, const double* cA, const double* cB, double fs, double& ol, double& orr) {
        auto A = [&](int c, double x) { return cores[0][(size_t)c].process(modelA(), x, cA[c], resA(), p.a.drive, fs); };
        auto B = [&](int c, double x) { return cores[1][(size_t)c].process(p.b.model, x, cB[c], p.b.res, p.b.drive, fs); };
        if (p.dj) {
            // near the centre the filter fades out entirely (no step at zero)
            const double w = clampv((std::abs(p.djPos) - 0.01) / 0.06, 0.0, 1.0);
            const double fl = A(0, l), fr = A(1, r);
            ol = l + (fl - l) * w; orr = r + (fr - r) * w; return;
        }
        switch (p.routing) {
            case frSerial: ol = p.b.on ? B(0, A(0, l)) : A(0, l); orr = p.b.on ? B(1, A(1, r)) : A(1, r); break;
            case frParallel: ol = A(0, l); orr = A(1, r); if (p.b.on) { ol = 0.5 * (ol + B(0, l)); orr = 0.5 * (orr + B(1, r)); } break;
            case frStereo: ol = A(0, l); orr = p.b.on ? B(1, r) : A(1, r); break;
            case frMidSide: {
                const double m = 0.5 * (l + r), s = 0.5 * (l - r);
                const double fm = A(0, m), fsd = p.b.on ? B(1, s) : s;
                ol = fm + fsd; orr = fm - fsd; break;
            }
            default: ol = A(0, l); orr = A(1, r); break;
        }
    }
    int lastModelA = -1, lastModelB = -1; double outG = -1;
    int modelA() const { return p.dj ? (p.djPos < 0 ? fmLp24 : fmHp24) : p.a.model; }
    double resA() const { return p.a.res; }
    int measureLatency() {
        Oversampler2x u, d; int best = 0; double mx = 0;
        for (int i = 0; i < 64; i++) {
            double a, b; u.upsample(i == 0 ? 1.0 : 0.0, a, b);
            const double y = d.downsample(a, b);
            if (std::abs(y) > mx) { mx = std::abs(y); best = i; }
        }
        return best;
    }

    FilterSettings p; double sr = 48000;
    std::array<std::array<flt::Core, 2>, 2> cores;   // [filter][channel]
    std::array<Oversampler2x, 2> osUp, osDown;
    std::array<std::vector<float>, 2> dry; int dpos = 0, latency = 0; bool hqNow = false;
    double env = 0, adsr = 0; int adsrStage = 0, held = 0, lastNote = 60;
    double lfoPh = 0, seqPos = 0, seqNow = 0, shPrev = 0, shNext = 0, shVal = 0; int lastCycle = -1;
    std::array<double, 4> cutS{ -1, -1, -1, -1 };
    double gainNow = 1, inRms = 1e-4, outRms = 1e-4, mixNow = 1, modNow = 0;
    std::mt19937 rng{ 7 }; std::uniform_real_distribution<double> dist{ -1.0, 1.0 };
};

} // namespace lgn
