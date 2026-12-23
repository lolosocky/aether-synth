// LGN Freeze: spectral freeze and blur.
// A short-time Fourier transform (Hann, 4x overlap) with a phase vocoder per bin:
//  - Blur averages each bin's magnitude and frequency over time, smearing a sound into a wash.
//  - Freeze captures one moment and keeps resynthesising it: each bin keeps its own frequency, so pitched material
//    sustains as a steady tone instead of a buzzing loop.
//  - Smear randomises the phases (clean tone to diffuse texture), Shift moves the spectrum in pitch, Tilt darkens or
//    brightens it, Width decorrelates left and right.
// Left and right share one complex FFT (left real, right imaginary), which halves the cost.
#pragma once
#include "Common.h"
#include <atomic>
#include <random>

namespace lgn {

struct FreezeParams {
    bool freeze = false;
    double fadeMs = 300;      // into and out of the freeze
    double blur = 0;          // 0..1 (0 = none, 1 = ~10 s)
    double smear = 0;         // 0..1
    double shift = 0;         // semitones
    double tilt = 0;          // dB per octave around 1 kHz
    double width = 0;         // 0..1
    double mix = 1, outputDb = 0;
    int order = 12;           // FFT size 2^order (10..13)
};

class FreezeDsp {
public:
    // the largest size first, so every buffer already has room when the size changes later (no allocation then)
    void prepare(double rate) { sr = rate; configure(13); configure(p.order); warmLeft = 0; warm = 1; }
    void set(const FreezeParams& np) {
        const bool reorder = np.order != p.order;
        p = np;
        if (reorder && sr > 0) configure(p.order);
    }
    int latency() const { return N; }
    double frozenAmount() const { return f; }
    // grab the sound again on the next frames (e.g. when playback starts with Freeze already on)
    void recapture() { wasFrozen = false; }

    // magnitude spectra for display, in dB, on kDisplay log-spaced bands from 20 Hz to 20 kHz
    static constexpr int kDisplay = 160;
    std::array<std::atomic<float>, kDisplay> showIn{}, showOut{};

    void process(float* const* ch, int nch, int n) {
        nch = std::min(nch, 2);
        const double mixT = p.mix, outT = dbToGain(p.outputDb);
        for (int i = 0; i < n; i++) {
            const double l = ch[0][i], r = nch > 1 ? ch[1][i] : l;
            in[0][(size_t)(N - H + hp)] = (float)l; in[1][(size_t)(N - H + hp)] = (float)r;
            double y[2] = { ready[0][(size_t)hp], ready[1][(size_t)hp] };
            // dry, delayed by the frame so it lines up
            double d[2] = { dry[0][(size_t)dp], dry[1][(size_t)dp] };
            dry[0][(size_t)dp] = (float)l; dry[1][(size_t)dp] = (float)r; if (++dp >= N) dp = 0;
            const double mx = mixS.next(mixT), og = outS.next(outT);
            // after a size change the delay lines restart empty: stay silent until they hold sound again, then fade in
            double gw = 1;
            if (warmLeft > 0) { warmLeft--; gw = 0; } else if (warm < 1) { warm = std::min(1.0, warm + warmStep); gw = warm * warm * (3 - 2 * warm); }
            for (int c = 0; c < nch; c++) ch[c][i] = (float)((d[c] + (y[c] - d[c]) * mx) * og * gw);
            if (++hp == H) { hp = 0; frame(); }
        }
    }

private:
    FreezeParams p; double sr = 0;
    int N = 4096, H = 1024, hp = 0, dp = 0, half = 2048, warmLeft = 0; double warm = 1, warmStep = 0.001;
    Fft fft;
    std::vector<double> win;
    std::array<std::vector<float>, 2> in, ready, dry;
    std::array<std::vector<double>, 2> ola;
    std::vector<std::complex<double>> buf;
    // per channel, per bin
    std::array<std::vector<double>, 2> prevPh, synPh, blurMag, blurAdv, frzMag, frzAdv, widthPh;
    std::vector<double> expected, tiltGain;
    double f = 0, fTarget = 0;   // freeze crossfade, 0 live .. 1 frozen
    bool wasFrozen = false, blurPrimed = false;
    int captureLeft = 0; double capEnergy = 0; bool waiting = false;
    static constexpr double kSilent = 1e-8;   // mean square, about -80 dBFS
    std::mt19937 rng{ 7 };
    std::uniform_real_distribution<double> uni{ -1.0, 1.0 };
    Smooth mixS, outS;

    void configure(int order) {
        order = clampv(order, 10, 13);
        N = 1 << order; H = N / 4; half = N / 2;
        warmLeft = N; warm = 0; warmStep = 1.0 / std::max(1.0, 0.01 * sr);
        fft.init(order);
        win.assign((size_t)N, 0.0);
        for (int i = 0; i < N; i++) win[(size_t)i] = 0.5 - 0.5 * std::cos(2 * kPi * i / N);
        for (int c = 0; c < 2; c++) {
            in[(size_t)c].assign((size_t)N, 0.0f); ready[(size_t)c].assign((size_t)H, 0.0f); dry[(size_t)c].assign((size_t)N, 0.0f);
            ola[(size_t)c].assign((size_t)N, 0.0);
            for (auto* v : { &prevPh[(size_t)c], &synPh[(size_t)c], &blurMag[(size_t)c], &blurAdv[(size_t)c], &frzMag[(size_t)c], &frzAdv[(size_t)c], &widthPh[(size_t)c] })
                v->assign((size_t)half + 1, 0.0);
        }
        // a fixed random phase offset per bin for the right channel (width)
        std::mt19937 wr(11); std::uniform_real_distribution<double> u(-kPi, kPi);
        for (int k = 0; k <= half; k++) widthPh[1][(size_t)k] = u(wr);
        expected.assign((size_t)half + 1, 0.0);
        for (int k = 0; k <= half; k++) expected[(size_t)k] = 2 * kPi * k * H / N;
        buf.assign((size_t)N, {});
        hp = dp = 0; f = 0; wasFrozen = false; blurPrimed = false; captureLeft = 0; capEnergy = 0;
        mixS.setTime(sr, 0.03); mixS.reset(p.mix); outS.setTime(sr, 0.03); outS.reset(dbToGain(p.outputDb));
        tiltGain.assign((size_t)half + 1, 1.0); lastTilt = 1e9;
    }
    double lastTilt = 1e9;

    static double wrap(double a) { return a - 2 * kPi * std::floor((a + kPi) / (2 * kPi)); }

    void frame() {
        // analysis: left in the real part, right in the imaginary part
        for (int i = 0; i < N; i++) buf[(size_t)i] = { in[0][(size_t)i] * win[(size_t)i], in[1][(size_t)i] * win[(size_t)i] };
        double energy = 0;   // mean square of the windowed frame (both channels)
        for (int i = 0; i < N; i++) energy += std::norm(buf[(size_t)i]);
        energy /= (0.375 * N);
        fft.transform(buf.data(), false);
        if (std::abs(p.tilt - lastTilt) > 1e-9) {
            lastTilt = p.tilt;
            for (int k = 0; k <= half; k++) { const double fk = std::max(20.0, k * sr / N); tiltGain[(size_t)k] = std::pow(fk / 1000.0, p.tilt / 6.0206); }
        }
        // the freeze crossfade moves once per frame
        fTarget = p.freeze ? 1.0 : 0.0;
        const double fc = 1 - std::exp(-(double)H / (std::max(1.0, p.fadeMs) * 0.001 * sr));
        // Capturing: when Freeze turns on, the frame holds the last ~N samples, which can be mostly silence if it was
        // switched on right as a sound hits (an automation point on the downbeat). So for one window after it turns on,
        // keep the loudest frame; and if everything so far is silent, keep waiting for sound.
        if (p.freeze && !wasFrozen) { captureLeft = N / H + 1; capEnergy = -1; waiting = false; }
        if (!p.freeze) captureLeft = 0;
        wasFrozen = p.freeze;
        bool capture = false;
        if (captureLeft > 0) {
            if (waiting && energy >= kSilent) { waiting = false; captureLeft = N / H + 1; }   // sound arrived: a fresh window
            if (energy > capEnergy) { capture = true; capEnergy = energy; }
            if (--captureLeft == 0 && capEnergy < kSilent) { captureLeft = 1; waiting = true; }   // only silence yet: wait for sound
        }
        f += (fTarget - f) * fc; if (std::abs(f - fTarget) < 1e-4) f = fTarget;
        const double blurSecs = p.blur <= 0 ? 0.0 : 0.01 * (std::pow(1000.0, p.blur) - 1);
        const double ba = blurSecs <= 0 ? 0.0 : std::exp(-(double)H / (blurSecs * sr));
        const bool live = f <= 0 && ba <= 0.0 && std::abs(p.shift) < 1e-6 && p.smear <= 0;   // nothing to do: pass the frame as it is
        const double ratio = std::pow(2.0, p.shift / 12.0);
        // separate the channels' spectra
        std::array<std::vector<std::complex<double>>, 2>& X = spec;
        for (int c = 0; c < 2; c++) X[(size_t)c].resize((size_t)half + 1);
        for (int k = 0; k <= half; k++) {
            const auto a = buf[(size_t)k], b = std::conj(buf[(size_t)((N - k) % N)]);
            X[0][(size_t)k] = 0.5 * (a + b);
            X[1][(size_t)k] = std::complex<double>(0, -0.5) * (a - b);
        }
        std::array<std::vector<std::complex<double>>, 2>& Y = outSpec;
        for (int c = 0; c < 2; c++) {
            auto& x = X[(size_t)c]; Y[(size_t)c].assign((size_t)half + 1, {});
            auto& pp = prevPh[(size_t)c]; auto& sp = synPh[(size_t)c]; auto& bm = blurMag[(size_t)c]; auto& bv = blurAdv[(size_t)c];
            auto& fm = frzMag[(size_t)c]; auto& fv = frzAdv[(size_t)c];
            // per bin: magnitude and phase advance (frequency), blurred, captured
            for (int k = 0; k <= half; k++) {
                const double mag = std::abs(x[(size_t)k]), ph = std::arg(x[(size_t)k]);
                const double adv = expected[(size_t)k] + wrap(ph - pp[(size_t)k] - expected[(size_t)k]);
                pp[(size_t)k] = ph;
                if (!blurPrimed) { bm[(size_t)k] = mag; bv[(size_t)k] = adv; }
                else { bm[(size_t)k] = mag + (bm[(size_t)k] - mag) * ba; bv[(size_t)k] = adv + (bv[(size_t)k] - adv) * ba; }
                if (capture) { fm[(size_t)k] = ba > 0 ? bm[(size_t)k] : mag; fv[(size_t)k] = ba > 0 ? bv[(size_t)k] : adv; }
            }
            if (live) {
                for (int k = 0; k <= half; k++) { Y[(size_t)c][(size_t)k] = x[(size_t)k] * tiltGain[(size_t)k]; sp[(size_t)k] = std::arg(x[(size_t)k]); }
                continue;
            }
            // resynthesis
            for (int k = 0; k <= half; k++) {
                const double src = k / ratio;
                if (src > half) break;
                const int k0 = (int)src; const double t = src - k0; const int k1 = std::min(half, k0 + 1);
                auto lerp = [&](const std::vector<double>& v) { return v[(size_t)k0] + (v[(size_t)k1] - v[(size_t)k0]) * t; };
                const double liveMag = ba > 0 ? lerp(bm) : std::abs(x[(size_t)k0]) * (1 - t) + std::abs(x[(size_t)k1]) * t;
                const double liveAdv = lerp(bv);
                const double mag = liveMag * (1 - f) + lerp(fm) * f;
                const double adv = (f > 0.5 ? lerp(fv) : liveAdv) * ratio;
                sp[(size_t)k] = wrap(sp[(size_t)k] + adv + p.smear * kPi * uni(rng));
                Y[(size_t)c][(size_t)k] = std::polar(mag * tiltGain[(size_t)k], sp[(size_t)k] + p.width * widthPh[(size_t)c][(size_t)k]);
            }
        }
        blurPrimed = true;
        // display: input left channel and output left channel, peak per log band
        for (int d = 0; d < kDisplay; d++) {
            const double f0 = 20 * std::pow(1000.0, (double)d / kDisplay), f1 = 20 * std::pow(1000.0, (double)(d + 1) / kDisplay);
            int a = (int)(f0 * N / sr), b = std::max(a + 1, (int)(f1 * N / sr)); a = clampv(a, 1, half); b = clampv(b, a + 1, half + 1);
            double mi = 0, mo = 0; for (int k = a; k < b; k++) { mi = std::max(mi, std::abs(X[0][(size_t)k])); mo = std::max(mo, std::abs(Y[0][(size_t)k])); }
            const double norm = 4.0 / N;   // a full-scale sine reads about 0 dB
            showIn[(size_t)d].store((float)gainToDb(mi * norm + 1e-9), std::memory_order_relaxed);
            showOut[(size_t)d].store((float)gainToDb(mo * norm + 1e-9), std::memory_order_relaxed);
        }
        // pack both channels back into one complex spectrum and invert
        for (int k = 0; k <= half; k++) {
            const auto L = Y[0][(size_t)k], R = Y[1][(size_t)k];
            buf[(size_t)k] = L + std::complex<double>(0, 1) * R;
            if (k > 0 && k < half) buf[(size_t)(N - k)] = std::conj(L) + std::complex<double>(0, 1) * std::conj(R);
        }
        fft.transform(buf.data(), true);
        constexpr double norm = 1.0 / 1.5;   // Hann squared at 4x overlap sums to 1.5
        for (int c = 0; c < 2; c++) {
            auto& o = ola[(size_t)c];
            for (int i = 0; i < N; i++) o[(size_t)i] += (c == 0 ? buf[(size_t)i].real() : buf[(size_t)i].imag()) * win[(size_t)i] * norm;
            for (int i = 0; i < H; i++) ready[(size_t)c][(size_t)i] = (float)o[(size_t)i];
            std::move(o.begin() + H, o.end(), o.begin()); std::fill(o.end() - H, o.end(), 0.0);
            std::move(in[(size_t)c].begin() + H, in[(size_t)c].end(), in[(size_t)c].begin());
        }
    }
    std::array<std::vector<std::complex<double>>, 2> spec, outSpec;
};

} // namespace lgn
