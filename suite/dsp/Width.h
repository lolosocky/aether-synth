// LGN Width: stereo imager and channel utility.
// Mid/side width (0-200%), mono bass (side removed below a Linkwitz-Riley crossover so the low end stays centred),
// balance, gain, per-channel phase flip, swap, and channel modes (stereo, mono, left only, right only, side only).
// Meters: correlation (-1..+1, averaged over ~300 ms) and a balance reading, plus points for a vectorscope.
#pragma once
#include "Common.h"
#include <atomic>

namespace lgn {

enum class WidthMode { stereo = 0, mono = 1, left = 2, right = 3, side = 4 };

struct WidthParams {
    double width = 1;          // 0..2
    bool monoBass = false; double monoHz = 120;
    double balance = 0;        // -1..1
    double gainDb = 0;
    bool flipL = false, flipR = false, swap = false;
    WidthMode mode = WidthMode::stereo;
};

class WidthDsp {
public:
    void prepare(double rate) {
        sr = rate; for (auto& f : sideHp) f.reset();
        wS.setTime(sr, 0.02); wS.reset(p.width); gS.setTime(sr, 0.02); gS.reset(dbToGain(p.gainDb)); bS.setTime(sr, 0.02); bS.reset(p.balance);
        lr = ll = rr = 0; configured = -1;
    }
    void set(const WidthParams& np) { p = np; }
    double correlation() const { return corr; }
    double balanceReading() const { return bal; }

    // vectorscope points (side, mid), written by the audio thread, read by the editor
    static constexpr int kScope = 1024;
    std::array<std::atomic<float>, kScope * 2> scope{};
    std::atomic<int> scopePos{ 0 };

    void process(float* const* ch, int nch, int n) {
        if (nch < 2) { const double g = dbToGain(p.gainDb); for (int i = 0; i < n; i++) ch[0][i] = (float)(ch[0][i] * g); return; }
        if (p.monoBass && std::abs(configured - p.monoHz) > 1e-6) { for (auto& f : sideHp) f.set(Svf::highpass, sr, p.monoHz); configured = p.monoHz; }
        const double avg = std::exp(-1.0 / (0.3 * sr));
        for (int i = 0; i < n; i++) {
            double L = ch[0][i], R = ch[1][i];
            if (p.flipL) L = -L;
            if (p.flipR) R = -R;
            if (p.swap) std::swap(L, R);
            double M = 0.5 * (L + R), S = 0.5 * (L - R);
            switch (p.mode) {
                case WidthMode::mono: S = 0; break;            // (L + R) / 2 on both sides
                case WidthMode::left: M = L; S = 0; break;     // left channel on both sides
                case WidthMode::right: M = R; S = 0; break;
                case WidthMode::side: M = 0; break;            // what mono would cancel
                case WidthMode::stereo: break;
            }
            if (p.mode == WidthMode::stereo) {
                if (p.monoBass) S = sideHp[0].process(S);
                S *= wS.next(p.width);
            }
            double outL = M + S, outR = M - S;
            // constant-power balance, unity in the centre
            const double b = bS.next(p.balance);
            const double gl = b > 0 ? std::cos(b * kPi / 2) : 1.0, gr = b < 0 ? std::cos(-b * kPi / 2) : 1.0;
            const double g = gS.next(dbToGain(p.gainDb));
            outL *= gl * g; outR *= gr * g;
            ch[0][i] = (float)outL; ch[1][i] = (float)outR;
            // meters
            lr = outL * outR + (lr - outL * outR) * avg; ll = outL * outL + (ll - outL * outL) * avg; rr = outR * outR + (rr - outR * outR) * avg;
            if ((i & 3) == 0) {
                const int k = scopePos.load(std::memory_order_relaxed);
                scope[(size_t)(2 * k)].store((float)(0.5 * (outL - outR)), std::memory_order_relaxed);
                scope[(size_t)(2 * k + 1)].store((float)(0.5 * (outL + outR)), std::memory_order_relaxed);
                scopePos.store((k + 1) % kScope, std::memory_order_relaxed);
            }
        }
        const double den = std::sqrt(ll * rr);
        corr = den > 1e-12 ? clampv(lr / den, -1.0, 1.0) : 1.0;
        bal = (ll + rr) > 1e-12 ? (rr - ll) / (ll + rr) : 0.0;
    }
private:
    WidthParams p; double sr = 48000, configured = -1;
    std::array<LR4, 1> sideHp;
    Smooth wS, gS, bS;
    double lr = 0, ll = 0, rr = 0, corr = 1, bal = 0;
};

} // namespace lgn
