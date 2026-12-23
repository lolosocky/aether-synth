// LGN Clipper: a waveshaping clipper for drums, buses and the master.
//  - five shapes: Hard (with a knee), Smooth (sine), Soft (sigmoid), Analog (asymmetric, even harmonics), Tape (tanh)
//  - 1x to 16x oversampling with cascaded half-band stages, so the harmonics clipping creates above Nyquist do not
//    fold back down as aliasing
//  - bass split: a Linkwitz-Riley crossover clips the lows and highs separately, so an 808 does not distort the
//    hats and snares riding on it
//  - strict ceiling (a final sample clamp), auto gain (undoes the input drive), delta (hear only what is removed), mix
#pragma once
#include "Common.h"

namespace lgn {

enum class ClipShape { hard = 0, smooth = 1, soft = 2, analog = 3, tape = 4 };

struct ClipParams {
    double inputDb = 0, ceilingDb = -0.1, outputDb = 0;
    double knee = 0;          // 0..1, Hard only
    double mix = 1;           // 0..1
    ClipShape shape = ClipShape::hard;
    int os = 2;               // oversampling stages: 0 = 1x, 1 = 2x, 2 = 4x, 3 = 8x, 4 = 16x
    double splitHz = 0;       // 0 = off
    bool strict = true, autoGain = false, delta = false;
};

// unity gain up to t, then an exponential approach to 1 with a matching slope at t
inline double softKnee(double a, double t) { return a <= t ? a : t + (1 - t) * (1 - std::exp(-(a - t) / (1 - t))); }

// The transfer curves, on signals scaled so the ceiling is 1. Every shape stays within [-1, 1].
inline double clipCurve(double x, ClipShape s, double knee) {
    const double a = std::abs(x), sg = x < 0 ? -1.0 : 1.0;
    switch (s) {
        case ClipShape::hard: {
            const double k = clampv(knee, 0.0, 1.0) * 0.5;   // half-width of the rounded corner
            if (a <= 1 - k) return x;
            if (a >= 1 + k) return sg;
            const double d = a - (1 - k);
            return sg * (a - d * d / (4 * k));
        }
        case ClipShape::smooth: return a >= 1.5 ? sg : x - 4.0 / 27.0 * x * x * x;   // cubic: unity slope, flat at the ceiling
        case ClipShape::soft: return sg * softKnee(a, 0.5);   // linear to -6 dB, then eases into the ceiling
        case ClipShape::analog:   // the two halves bend at different levels: even harmonics, like a driven stage
            return x >= 0 ? softKnee(a, 0.62) : -softKnee(a, 0.36);
        case ClipShape::tape: return std::tanh(x);
    }
    return clampv(x, -1.0, 1.0);
}

// Half-band 2x resampler (Kaiser-windowed sinc). Lengths are chosen so each stage delays by a whole number of
// samples at the base rate, letting the dry signal line up exactly with the clipped one.
class HalfBand {
public:
    void design(int taps, double beta) {
        T = taps; h.assign((size_t)T, 0.0);
        const int M = (T - 1) / 2; double sum = 0;
        auto i0 = [](double x) { double s = 1, t = 1; for (int k = 1; k < 30; k++) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; };
        for (int i = 0; i < T; i++) {
            const int k = i - M;
            const double sinc = k == 0 ? 0.5 : std::sin(kPi * k / 2.0) / (kPi * k);
            const double r = (double)k / M;
            h[(size_t)i] = sinc * i0(beta * std::sqrt(std::max(0.0, 1 - r * r))) / i0(beta);
            sum += h[(size_t)i];
        }
        for (auto& v : h) v /= sum;
        ev.clear(); od.clear();
        for (int i = 0; i < T; i++) (i % 2 == 0 ? ev : od).push_back(2 * h[(size_t)i]);
        auto nz = [](const std::vector<double>& v) { std::vector<std::pair<int, double>> o; for (int i = 0; i < (int)v.size(); i++) if (std::abs(v[(size_t)i]) > 1e-12) o.push_back({ i, v[(size_t)i] }); return o; };
        hNz = nz(h); evNz = nz(ev); odNz = nz(od);
        inH.assign(2 * ev.size(), 0.0); outH.assign(2 * (size_t)T, 0.0); ip = op = 0;
    }
    void reset() { std::fill(inH.begin(), inH.end(), 0.0); std::fill(outH.begin(), outH.end(), 0.0); ip = op = 0; }
    // one sample in, two out at twice the rate (zero-stuff, then filter)
    void up(double x, double& a, double& b) {
        const int L = (int)ev.size();
        ip = (ip + L - 1) % L; inH[(size_t)ip] = inH[(size_t)ip + L] = x;
        const double* w = inH.data() + ip;
        double sa = 0; for (const auto& t : evNz) sa += t.second * w[t.first];   // half-band: one phase is a single tap
        double sb = 0; for (const auto& t : odNz) sb += t.second * w[t.first];
        a = sa; b = sb;
    }
    // two samples in at twice the rate, one out (filter, keep one)
    double down(double a, double b) {
        push(a);   // keep the sample aligned with the first of the pair, so each stage delays a whole base sample count
        const double* w = outH.data() + op;
        double s = 0; for (const auto& t : hNz) s += t.second * w[t.first];   // every other tap of a half-band is zero
        push(b);
        return s;
    }
private:
    void push(double x) { op = (op + T - 1) % T; outH[(size_t)op] = outH[(size_t)op + T] = x; }
    int T = 0, ip = 0, op = 0;
    std::vector<double> h, ev, od, inH, outH;
    std::vector<std::pair<int, double>> hNz, evNz, odNz;
};

class ClipDsp {
public:
    static constexpr int kMaxStages = 4;

    void prepare(double rate) {
        sr = rate;
        for (auto& c : chans) for (auto& b : c.band) { for (auto& u : b.up) u.reset(); for (auto& d : b.down) d.reset(); b.dc = DcBlock{}; }
        for (auto& c : chans) { c.lp1.reset(); c.lp2.reset(); c.hp1.reset(); c.hp2.reset(); }
        configureSplit();
        // latency: run an impulse through a linear copy of the chain and find where it lands
        // the dry delay is sized once for the deepest oversampling, so changing it later never allocates
        { const int keep = p.os; p.os = kMaxStages; const int most = measureLatency(); p.os = keep; for (auto& c : chans) c.dry.assign((size_t)std::max(1, most) + 1, 0.0f); }
        lat = measureLatency(); dryLen = std::max(1, lat);
        dpos = 0;
        inS.setTime(sr, 0.02); inS.reset(dbToGain(p.inputDb));
        outS.setTime(sr, 0.02); outS.reset(dbToGain(p.outputDb));
        mixS.setTime(sr, 0.02); mixS.reset(p.mix);
        clipDb = 0; inPeak = outPeak = 0;
    }
    void set(const ClipParams& np) {
        const bool resplit = std::abs(np.splitHz - p.splitHz) > 1e-6, reos = np.os != p.os;
        p = np;
        if (resplit && sr > 0) {
            configureSplit();
            // the bands start from silence (stale state from an earlier split bursts), then fade in
            for (auto& c : chans) { for (auto& u : c.band[1].up) u.reset(); for (auto& d : c.band[1].down) d.reset(); c.band[1].dc = DcBlock{}; c.lp1.reset(); c.lp2.reset(); c.hp1.reset(); c.hp2.reset(); }
            warmLeft = std::max(warmLeft, 8); warm = 0;
        }
        if (reos && sr > 0) {
            // a different number of stages: start them from silence (stale filter state from an earlier setting bursts)
            for (auto& c : chans) { for (auto& b : c.band) { for (auto& u : b.up) u.reset(); for (auto& d : b.down) d.reset(); b.dc = DcBlock{}; } std::fill(c.dry.begin(), c.dry.end(), 0.0f); }
            lat = measureLatency(); dryLen = std::max(1, std::min(lat, (int)chans[0].dry.size())); dpos = 0;
            warmLeft = lat + 8; warm = 0;   // silent while the emptied stages fill, then fade in
        }
    }
    int latency() const { return lat; }
    // how far the drive pushes past the ceiling (dB, peak over the last block), and block peaks for the scope
    double clipping() const { return clipDb; }
    float inputPeak() const { return (float)inPeak; }
    float outputPeak() const { return (float)outPeak; }

    void process(float* const* ch, int nch, int n) {
        nch = std::min(nch, 2);
        const double ceil = dbToGain(p.ceilingDb), inv = 1.0 / ceil;
        const int stages = clampv(p.os, 0, kMaxStages);
        const bool split = p.splitHz > 0;
        const double inT = dbToGain(p.inputDb), outT = dbToGain(p.outputDb);
        double over = 0, pin = 0, pout = 0;
        const double warmStep = 1.0 / std::max(1.0, 0.004 * sr);
        for (int i = 0; i < n; i++) {
            const double gin = inS.next(inT), gout = outS.next(outT), mix = mixS.next(p.mix);
            double warmG = 1;
            if (warmLeft > 0) { warmLeft--; warmG = 0; } else if (warm < 1) { warm = std::min(1.0, warm + warmStep); warmG = warm * warm * (3 - 2 * warm); }
            for (int c = 0; c < nch; c++) {
                auto& C = chans[(size_t)c];
                const double x = ch[c][i] * gin;
                pin = std::max(pin, std::abs(x));
                over = std::max(over, std::abs(x) * inv);
                double y, pre = x;
                if (split) {
                    const double lo = C.lp2.process(C.lp1.process(x)), hi = C.hp2.process(C.hp1.process(x));
                    pre = lo + hi;   // the crossover's all-pass sum: the dry path gets the same phase as the bands
                    y = (runBand(C.band[0], lo * inv, stages) + runBand(C.band[1], hi * inv, stages)) * ceil;
                } else y = runBand(C.band[0], x * inv, stages) * ceil;
                if (p.shape == ClipShape::analog) y = C.band[0].dc.process(y);
                if (p.strict) y = clampv(y, -ceil, ceil);
                // the dry signal, delayed to line up with the clipped one
                // the dry path is the untouched input (before the drive), delayed to line up with the clipped one
                const double raw = pre / gin;
                double dry = raw;
                if (lat > 0) { auto& d = C.dry; dry = d[(size_t)dpos]; d[(size_t)dpos] = (float)raw; }
                const double agc = p.autoGain ? 1.0 / gin : 1.0;   // auto gain undoes the drive on the clipped path only
                double outv = p.delta ? (dry * gin - y) * agc : dry + (y * agc - dry) * mix;
                outv *= gout * warmG;
                ch[c][i] = (float)outv;
                pout = std::max(pout, std::abs(outv));
            }
            if (++dpos >= dryLen) dpos = 0;
        }
        clipDb = over > 1 ? gainToDb(over) : 0.0;
        inPeak = pin; outPeak = pout;
    }

private:
    struct DcBlock { double x1 = 0, y1 = 0; double process(double x) { const double y = x - x1 + 0.9995 * y1; x1 = x; y1 = y; return y; } };
    struct Biquad {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
        void reset() { z1 = z2 = 0; }
        double process(double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
        void butter(double f, double fs, bool high) {   // 2nd-order Butterworth (Q = 0.7071)
            const double w = 2 * kPi * f / fs, c = std::cos(w), s = std::sin(w), alpha = s / (2 * 0.70710678118);
            const double a0 = 1 + alpha;
            if (high) { b0 = (1 + c) / 2 / a0; b1 = -(1 + c) / a0; b2 = b0; } else { b0 = (1 - c) / 2 / a0; b1 = (1 - c) / a0; b2 = b0; }
            a1 = -2 * c / a0; a2 = (1 - alpha) / a0;
        }
    };
    // stage 1 is long (it guards the audible band); for stage s, (T - 1) / 2^s is a whole number of base samples
    struct Band {
        std::array<HalfBand, kMaxStages> up, down; DcBlock dc;
        Band() {
            static const int T[kMaxStages] = { 129, 49, 33, 33 };
            static const double beta[kMaxStages] = { 10.0, 9.0, 8.0, 8.0 };
            for (int s = 0; s < kMaxStages; s++) { up[(size_t)s].design(T[s], beta[s]); down[(size_t)s].design(T[s], beta[s]); }
        }
    };
    struct Chan { std::array<Band, 2> band; Biquad lp1, lp2, hp1, hp2; std::vector<float> dry; };

    // clip one sample (already scaled so the ceiling is 1) at 2^stages times the rate
    double runBand(Band& b, double x, int stages) {
        if (stages == 0) return clipCurve(x, p.shape, p.knee);
        double buf[1 << kMaxStages]; int count = 1; buf[0] = x;
        for (int s = 0; s < stages; s++) {   // up: each stage doubles the samples (fed in time order)
            double tmp[1 << kMaxStages];
            for (int k = 0; k < count; k++) tmp[k] = buf[k];
            for (int k = 0; k < count; k++) { double a, c; b.up[(size_t)s].up(tmp[k], a, c); buf[2 * k] = a; buf[2 * k + 1] = c; }
            count *= 2;
        }
        for (int k = 0; k < count; k++) buf[k] = clipCurve(buf[k], p.shape, p.knee);
        for (int s = stages - 1; s >= 0; s--) {   // down: each stage halves them
            for (int k = 0; k < count / 2; k++) buf[k] = b.down[(size_t)s].down(buf[2 * k], buf[2 * k + 1]);
            count /= 2;
        }
        return buf[0];
    }
    void configureSplit() {
        if (p.splitHz <= 0 || sr <= 0) return;
        const double f = clampv(p.splitHz, 20.0, sr * 0.45);
        for (auto& c : chans) { c.lp1.butter(f, sr, false); c.lp2.butter(f, sr, false); c.hp1.butter(f, sr, true); c.hp2.butter(f, sr, true); }
    }
    int measureLatency() {
        const int stages = clampv(p.os, 0, kMaxStages);
        if (stages == 0) return 0;
        Band b; double best = 0; int at = 0;
        const ClipShape keep = p.shape; const double kk = p.knee;
        p.shape = ClipShape::hard; p.knee = 0;   // linear for a small impulse
        for (int i = 0; i < 256; i++) {
            const double y = std::abs(runBand(b, i == 0 ? 0.01 : 0.0, stages));
            if (y > best) { best = y; at = i; }
        }
        p.shape = keep; p.knee = kk;
        return at;
    }

    ClipParams p; double sr = 0;
    std::array<Chan, 2> chans;

    int lat = 0, dpos = 0, dryLen = 1, warmLeft = 0; double warm = 1;
    Smooth inS, outS, mixS;
    double clipDb = 0, inPeak = 0, outPeak = 0;
};

} // namespace lgn
