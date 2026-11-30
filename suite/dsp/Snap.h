// LGN Snap: transient shaper. Three envelope followers on the linked stereo level (dB domain):
//   fast    (0.5 ms attack)                 follows hits immediately
//   slowAtt (attack time set by Speed)      lags behind on onsets: fast - slowAtt measures the attack
//   slowRel (release time set by Length)    hangs on after hits:   slowRel - fast measures the sustain
// Attack and Sustain scale those differences into gain, so the shaping follows the material's own dynamics,
// whatever its level. A detector high-pass (Focus) lets it react to the snap of a hit rather than its low end.
#pragma once
#include "Common.h"

namespace lgn {

struct SnapParams {
    double attack = 0, sustain = 0;   // -1..1
    double speedMs = 15;              // attack window
    double lengthMs = 250;            // sustain window
    double focusHz = 20;              // detector high-pass (20 = off)
    double outputDb = 0, mix = 1;
    bool clipGuard = true, delta = false;
};

class SnapDsp {
public:
    void prepare(double rate) { sr = rate; fast = slowA = slowR = -120; gainDb = 0; for (auto& f : hp) f.reset(); outS.setTime(sr, 0.02); outS.reset(dbToGain(p.outputDb)); mixS.setTime(sr, 0.02); mixS.reset(p.mix); }
    void set(const SnapParams& np) { p = np; }
    double gainNowDb() const { return shownDb; }

    void process(float* const* ch, int nch, int n) {
        nch = std::min(nch, 2);
        const double fA = coef(0.5), fR = coef(40), sA = coef(p.speedMs), sR = coef(40), rA = coef(0.5), rR = coef(p.lengthMs);
        const bool focus = p.focusHz > 21;
        if (focus) for (auto& f : hp) f.set(Svf::highpass, sr, p.focusHz, 0.707);
        const double gs = coef(0.3);
        double peak = 0;
        for (int i = 0; i < n; i++) {
            double det = 0;
            for (int c = 0; c < nch; c++) { double x = ch[c][i]; if (focus) x = hp[(size_t)c].process(x); det = std::max(det, std::abs(x)); }
            const double l = gainToDb(det + 1e-9);
            fast = l > fast ? l + (fast - l) * fA : l + (fast - l) * fR;
            slowA = l > slowA ? l + (slowA - l) * sA : l + (slowA - l) * sR;
            slowR = l > slowR ? l + (slowR - l) * rA : l + (slowR - l) * rR;
            const double att = std::max(0.0, fast - slowA), sus = std::max(0.0, slowR - fast);
            // ignore the noise floor so tails of silence are not pumped up
            const double gate = clampv((fast + 70) / 20, 0.0, 1.0);
            const double target = clampv((p.attack * att * 1.2 + p.sustain * sus * 0.9) * gate, -24.0, 18.0);
            gainDb = target + (gainDb - target) * gs;
            const double g = dbToGain(gainDb), og = outS.next(dbToGain(p.outputDb)), mx = mixS.next(p.mix);
            for (int c = 0; c < nch; c++) {
                const double x = ch[c][i];
                double y = x * g;
                y = p.delta ? (y - x) : x + (y - x) * mx;
                y *= og;
                if (p.clipGuard) y = softGuard(y);
                ch[c][i] = (float)y;
            }
            peak = std::abs(gainDb) > std::abs(peak) ? gainDb : peak;
        }
        shownDb = peak;
    }
private:
    // transparent below -1 dBFS, then rounds into 0 dBFS so boosted attacks cannot clip the channel
    static double softGuard(double x) { const double a = std::abs(x), t = 0.89; if (a <= t) return x; return (x < 0 ? -1 : 1) * (t + (1 - t) * std::tanh((a - t) / (1 - t))); }
    double coef(double ms) const { return std::exp(-1.0 / (std::max(ms, 0.01) * 0.001 * sr)); }
    SnapParams p; double sr = 48000;
    double fast = -120, slowA = -120, slowR = -120, gainDb = 0, shownDb = 0;
    std::array<Svf, 2> hp; Smooth outS, mixS;
};

} // namespace lgn
