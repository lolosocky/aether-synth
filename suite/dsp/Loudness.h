// LGN Meter: loudness to ITU-R BS.1770-4 / EBU R128.
//  - K-weighting (the standard's high shelf + high-pass, derived for any sample rate)
//  - momentary (400 ms), short-term (3 s), integrated (gated: absolute -70 LUFS, relative -10 LU)
//  - loudness range (LRA: short-term values gated at -70 / -20 LU, 10th to 95th percentile)
//  - true peak (4x oversampled), sample peak, PLR, correlation
// Audio passes through untouched.
#pragma once
#include "Common.h"
#include "Clip.h"   // HalfBand
#include <atomic>

namespace lgn {

class LoudnessDsp {
public:
    void prepare(double rate) {
        sr = rate;
        // K-weighting, as derived in libebur128 for arbitrary rates
        {   const double f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196;
            const double K = std::tan(kPi * f0 / sr), Vh = std::pow(10.0, G / 20.0), Vb = std::pow(Vh, 0.4996667741545416), a0 = 1 + K / Q + K * K;
            s1 = { (Vh + Vb * K / Q + K * K) / a0, 2 * (K * K - Vh) / a0, (Vh - Vb * K / Q + K * K) / a0, 2 * (K * K - 1) / a0, (1 - K / Q + K * K) / a0 }; }
        {   const double f0 = 38.13547087602444, Q = 0.5003270373238773, K = std::tan(kPi * f0 / sr), d = 1 + K / Q + K * K;
            s2 = { 1, -2, 1, 2 * (K * K - 1) / d, (1 - K / Q + K * K) / d }; }
        step = std::max(1, (int)std::lround(sr * 0.1));
        for (auto& b : tp) { b[0].design(49, 9.0); b[1].design(33, 8.0); }
        reset();
    }
    void reset() {
        for (auto& z : st) z = {};
        acc[0] = acc[1] = 0; inStep = 0; steps.fill({ 0, 0 }); nSteps = 0; blocks.clear(); shortTerm.clear();
        for (auto& b : tp) { b[0].reset(); b[1].reset(); }
        mom = shortL = integ = lra = -std::numeric_limits<double>::infinity();
        truePeak = samplePeak = 0; lr = ll = rr = 0; lraCountdown = 0;
    }

    // readings (dB / LUFS / LU), updated every 100 ms
    double momentary() const { return mom; }
    double shortTermL() const { return shortL; }
    double integrated() const { return integ; }
    double range() const { return lra; }
    double truePeakDb() const { return gainToDb(truePeak + 1e-12); }
    double samplePeakDb() const { return gainToDb(samplePeak + 1e-12); }
    double correlation() const { const double d = std::sqrt(ll * rr); return d > 1e-12 ? clampv(lr / d, -1.0, 1.0) : 1.0; }
    int stepCount() const { return stepsDone; }   // bumps every 100 ms (for the history graph)

    void process(const float* const* ch, int nch, int n) {
        nch = std::min(nch, 2);
        const double avg = std::exp(-1.0 / (0.3 * sr));
        for (int i = 0; i < n; i++) {
            double xs[2] = { ch[0][i], ch[nch > 1 ? 1 : 0][i] };
            for (int c = 0; c < nch; c++) {
                const double y = s2.run(s1.run(xs[c], st[(size_t)c][0], st[(size_t)c][1]), st[(size_t)c][2], st[(size_t)c][3]);
                acc[c] += y * y;
                // true peak: two half-band stages to 4x
                samplePeak = std::max(samplePeak, std::abs(xs[c]));
                double a, b; tp[(size_t)c][0].up(xs[c], a, b);
                double q[4]; tp[(size_t)c][1].up(a, q[0], q[1]); tp[(size_t)c][1].up(b, q[2], q[3]);
                for (double v : q) truePeak = std::max(truePeak, std::abs(v));
            }
            if (nch == 1) acc[1] = 0;   // a mono stream counts once (BS.1770 sums channels)
            lr = xs[0] * xs[1] + (lr - xs[0] * xs[1]) * avg; ll = xs[0] * xs[0] + (ll - xs[0] * xs[0]) * avg; rr = xs[1] * xs[1] + (rr - xs[1] * xs[1]) * avg;
            if (++inStep >= step) finishStep();
        }
    }

private:
    struct Biquad {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
        double run(double x, double& z1, double& z2) const { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    } s1, s2;
    static double lufs(double power) { return power > 0 ? -0.691 + 10 * std::log10(power) : -std::numeric_limits<double>::infinity(); }

    void finishStep() {
        // one 100 ms step: mean square per channel, summed over channels
        steps[(size_t)(nSteps % 30)] = { (acc[0] + acc[1]) / inStep, 0 };
        nSteps++; stepsDone++;
        acc[0] = acc[1] = 0; inStep = 0;
        auto meanOf = [&](int count) { if (nSteps < count) return -1.0; double s = 0; for (int k = 0; k < count; k++) s += steps[(size_t)((nSteps - 1 - k) % 30)].first; return s / count; };
        const double m = meanOf(4), s = meanOf(30);
        if (m >= 0) { mom = lufs(m); blocks.add(m); }   // 400 ms blocks, 75% overlap
        if (s >= 0) { shortL = lufs(s); shortTerm.add(s); }
        integ = blocks.gatedMean(10.0);
        if (--lraCountdown <= 0) { lraCountdown = 10; lra = shortTerm.range(); }
    }

    // Loudness values binned at 0.1 LU from -70 to +10 LUFS, with the power summed per bin: the gates and
    // percentiles then cost the same however long the meter has been running (as in libebur128).
    struct Histogram {
        static constexpr int kBins = 800;
        std::array<double, kBins> power{}; std::array<int, kBins> count{};
        void clear() { power.fill(0); count.fill(0); }
        static int bin(double l) { return clampv((int)std::floor((l + 70.0) * 10.0), 0, kBins - 1); }
        void add(double p) { const double l = lufs(p); if (!(l > -70.0)) return; const int b = bin(l); power[(size_t)b] += p; count[(size_t)b]++; }
        double gatedMean(double relLU) const {
            double s = 0; long c = 0; for (int b = 0; b < kBins; b++) { s += power[(size_t)b]; c += count[(size_t)b]; }
            if (c == 0) return -std::numeric_limits<double>::infinity();
            const int from = bin(lufs(s / c) - relLU);
            s = 0; c = 0; for (int b = from; b < kBins; b++) { s += power[(size_t)b]; c += count[(size_t)b]; }
            return c ? lufs(s / c) : -std::numeric_limits<double>::infinity();
        }
        double range() const {
            double s = 0; long c = 0; for (int b = 0; b < kBins; b++) { s += power[(size_t)b]; c += count[(size_t)b]; }
            if (c < 2) return 0;
            const int from = bin(lufs(s / c) - 20.0);
            long total = 0; for (int b = from; b < kBins; b++) total += count[(size_t)b];
            if (total < 2) return 0;
            auto pct = [&](double q) { const long want = (long)std::lround(q * (total - 1)); long run = 0;
                for (int b = from; b < kBins; b++) { run += count[(size_t)b]; if (run > want) return -70.0 + (b + 0.5) / 10.0; } return 10.0; };
            return pct(0.95) - pct(0.10);
        }
    };

    double sr = 48000; int step = 4800, inStep = 0, nSteps = 0, stepsDone = 0, lraCountdown = 0;
    std::array<std::array<double, 4>, 2> st{};
    double acc[2] = { 0, 0 };
    std::array<std::pair<double, double>, 30> steps{};
    Histogram blocks, shortTerm;
    std::array<std::array<HalfBand, 2>, 2> tp;
    double mom = 0, shortL = 0, integ = 0, lra = 0, truePeak = 0, samplePeak = 0, lr = 0, ll = 0, rr = 0;
};

} // namespace lgn
