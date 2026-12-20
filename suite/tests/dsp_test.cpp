// DSP tests for the LGN mixing suite (no JUCE). Each test prints one line; the program fails if any check fails.
#include "Eq.h"
#include "GagakuFlute.h"
#include "GagakuPluck.h"
#include "GagakuDrum.h"
#include "Comp.h"
#include "DeEss.h"
#include "Saturate.h"
#include "Reverb.h"
#include "Delay.h"
#include "Limit.h"
#include "Gravity.h"
#include "Duck.h"
#include "Guitar.h"
#include "Distance.h"
#include "Era.h"
#include "Swing.h"
#include "Flipside.h"
#include "Haze.h"
#include "Strike.h"
#include "Chop.h"
#include "Clip.h"
#include "Freeze.h"
#include "Snap.h"
#include "Width.h"
#include "Mod.h"
#include "Loudness.h"
#include "Multiband.h"
#include "Theory.h"
#include "Preview.h"
#include "Resonator.h"
#include "Brass.h"
#include "GuitarChords.h"
#include "Pixel.h"
#include <set>
#include <cstdio>
#include <functional>
#include <random>
#include <string>

using namespace lgn;
static int fails = 0;
static void expect(bool ok, const std::string& what) { std::printf("  %s %s\n", ok ? "ok  " : "FAIL", what.c_str()); if (!ok) fails++; }

// Steady-state gain of a processor at frequency f, in dB (stereo buffers, measured on the left channel).
static double sineGainDb(const std::function<void(float* const*, int)>& proc, double f, double sr, double seconds = 1.0) {
    const int n = (int)(sr * seconds), blk = 256; std::vector<float> L((size_t)n), R((size_t)n);
    for (int i = 0; i < n; i++) L[(size_t)i] = R[(size_t)i] = (float)(0.25 * std::sin(2 * kPi * f * i / sr));
    for (int o = 0; o < n; o += blk) { float* ch[2] = { L.data() + o, R.data() + o }; proc(ch, std::min(blk, n - o)); }
    double si = 0, so = 0; for (int i = n / 2; i < n; i++) { const double x = 0.25 * std::sin(2 * kPi * f * i / sr); si += x * x; so += (double)L[(size_t)i] * L[(size_t)i]; }
    return 10 * std::log10(so / si);
}

static void testEq() {
    std::printf("EQ\n");
    const double sr = 48000;
    {   // flat settings are an exact pass-through
        EqDsp eq; for (int b = 0; b < EqDsp::kBands; b++) { EqBandParams p; p.on = !EqDsp::isCut(b); p.freq = 1000; eq.setBand(b, p); }
        eq.prepare(sr, 2);
        std::vector<float> L(4096), R(4096); std::mt19937 g(1); std::uniform_real_distribution<float> u(-1, 1);
        for (int i = 0; i < 4096; i++) L[(size_t)i] = R[(size_t)i] = u(g);
        auto L0 = L; float* ch[2] = { L.data(), R.data() }; eq.process(ch, 2, 4096);
        double md = 0; for (int i = 0; i < 4096; i++) md = std::max(md, (double)std::abs(L[(size_t)i] - L0[(size_t)i]));
        expect(md < 1e-6, "flat EQ is transparent (max diff " + std::to_string(md) + ")");
    }
    // each band type: measured sine gain matches the display's magnitude
    struct Case { int band; EqBandParams p; };
    std::vector<Case> cases = {
        { EqDsp::bell1, { true, 1000, 6, 1.0, 1 } }, { EqDsp::bell2, { true, 3000, -9, 4.0, 1 } },
        { EqDsp::lowShelf, { true, 120, 5, 0.707, 1 } }, { EqDsp::highShelf, { true, 6000, -4, 0.9, 1 } },
        { EqDsp::lowCut, { true, 100, 0, 0.707, 0 } }, { EqDsp::lowCut, { true, 100, 0, 0.707, 2 } }, { EqDsp::highCut, { true, 8000, 0, 0.707, 1 } } };
    double worst = 0;
    for (auto& c : cases) {
        for (double f : { 40.0, 100.0, 300.0, 1000.0, 2500.0, 3000.0, 6000.0, 12000.0 }) {
            EqDsp eq; for (int b = 0; b < EqDsp::kBands; b++) { EqBandParams off; off.on = false; eq.setBand(b, off); }
            eq.setBand(c.band, c.p); eq.prepare(sr, 2);
            const double meas = sineGainDb([&](float* const* ch, int n) { eq.process(ch, 2, n); }, f, sr, 0.5);
            const double want = gainToDb(EqDsp::bandMagnitude(c.band, c.p, f, sr));
            if (want > -60) worst = std::max(worst, std::abs(meas - want));
        }
    }
    expect(worst < 0.05, "measured response matches the displayed curve (worst " + std::to_string(worst) + " dB)");
    {
        EqBandParams p{ true, 1000, 6, 1.0, 1 };
        expect(std::abs(gainToDb(EqDsp::bandMagnitude(EqDsp::bell1, p, 1000, sr)) - 6) < 0.01, "bell peak is +6 dB at its centre");
        EqBandParams cut{ true, 100, 0, 0.707, 1 };
        expect(std::abs(gainToDb(EqDsp::bandMagnitude(EqDsp::lowCut, cut, 100, sr)) + 3.01) < 0.05, "24 dB low cut is -3 dB at its corner");
        expect(gainToDb(EqDsp::bandMagnitude(EqDsp::lowCut, cut, 25, sr)) < -47, "24 dB low cut is down 48 dB two octaves below");
    }
    {   // a fast sweep must not click: compare against the smooth output's local behaviour
        EqDsp eq; for (int b = 0; b < EqDsp::kBands; b++) { EqBandParams off; off.on = false; eq.setBand(b, off); }
        eq.prepare(sr, 2);
        const int n = 48000; std::vector<float> L((size_t)n), R((size_t)n);
        for (int i = 0; i < n; i++) L[(size_t)i] = R[(size_t)i] = (float)(0.3 * std::sin(2 * kPi * 220 * i / sr));
        double jump = 0; float prev = 0;
        for (int o = 0; o < n; o += 64) {
            EqBandParams p{ (o / 4800) % 2 == 0, 200 + 4000.0 * o / n, (o / 2400) % 2 ? 12.0 : -12.0, 2.0, 1 };   // toggles and jumps
            eq.setBand(EqDsp::bell1, p);
            float* ch[2] = { L.data() + o, R.data() + o }; eq.process(ch, 2, std::min(64, n - o));
            for (int i = o; i < std::min(n, o + 64); i++) { jump = std::max(jump, (double)std::abs(L[(size_t)i] - prev)); prev = L[(size_t)i]; }
        }
        expect(jump < 0.12, "parameter jumps glide without clicks (largest step " + std::to_string(jump) + ")");
    }
}

// Level (RMS dB) of the second half of a processed sine.
static double toneOut(const std::function<void(float* const*, int)>& proc, double f, double amp, double sr, double seconds, double* inDb = nullptr) {
    const int n = (int)(sr * seconds), blk = 256; std::vector<float> L((size_t)n), R((size_t)n);
    for (int i = 0; i < n; i++) L[(size_t)i] = R[(size_t)i] = (float)(amp * std::sin(2 * kPi * f * i / sr));
    for (int o = 0; o < n; o += blk) { float* ch[2] = { L.data() + o, R.data() + o }; proc(ch, std::min(blk, n - o)); }
    double so = 0; for (int i = n / 2; i < n; i++) so += (double)L[(size_t)i] * L[(size_t)i];
    if (inDb) *inDb = gainToDb(amp / std::sqrt(2.0));
    return 10 * std::log10(so / (n - n / 2) + 1e-30);
}

static void testComp() {
    std::printf("Compressor\n");
    const double sr = 48000;
    expect(std::abs(CompDsp::curve(-30, -18, 4, 0) + 30) < 1e-9, "below threshold is untouched");
    expect(std::abs(CompDsp::curve(-6, -18, 4, 0) - (-15)) < 1e-9, "4:1 above threshold: -6 dB in gives -15 dB out");
    expect(std::abs(CompDsp::curve(-18, -18, 4, 6) - (-18 + (0.25 - 1) * 9.0 / 12.0)) < 1e-9, "soft knee is continuous at threshold");
    for (int style = 0; style < 3; style++) {
        CompDsp c; CompParams p; p.thresh = -20; p.ratio = 4; p.kneeDb = 0; p.attackMs = 5; p.releaseMs = 100; p.style = style; c.set(p); c.prepare(sr);
        double in; const double out = toneOut([&](float* const* ch, int n) { c.process(ch, 2, n); }, 1000, 0.5, sr, 1.5, &in);
        // a sine's peak is 3 dB above its RMS; the peak styles see the peak, Glue sees RMS x sqrt2 (= peak for a sine)
        const double peakIn = gainToDb(0.5), want = CompDsp::curve(peakIn, -20, 4, 0) - peakIn;
        const double got = out - in;
        if (style == CompDsp::punch) expect(got < -3 && got > want - 3, "punch (feedback) compresses a loud tone: " + std::to_string(got) + " dB");
        else expect(std::abs(got - want) < 0.8, std::string(style == 0 ? "clean" : "glue") + " gain matches the static curve (" + std::to_string(got) + " vs " + std::to_string(want) + " dB)");
    }
    {   // mix 0 is a perfect bypass
        CompDsp c; CompParams p; p.thresh = -40; p.ratio = 20; p.mix = 0; c.set(p); c.prepare(sr);
        double in; const double out = toneOut([&](float* const* ch, int n) { c.process(ch, 2, n); }, 440, 0.5, sr, 0.5, &in);
        expect(std::abs(out - in) < 0.01, "mix at 0% passes the dry signal");
    }
    {   // release recovers: after a loud burst, quiet signal returns to unity
        CompDsp c; CompParams p; p.thresh = -20; p.ratio = 8; p.releaseMs = 50; c.set(p); c.prepare(sr);
        const int n = 48000; std::vector<float> L((size_t)n), R((size_t)n);
        for (int i = 0; i < n; i++) { const double a = i < 12000 ? 0.8 : 0.02; L[(size_t)i] = R[(size_t)i] = (float)(a * std::sin(2 * kPi * 300 * i / sr)); }
        for (int o = 0; o < n; o += 256) { float* ch[2] = { L.data() + o, R.data() + o }; c.process(ch, 2, std::min(256, n - o)); }
        expect(c.reductionDb() < 0.1, "gain reduction releases after the burst (" + std::to_string(c.reductionDb()) + " dB left)");
    }
}

static void testDeEss() {
    std::printf("De-Esser\n");
    const double sr = 48000;
    auto run = [&](double f, double amp, int mode) {
        DeEssDsp d; DeEssParams p; p.freq = 5000; p.thresh = -30; p.rangeDb = 10; p.mode = mode; d.set(p); d.prepare(sr);
        double in; const double out = toneOut([&](float* const* ch, int n) { d.process(ch, 2, n); }, f, amp, sr, 1.0, &in);
        return out - in;
    };
    expect(std::abs(run(500, 0.3, DeEssDsp::split)) < 0.3, "split mode leaves the body of the voice alone (500 Hz)");
    const double s = run(8000, 0.3, DeEssDsp::split);
    expect(s < -6 && s > -10.5, "split mode turns loud sibilance down, within range (" + std::to_string(s) + " dB)");
    expect(std::abs(run(8000, 0.005, DeEssDsp::split)) < 0.3, "quiet sibilance under the threshold is untouched");
    {   // split with no reduction reconstructs the input exactly
        DeEssDsp d; DeEssParams p; p.thresh = 0; d.set(p); d.prepare(sr);
        std::vector<float> L(4096), R(4096); std::mt19937 g(5); std::uniform_real_distribution<float> u(-0.2f, 0.2f);
        for (int i = 0; i < 4096; i++) L[(size_t)i] = R[(size_t)i] = u(g);
        auto L0 = L; float* ch[2] = { L.data(), R.data() }; d.process(ch, 2, 4096);
        double md = 0; for (int i = 0; i < 4096; i++) md = std::max(md, (double)std::abs(L[(size_t)i] - L0[(size_t)i]));
        expect(md < 1e-6, "split mode is transparent when nothing crosses the threshold");
    }
}

static void testSat() {
    std::printf("Saturator\n");
    // harmonic signature of each mode: drive a sine and look at the 2nd and 3rd harmonics
    const double sr = 48000, f0 = 1000;
    for (int m = 0; m < SatDsp::numModes; m++) {
        const int n = 4800; std::vector<double> y((size_t)n);
        for (int i = 0; i < n; i++) y[(size_t)i] = SatDsp::shape(m, 2.0 * 0.5 * std::sin(2 * kPi * f0 * i / sr));
        double mean = 0; for (double v : y) mean += v; mean /= n;
        auto harmonic = [&](int k) { double re = 0, im = 0; for (int i = 0; i < n; i++) { re += (y[(size_t)i] - mean) * std::cos(2 * kPi * k * f0 * i / sr); im += (y[(size_t)i] - mean) * std::sin(2 * kPi * k * f0 * i / sr); } return std::sqrt(re * re + im * im) * 2 / n; };
        const double h1 = harmonic(1), h2 = gainToDb(harmonic(2) / h1), h3 = gainToDb(harmonic(3) / h1);
        const char* names[] = { "tape", "tube", "transistor", "fuzz" };
        bool ok = std::isfinite(h2) && std::isfinite(h3);
        if (m == SatDsp::tape) ok = ok && h2 < -60 && h3 > -40;      // odd only
        if (m == SatDsp::tube || m == SatDsp::fuzz) ok = ok && h2 > -40;   // strong even
        expect(ok, std::string(names[m]) + ": 2nd " + std::to_string((int)h2) + " dB, 3rd " + std::to_string((int)h3) + " dB");
    }
    {   // auto gain keeps loudness steady as drive rises
        SatDsp s; s.buildAutoGain(); double worst = 0;
        for (int m = 0; m < SatDsp::numModes; m++) for (double d : { 0.0, 12.0, 24.0, 36.0 }) {
            double si = 0, so = 0;
            for (int i = 0; i < 4800; i++) { const double x = 0.125 * std::sin(2 * kPi * i / 48.0); const double yv = SatDsp::shape(m, x * dbToGain(d)) * s.autoGain(m, d); si += x * x; so += yv * yv; }
            worst = std::max(worst, std::abs(10 * std::log10(so / si)));
        }
        expect(worst < 1.0, "auto gain holds level within 1 dB across modes and drive (" + std::to_string(worst) + ")");
    }
}

static void testVerb() {
    std::printf("Reverb\n");
    const double sr = 48000;
    for (int c = 0; c < 4; c++) {
        VerbDsp v; VerbParams p; p.character = c; p.decayS = 2.0; p.mix = 1.0; p.lowCutHz = 20; p.dampHz = 18000; p.preMs = 0; v.set(p); v.prepare(sr);
        const int n = (int)(sr * 5); std::vector<float> L((size_t)n, 0.0f), R((size_t)n, 0.0f); L[100] = R[100] = 1.0f;
        for (int o = 0; o < n; o += 256) { float* ch[2] = { L.data() + o, R.data() + o }; v.process(ch, 2, std::min(256, n - o)); }
        // energy decay: compare 50 ms windows 0.5 s and 1.5 s after the impulse -> should fall ~30 dB per second for RT60 = 2 s
        auto e = [&](double t) { double s2 = 0; const int a = (int)(t * sr); for (int i = a; i < a + 2400; i++) s2 += (double)L[(size_t)i] * L[(size_t)i] + (double)R[(size_t)i] * R[(size_t)i]; return 10 * std::log10(s2 + 1e-30); };
        const double slope = e(0.5) - e(1.5);
        bool finite = true; for (float x : L) finite = finite && std::isfinite(x);
        const char* names[] = { "room", "plate", "hall", "space" };
        expect(finite && slope > 22 && slope < 38, std::string(names[c]) + ": decays " + std::to_string(slope) + " dB per second (RT60 2 s wants 30)");
    }
    {   // freeze holds the tail
        VerbDsp v; VerbParams p; p.mix = 1; p.decayS = 1; v.set(p); v.prepare(sr);
        const int n = (int)(sr * 3); std::vector<float> L((size_t)n), R((size_t)n);
        std::mt19937 g(2); std::uniform_real_distribution<float> u(-0.3f, 0.3f);
        for (int i = 0; i < 24000; i++) L[(size_t)i] = R[(size_t)i] = u(g);
        for (int o = 0; o < n; o += 256) { if (o >= 24000 && !p.freeze) { p.freeze = true; v.set(p); } float* ch[2] = { L.data() + o, R.data() + o }; v.process(ch, 2, std::min(256, n - o)); }
        auto e = [&](double t) { double s2 = 0; const int a = (int)(t * sr); for (int i = a; i < a + 4800; i++) s2 += (double)L[(size_t)i] * L[(size_t)i]; return 10 * std::log10(s2 + 1e-30); };
        expect(std::abs(e(1.5) - e(2.8)) < 3, "freeze holds the tail steady (" + std::to_string(e(1.5) - e(2.8)) + " dB change)");
    }
}

static void testDelay() {
    std::printf("Delay\n");
    const double sr = 48000;
    {
        DelayDsp d; DelayParams p; p.timeMs = 250; p.feedback = 0.5; p.mix = 1; p.lowCutHz = 20; p.highCutHz = 20000; p.warmth = 0; p.wow = 0; d.set(p); d.prepare(sr);
        const int n = (int)sr; std::vector<float> L((size_t)n, 0.0f), R((size_t)n, 0.0f);
        L[0] = R[0] = 0.5f;
        std::vector<float> L2((size_t)n, 0.0f), R2((size_t)n, 0.0f);   // a 1 kHz tone burst for level checks
        for (int i = 0; i < 2400; i++) L2[(size_t)i] = R2[(size_t)i] = (float)(0.1 * std::sin(2 * kPi * 1000 * i / sr));
        for (int o = 0; o < n; o += 128) { float* ch[2] = { L.data() + o, R.data() + o }; d.process(ch, 2, std::min(128, n - o)); }
        int pk = 0; for (int i = 1; i < 18000; i++) if (std::abs(L[(size_t)i]) > std::abs(L[(size_t)pk])) pk = i;
        expect(std::abs(pk - 12000) <= 2, "first echo lands at 250 ms (sample " + std::to_string(pk) + ")");
        DelayDsp d2; d2.set(p); d2.prepare(sr);
        for (int o = 0; o < n; o += 128) { float* ch[2] = { L2.data() + o, R2.data() + o }; d2.process(ch, 2, std::min(128, n - o)); }
        auto rms = [&](int a) { double s2 = 0; for (int i = a + 400; i < a + 2000; i++) s2 += (double)L2[(size_t)i] * L2[(size_t)i]; return s2; };
        const double ratio = 10 * std::log10(rms(24000) / rms(12000));
        expect(std::abs(ratio - gainToDb(0.49)) < 0.5, "each repeat is quieter by the feedback amount (" + std::to_string(ratio) + " dB, want " + std::to_string(gainToDb(0.49)) + ")");
    }
    {   // full feedback with warmth stays bounded
        DelayDsp d; DelayParams p; p.timeMs = 30; p.feedback = 1.0; p.mix = 1; p.warmth = 1; d.set(p); d.prepare(sr);
        const int n = (int)(sr * 4); std::vector<float> L((size_t)n), R((size_t)n);
        std::mt19937 g(4); std::uniform_real_distribution<float> u(-0.9f, 0.9f);
        for (int i = 0; i < n; i++) L[(size_t)i] = R[(size_t)i] = i < 48000 ? u(g) : 0.0f;
        for (int o = 0; o < n; o += 256) { float* ch[2] = { L.data() + o, R.data() + o }; d.process(ch, 2, std::min(256, n - o)); }
        float pk = 0; bool fin = true; for (float x : L) { pk = std::max(pk, std::abs(x)); fin = fin && std::isfinite(x); }
        expect(fin && pk < 4.0f, "maximum feedback stays bounded (peak " + std::to_string(pk) + ")");
    }
}

static void testLimit() {
    std::printf("Limiter\n");
    const double sr = 48000;
    for (bool tp : { false, true }) {
        LimitDsp l; LimitParams p; p.inputDb = 12; p.ceilingDb = -1.0; p.truePeak = tp; l.set(p); l.prepare(sr);
        const int n = (int)(sr * 3); std::vector<float> L((size_t)n), R((size_t)n);
        std::mt19937 g(9); std::normal_distribution<float> u(0, 0.3f);
        // loud noise (band-limited at 20 kHz, like real program material) plus drum hits, driven 12 dB into the limiter
        Svf f1[2], f2[2]; for (int c = 0; c < 2; c++) { f1[c].set(Svf::lowpass, sr, 20000, 0.54); f2[c].set(Svf::lowpass, sr, 20000, 1.31); }
        for (int i = 0; i < n; i++) {
            const double drum = std::exp(-std::fmod(i / sr, 0.25) * 20) * std::sin(2 * kPi * 60 * i / sr);
            L[(size_t)i] = (float)(f2[0].process(f1[0].process(u(g) * 0.5)) + drum); R[(size_t)i] = (float)(f2[1].process(f1[1].process(u(g) * 0.5)) - drum * 0.8);
        }
        for (int o = 0; o < n; o += 300) { float* ch[2] = { L.data() + o, R.data() + o }; l.process(ch, 2, std::min(300, n - o)); }
        double sp = 0; for (int i = 0; i < n; i++) sp = std::max({ sp, (double)std::abs(L[(size_t)i]), (double)std::abs(R[(size_t)i]) });
        // true peak: 8x sinc-interpolate the output and find the largest value
        double tpk = 0;
        for (int i = 64; i < n - 64; i += 1) for (int ph = 1; ph < 8; ph++) {
            double s2 = 0; for (int k = -32; k <= 32; k++) { const double tt = k - ph / 8.0; const double w = 0.5 + 0.5 * std::cos(kPi * tt / 33); s2 += L[(size_t)(i + k)] * std::sin(kPi * tt) / (kPi * tt) * w; }
            tpk = std::max(tpk, std::abs(s2));
        }
        expect(gainToDb(sp) <= -1.0 + 1e-4, std::string(tp ? "true-peak" : "sample-peak") + " mode: sample peaks stay under the ceiling (" + std::to_string(gainToDb(sp)) + " dBFS)");
        if (tp) expect(gainToDb(tpk) <= -0.9, "true-peak mode: intersample peaks stay under the ceiling (" + std::to_string(gainToDb(tpk)) + " dBTP)");
        else std::printf("       sample-peak mode intersample peak: %.2f dBTP\n", gainToDb(tpk));
    }
    {   // under the ceiling: an exact delay
        LimitDsp l; LimitParams p; p.inputDb = 0; p.ceilingDb = 0; p.truePeak = false; l.set(p); l.prepare(sr);
        std::vector<float> L(8192), R(8192); std::mt19937 g(1); std::uniform_real_distribution<float> u(-0.3f, 0.3f);
        for (int i = 0; i < 8192; i++) L[(size_t)i] = R[(size_t)i] = u(g);
        auto L0 = L; float* ch[2] = { L.data(), R.data() }; l.process(ch, 2, 8192);
        double md = 0; const int D = l.latency(); for (int i = D; i < 8192; i++) md = std::max(md, (double)std::abs(L[(size_t)i] - L0[(size_t)(i - D)]));
        expect(md < 1e-6, "below the ceiling it is a clean delay of " + std::to_string(D) + " samples (latency reported correctly)");
    }
}

// Frequency of the strongest component in x (Hz), with parabolic interpolation.
static double dominantHz(const std::vector<float>& x, int start, int len, double sr) {
    Fft f(15); const int n = 1 << 15; std::vector<std::complex<double>> b((size_t)n);
    for (int i = 0; i < n; i++) { const double w = i < len ? 0.5 - 0.5 * std::cos(2 * kPi * i / len) : 0; b[(size_t)i] = { i < len ? x[(size_t)(start + i)] * w : 0.0, 0.0 }; }
    f.transform(b.data(), false);
    int best = 1; for (int k = 2; k < n / 2 - 1; k++) if (std::abs(b[(size_t)k]) > std::abs(b[(size_t)best])) best = k;
    const double a = std::log(std::abs(b[(size_t)best - 1]) + 1e-30), c = std::log(std::abs(b[(size_t)best]) + 1e-30), d = std::log(std::abs(b[(size_t)best + 1]) + 1e-30);
    return (best + 0.5 * (a - d) / (a - 2 * c + d)) * sr / n;
}

static void testGravity() {
    std::printf("Gravity\n");
    const double sr = 48000;
    {   // pull and mass at zero: an exact delay
        GravityDsp g; GravityParams p; p.pull = 0; p.mass = 0; g.set(p); g.prepare(sr);
        const int n = 48000; std::vector<float> L((size_t)n), R((size_t)n); std::mt19937 r(3); std::uniform_real_distribution<float> u(-0.3f, 0.3f);
        for (int i = 0; i < n; i++) { L[(size_t)i] = u(r) + (float)(0.2 * std::sin(2 * kPi * 330 * i / sr)); R[(size_t)i] = u(r); }
        auto L0 = L; for (int o = 0; o < n; o += 512) { float* ch[2] = { L.data() + o, R.data() + o }; g.process(ch, 2, std::min(512, n - o)); }
        const int D = g.latency(); double md = 0; for (int i = D + 4096; i < n; i++) md = std::max(md, (double)std::abs(L[(size_t)i] - L0[(size_t)(i - D)]));
        expect(md < 1e-4, "with no pull it is transparent, a delay of " + std::to_string(D) + " samples (max diff " + std::to_string(md) + ")");
    }
    auto pullTone = [&](double inHz, double pull, int key, int scale, double drift) {
        GravityDsp g; GravityParams p; p.pull = pull; p.mass = 0; p.key = key; p.scale = scale; p.driftMs = drift; p.floorHz = 100; g.set(p); g.prepare(sr);
        const int n = 96000; std::vector<float> L((size_t)n), R((size_t)n);
        for (int i = 0; i < n; i++) L[(size_t)i] = R[(size_t)i] = (float)(0.3 * std::sin(2 * kPi * inHz * i / sr));
        for (int o = 0; o < n; o += 256) { float* ch[2] = { L.data() + o, R.data() + o }; g.process(ch, 2, std::min(256, n - o)); }
        return dominantHz(L, 48000, 32768, sr);
    };
    {
        const double f = pullTone(452, 1.0, 9, 1, 0);   // A minor: 452 Hz falls into A (440)
        expect(std::abs(f - 440) < 1.0, "full pull lands a 452 Hz tone on A 440 (" + std::to_string(f) + " Hz)");
        const double h = pullTone(452, 0.5, 9, 1, 0);
        const double want = 452 * std::sqrt(440.0 / 452.0);
        expect(std::abs(h - want) < 1.0, "half pull goes halfway, in pitch (" + std::to_string(h) + " Hz, want " + std::to_string(want) + ")");
        const double c = pullTone(1000, 1.0, 0, 0, 30);  // C major: 1000 Hz -> B5 987.8 Hz
        expect(std::abs(c - 987.77) < 1.5, "1 kHz in C major settles on B (" + std::to_string(c) + " Hz)");
    }
    {   // mass gathers noise into the scale: energy within 25 cents of a note goes up
        auto inScaleShare = [&](double mass) {
            GravityDsp g; GravityParams p; p.pull = 0; p.mass = mass; p.key = 0; p.scale = 9; p.floorHz = 200; g.set(p); g.prepare(sr);
            const int n = 96000; std::vector<float> L((size_t)n), R((size_t)n); std::mt19937 r(8); std::uniform_real_distribution<float> u(-0.3f, 0.3f);
            for (int i = 0; i < n; i++) L[(size_t)i] = R[(size_t)i] = u(r);
            for (int o = 0; o < n; o += 512) { float* ch[2] = { L.data() + o, R.data() + o }; g.process(ch, 2, std::min(512, n - o)); }
            Fft f(15); const int m = 1 << 15; std::vector<std::complex<double>> b((size_t)m);
            for (int i = 0; i < m; i++) b[(size_t)i] = { L[(size_t)(48000 + i)] * (0.5 - 0.5 * std::cos(2 * kPi * i / m)), 0.0 };
            f.transform(b.data(), false);
            double in = 0, all = 0;
            for (int k = (int)(400.0 * m / sr); k < (int)(8000.0 * m / sr); k++) {
                const double hz = k * sr / m, e = std::norm(b[(size_t)k]);
                all += e; if (std::abs(1200 * std::log2(hz / GravityDsp::nearestNote(hz, 0, 9))) < 25) in += e;
            }
            return in / all;
        };
        const double a = inScaleShare(0), b = inScaleShare(1);
        expect(b > a * 1.8, "mass gathers noise into the octave wells (" + std::to_string(a * 100) + "% -> " + std::to_string(b * 100) + "% of energy near notes)");
    }
    {   // stays finite and bounded on wild input and settings
        GravityDsp g; GravityParams p; g.set(p); g.prepare(sr);
        const int n = 96000; std::vector<float> L((size_t)n), R((size_t)n); std::mt19937 r(5); std::uniform_real_distribution<float> u(-1, 1);
        for (int i = 0; i < n; i++) { L[(size_t)i] = u(r); R[(size_t)i] = (i / 4000) % 2 ? 0.0f : u(r); }
        float pk = 0; bool fin = true;
        for (int o = 0; o < n; o += 333) {
            p.pull = (o / 3330 % 5) / 4.0; p.mass = (o / 7000 % 3) / 2.0; p.key = o / 9000 % 12; p.scale = o / 11000 % 11; p.driftMs = (o / 5000 % 4) * 200; g.set(p);
            float* ch[2] = { L.data() + o, R.data() + o }; g.process(ch, 2, std::min(333, n - o));
        }
        for (int i = 0; i < n; i++) { fin = fin && std::isfinite(L[(size_t)i]) && std::isfinite(R[(size_t)i]); pk = std::max(pk, std::abs(L[(size_t)i])); }
        expect(fin && pk < 3, "stays finite and bounded with settings changing under it (peak " + std::to_string(pk) + ")");
    }
}

static void testDuck() {
    std::printf("Duck\n");
    const double sr = 48000, bpm = 120; const int B = 256, N = (int)(sr * 4);   // 4 s = 8 beats at 120
    const int beat = (int)(sr * 60 / bpm);
    auto runTempo = [&](double amount, double rate, bool playing, int len) {
        DuckDsp d; d.prepare(sr); d.amount = amount; d.release = 0.5; d.rateBeats = rate;
        std::vector<float> L((size_t)len, 1.0f);
        for (int o = 0; o < len; o += B) { float* ch[1] = { &L[(size_t)o] }; d.process(ch, 1, std::min(B, len - o), playing ? o * bpm / 60 / sr : 0, bpm, playing, nullptr, 0); }
        return L;
    };
    {
        auto L = runTempo(1.0, 1.0, true, N);
        double minv = 1, maxStep = 0;
        for (int i = 1; i < N; ++i) { minv = std::min(minv, (double)L[(size_t)i]); maxStep = std::max(maxStep, (double)std::abs(L[(size_t)i] - L[(size_t)i - 1])); }
        expect(L[(size_t)(2 * beat + (int)(0.003 * sr))] < 0.05, "tempo: volume is down right after the beat");
        expect(L[(size_t)(2 * beat + (int)(0.9 * beat))] > 0.99, "tempo: volume is back up before the next beat");
        expect(minv >= 0 && minv < 0.02, "tempo: dips all the way at 100% and never goes negative");
        expect(maxStep < 0.03, "tempo: no clicks (largest per-sample gain step " + std::to_string(maxStep) + ")");
        auto H = runTempo(0.5, 1.0, true, B * 40); double hmin = 1; for (float v : H) hmin = std::min(hmin, (double)v);
        expect(std::abs(hmin - 0.5) < 0.03, "tempo: 50% amount dips to half volume");
        auto E = runTempo(1.0, 0.5, true, N);
        expect(E[(size_t)(beat + beat / 2 + (int)(0.003 * sr))] < 0.05, "tempo: 1/8 rate also dips on the off-beat");
        auto S = runTempo(0.75, 1.0, false, B * 20); double smin = 1; for (float v : S) smin = std::min(smin, (double)v);
        expect(smin > 0.999, "tempo: does nothing while the song is stopped");
    }
    {   // kick mode: kicks at 0.5 s, 1.5 s, 2.25 s; the reported hits and gains match what happened to the audio
        std::vector<float> sc((size_t)N, 0.0f);
        for (double t : { 0.5, 1.5, 2.25 }) for (int i = 0; i < (int)(0.12 * sr); ++i) sc[(size_t)((int)(t * sr) + i)] = (float)(0.8 * std::exp(-i / (0.03 * sr)) * std::sin(2 * M_PI * 55 * i / sr));
        for (float level : { 1.0f, 0.02f }) {
            DuckDsp k; k.prepare(sr); k.mode = 1; k.amount = 1; k.release = 0.4;
            std::vector<float> K((size_t)N, 1.0f), gains((size_t)N); std::vector<uint8_t> hits((size_t)N);
            std::vector<float> s2v((size_t)N); for (int i = 0; i < N; i++) s2v[(size_t)i] = sc[(size_t)i] * level;
            for (int o = 0; o < N; o += B) { float* ch[1] = { &K[(size_t)o] }; const float* s2[1] = { &s2v[(size_t)o] }; k.process(ch, 1, B, 0, bpm, true, s2, 1, &gains[(size_t)o], &hits[(size_t)o]); }
            int nh = 0; for (auto h : hits) nh += h;
            double gd = 0; for (int i = 0; i < N; i++) gd = std::max(gd, (double)std::abs(gains[(size_t)i] - K[(size_t)i]));
            const std::string tag = level < 1 ? " (quiet kick, -34 dB)" : "";
            expect(K[(size_t)(0.25 * sr)] > 0.999, "kick: untouched before the first kick" + tag);
            expect(K[(size_t)(0.505 * sr)] < 0.1 && K[(size_t)(1.505 * sr)] < 0.1 && K[(size_t)(2.255 * sr)] < 0.1, "kick: dips on every kick" + tag);
            expect(K[(size_t)(1.2 * sr)] > 0.99, "kick: recovers between kicks" + tag);
            expect(nh == 3, "kick: detects exactly 3 hits, no double triggers (" + std::to_string(nh) + ")" + tag);
            expect(gd < 1e-6, "kick: reported gain matches the audio exactly" + tag);
        }
    }
}

static void testGuitar() {
    std::printf("Guitar\n");
    const double sr = 48000;
    auto render = [&](GuitarParams p, std::vector<std::pair<int, int>> ons, double secs, std::vector<std::pair<int, int>> offs = {}) {
        GuitarDsp g; g.set(p); g.prepare(sr);
        const int n = (int)(secs * sr); std::vector<float> L((size_t)n), R((size_t)n);
        for (int o = 0; o < n; o += 256) {
            const int m = std::min(256, n - o);
            for (auto& e : ons) if (e.second >= o && e.second < o + m) g.noteOn(e.first, 0.8, e.second - o);
            for (auto& e : offs) if (e.second >= o && e.second < o + m) g.noteOff(e.first, e.second - o);
            g.process(L.data() + o, R.data() + o, m);
        }
        for (int i = 0; i < n; i++) L[(size_t)i] = 0.5f * (L[(size_t)i] + R[(size_t)i]);
        return L;
    };
    auto pitch = [&](const std::vector<float>& x, size_t from, size_t len, double expect) {
        double best = 0, bf = expect;
        for (double c = -50; c <= 50; c += 0.25) {
            const double f = expect * std::pow(2.0, c / 1200); double re = 0, im = 0;
            for (size_t i = 0; i < len; i++) { const double w = 0.5 - 0.5 * std::cos(2 * kPi * i / len); re += x[from + i] * w * std::cos(2 * kPi * f * i / sr); im -= x[from + i] * w * std::sin(2 * kPi * f * i / sr); }
            if (re * re + im * im > best) { best = re * re + im * im; bf = f; }
        }
        return 1200 * std::log2(bf / expect);
    };
    {   // in tune across the neck, with bright/stiff and dark settings
        double worst = 0;
        for (int cfg = 0; cfg < 3; cfg++) {
            GuitarParams p; p.body = 0; p.verbMix = 0;
            if (cfg == 1) { p.bright = 1; p.stiffness = 1; } if (cfg == 2) { p.bright = 0; p.decayS = 1; }
            for (int note : { 40, 52, 64, 76, 88 }) { auto x = render(p, { { note, 0 } }, 0.5); worst = std::max(worst, std::abs(pitch(x, (size_t)(0.1 * sr), (size_t)(0.25 * sr), GuitarDsp::noteHz(note)))); }
        }
        expect(worst <= 1.0, "in tune from E2 to E6 across bright, stiff and dark strings (worst " + std::to_string(worst) + " cents)");
    }
    {   // strum: six notes arrive together and are spread over the strum time, low to high on a down-strum
        GuitarParams p; p.strumMs = 60; p.strumDir = 0; p.humanize = 0; p.body = 0; p.verbMix = 0;
        std::vector<std::pair<int, int>> chord; for (int n : { 40, 47, 52, 56, 59, 64 }) chord.push_back({ n, 0 });
        auto x = render(p, chord, 0.2);
        int first = -1, last = -1; double pk = 0; for (float v : x) pk = std::max(pk, (double)std::abs(v));
        for (size_t i = 0; i < x.size(); i++) if (std::abs(x[i]) > pk * 0.02) { first = (int)i; break; }
        // the last string starts 60 ms after the first: the signal keeps gaining new energy until then
        double e1 = 0, e2 = 0; for (int i = 0; i < (int)(0.03 * sr); i++) e1 += x[(size_t)i] * x[(size_t)i];
        for (int i = (int)(0.06 * sr); i < (int)(0.09 * sr); i++) e2 += x[(size_t)i] * x[(size_t)i];
        (void)last;
        expect(first >= 0 && first < (int)(0.003 * sr), "a strum starts straight away");
        expect(e2 > e1 * 0.8, "and is still adding strings 60 ms in (spread across the strum time)");
    }
    {   // played like a keyboard: a new note never cuts off a held one, in strum mode as in keys mode
        GuitarParams p; p.body = 0; p.verbMix = 0; p.decayS = 8;
        auto choke = render(p, { { 64, 0 }, { 65, (int)(0.3 * sr) } }, 0.8);
        p.mode = 1; auto free = render(p, { { 64, 0 }, { 65, (int)(0.3 * sr) } }, 0.8);
        const size_t at = (size_t)(0.5 * sr), len = (size_t)(0.25 * sr);
        auto level = [&](const std::vector<float>& x, double f) { double re = 0, im = 0; for (size_t i = 0; i < len; i++) { re += x[at + i] * std::cos(2 * kPi * f * i / sr); im += x[at + i] * std::sin(2 * kPi * f * i / sr); } return std::sqrt(re * re + im * im); };
        const double e4 = GuitarDsp::noteHz(64);
        expect(level(choke, e4) > level(free, e4) * 0.5, "strum mode: a new note on the high E string leaves the ringing E ringing");
    }
    {   // releasing a note damps it; holding lets it ring
        GuitarParams p; p.body = 0; p.verbMix = 0; p.decayS = 8; p.releaseS = 0.1;
        auto held = render(p, { { 52, 0 } }, 1.0), rel = render(p, { { 52, 0 } }, 1.0, { { 52, (int)(0.3 * sr) } });
        double eh = 0, er = 0; for (int i = (int)(0.7 * sr); i < (int)(0.9 * sr); i++) { eh += held[(size_t)i] * held[(size_t)i]; er += rel[(size_t)i] * rel[(size_t)i]; }
        expect(er < eh * 1e-3, "letting go of a key damps the string (release)");
    }
    {   // nothing blows up: every choice, extreme knobs, fast notes, bends and sustain
        bool ok = true; double pk = 0;
        for (int amp = 0; amp <= 4; amp++) for (int course = 0; course <= 2; course++) {
            GuitarParams p; p.amp = amp; p.course = course; p.cab = amp % 4; p.pickup = course + 1; p.body = (amp + course) % 6; p.driveDb = 40; p.bright = 1; p.stiffness = 1;
            p.decayS = 20; p.releaseS = 5; p.chorus = 1; p.delayMix = 1; p.delayFb = 1; p.verbMix = 1; p.age = 1; p.mode = (amp + course) % 3; p.bassDb = 12; p.trebleDb = 12;
            GuitarDsp g; g.set(p); g.prepare(sr);
            std::vector<float> L(256), R(256);
            for (int b = 0; b < 400; b++) {
                if (b % 3 == 0) for (int k = 0; k < 4; k++) g.noteOn(28 + (b * 7 + k * 5) % 72, 1.0, k * 10);
                if (b % 3 == 1) for (int k = 0; k < 4; k++) g.noteOff(28 + ((b - 1) * 7 + k * 5) % 72, 5);
                g.pitchBend(std::sin(b * 0.1)); g.modWheel(0.5 + 0.5 * std::sin(b * 0.05)); g.sustainPedal(b % 50 < 25);
                std::fill(L.begin(), L.end(), 0.0f); std::fill(R.begin(), R.end(), 0.0f);
                g.process(L.data(), R.data(), 256);
                for (int i = 0; i < 256; i++) { ok = ok && std::isfinite(L[(size_t)i]) && std::isfinite(R[(size_t)i]); pk = std::max(pk, (double)std::abs(L[(size_t)i])); }
            }
        }
        expect(ok && pk < 8, "stays finite and bounded at every extreme (peak " + std::to_string(pk) + ")");
    }
}

static double toneLevelDb(std::vector<float>& x, size_t from, size_t len, double f, double sr) {
    double re = 0, im = 0;
    for (size_t i = 0; i < len; i++) { const double w = 0.5 - 0.5 * std::cos(2 * kPi * i / len); re += x[from + i] * w * std::cos(2 * kPi * f * i / sr); im += x[from + i] * w * std::sin(2 * kPi * f * i / sr); }
    return 20 * std::log10(std::sqrt(re * re + im * im) / len * 4 + 1e-12);
}

static void testDistance() {
    std::printf("Distance\n");
    const double sr = 48000;
    auto run = [&](DistanceParams p, double f, double& lrDb) {
        DistanceDsp d; d.set(p); d.prepare(sr); const int n = (int)sr; std::vector<float> L((size_t)n), R((size_t)n);
        for (int i = 0; i < n; i++) L[(size_t)i] = R[(size_t)i] = (float)(0.3 * std::sin(2 * kPi * f * i / sr));
        for (int o = 0; o < n; o += 256) { float* c[2] = { L.data() + o, R.data() + o }; d.process(c, 2, std::min(256, n - o)); }
        double sl = 0, sr2 = 0; for (int i = n / 2; i < n; i++) { sl += L[(size_t)i] * L[(size_t)i]; sr2 += R[(size_t)i] * R[(size_t)i]; }
        lrDb = 10 * std::log10(sl / sr2); return 10 * std::log10((sl + sr2) / 2 / (n / 2)) - 20 * std::log10(0.3 / std::sqrt(2));
    };
    double lr;
    DistanceParams p; p.space = DistanceDsp::field; p.keepLevel = 0;
    p.distance = DistanceDsp::knobFor(4); const double a4 = run(p, 1000, lr);
    p.distance = DistanceDsp::knobFor(16); const double a16 = run(p, 1000, lr);
    expect(std::abs((a4 - a16) - 12) < 1.5, "open field: 4x the distance is 12 dB quieter (" + std::to_string(a4 - a16) + " dB)");
    p.distance = DistanceDsp::knobFor(64); const double lo = run(p, 1000, lr), hi = run(p, 8000, lr);
    expect(lo - hi > 8, "far away, the air takes the highs (8 kHz " + std::to_string(lo - hi) + " dB under 1 kHz at 64 m)");
    p.distance = DistanceDsp::knobFor(0.15); expect(run(p, 1000, lr) < 4.5, "very close is capped at about +4 dB");
    DistanceParams q; q.space = DistanceDsp::field; q.angleDeg = 60; run(q, 1000, lr);
    expect(lr < -5, "a source to the right is louder on the right (" + std::to_string(lr) + " dB L-R)");
    DistanceParams h; h.space = DistanceDsp::hall; h.keepLevel = 0; h.distance = DistanceDsp::knobFor(30);
    const double hall30 = run(h, 1000, lr); h.space = DistanceDsp::field; const double field30 = run(h, 1000, lr);
    expect(hall30 > field30 + 6, "indoors the room keeps far sounds louder than in an open field");
}

static void testEra() {
    std::printf("Era\n");
    const double sr = 48000;
    auto peakAt = [&](EraParams p) {
        EraDsp e; e.set(p); e.prepare(sr); const int n = 8192; std::vector<float> L((size_t)n, 0), R((size_t)n, 0); L[1000] = R[1000] = 0.5f;
        for (int o = 0; o < n; o += 256) { float* c[2] = { L.data() + o, R.data() + o }; e.process(c, 2, 256); }
        int best = 0; float bv = 0; for (int i = 0; i < n; i++) if (std::abs(L[(size_t)i]) > bv) { bv = std::abs(L[(size_t)i]); best = i; }
        return best - 1000;
    };
    EraParams a; a.age = 0; EraParams b; b.era = 9; b.age = 0.01; b.noise = 0;
    expect(peakAt(a) == EraDsp::latency() && peakAt(b) == EraDsp::latency(), "dry and processed paths both sit exactly at the reported latency (mix lines up)");
    bool ok = true; double worst = 0;
    for (int e = 0; e < EraDsp::kEras; e++) {
        EraParams q; q.era = e; q.age = 1; q.grit = 2; q.wobble = 2; q.noise = 2; EraDsp d; d.set(q); d.prepare(sr);
        const int n = (int)(sr * 2); std::vector<float> L((size_t)n), R((size_t)n);
        for (int i = 0; i < n; i++) L[(size_t)i] = R[(size_t)i] = (float)(0.5 * std::sin(2 * kPi * 220 * i / sr));
        for (int o = 0; o < n; o += 256) { float* c[2] = { L.data() + o, R.data() + o }; d.process(c, 2, 256); }
        for (float v : L) { ok = ok && std::isfinite(v); worst = std::max(worst, (double)std::abs(v)); }
    }
    expect(ok && worst < 2, "every era stays finite and bounded at maximum age, grit, wobble and noise (peak " + std::to_string(worst) + ")");
    EraParams sp; sp.era = 4; sp.age = 1; sp.noise = 0; EraDsp d; d.set(sp); d.prepare(sr);
    expect(std::abs(d.effectiveRate() - 26040) < 1 && std::abs(d.effectiveBits() - 12) < 0.01, "SP-1200 at full age runs at 26.04 kHz and 12 bits");
}

static void testSwing() {
    std::printf("Swing\n");
    const double sr = 48000, bpm = 120, sps = 0.25 * 60 / bpm * sr;
    SwingParams p; p.grid = 1; p.swingPct = 66.6667; SwingDsp s; s.set(p); s.prepare(sr);
    const int n = (int)(sps * 32); std::vector<float> L((size_t)n, 0), R((size_t)n, 0);
    for (int k = 0; k < 32; k++) { const int st = (int)(k * sps); for (int i = 0; i < 1500; i++) L[(size_t)(st + i)] = R[(size_t)(st + i)] = (float)(0.8 * std::exp(-i / 300.0) * std::sin(2 * kPi * 180 * i / sr)); }
    const auto in = L;
    for (int o = 0; o < n; o += 256) { float* c[2] = { L.data() + o, R.data() + o }; s.process(c, 2, std::min(256, n - o), o / sps * 0.25, bpm, true); }
    std::vector<int> on;
    for (int i = 1; i < n; i++) if (std::abs(L[(size_t)i]) > 0.05) { bool quiet = true; for (int j = std::max(0, i - 200); j < i; j++) if (std::abs(L[(size_t)j]) > 0.05) { quiet = false; break; } if (quiet) on.push_back(i); }
    double worst = 0; for (size_t k = 0; k < on.size() && k < 30; k++) worst = std::max(worst, std::abs(on[k] - (k * sps + s.latency() + (k % 2 ? sps / 3 : 0))));
    expect(on.size() == 32 && worst < 8, "66% swing: every hit lands on its swung spot (worst " + std::to_string(worst / sr * 1000) + " ms)");
    const int o5 = (int)(5 * sps + s.latency() + sps / 3); double err = 0;
    for (int i = 0; i < 1000; i++) err = std::max(err, (double)std::abs(L[(size_t)(o5 + i)] - in[(size_t)(int)(5 * sps) + (size_t)i]));
    expect(err < 0.001, "the hit itself comes through untouched (the cut happens before it)");
    double step = 0; for (int i = 1; i < n; i++) step = std::max(step, (double)std::abs(L[(size_t)i] - L[(size_t)i - 1]));
    expect(step < 0.03, "no clicks where the audio is cut and moved");
}

static void testMood() {
    std::printf("Mood\n");
    const double sr = 48000; const int n = (int)(sr * 3); std::vector<float> L((size_t)n), R((size_t)n);
    const double notes[3] = { 261.63, 329.63, 392.0 };   // C major
    for (int i = 0; i < n; i++) { double v = 0; for (double f : notes) for (int h = 1; h <= 8; h++) v += 0.06 / h * std::sin(2 * kPi * f * h * i / sr); L[(size_t)i] = R[(size_t)i] = (float)v; }
    auto in = L;
    GravityParams p; p.moodMode = true; p.fine = true; p.key = 0; p.pull = 1; p.mass = 0; p.floorHz = 40; p.driftMs = 20; p.noteShift[4] = -1;
    GravityDsp g; g.set(p); g.prepare(sr);
    for (int o = 0; o < n; o += 512) { float* c[2] = { L.data() + o, R.data() + o }; g.process(c, 2, std::min(512, n - o)); }
    const size_t a = (size_t)(sr * 1.5), len = (size_t)sr, ai = a - (size_t)g.latency();
    auto at = [&](std::vector<float>& x, size_t from, double f) { return toneLevelDb(x, from, len, f, sr); };
    expect(at(L, a, 329.63) < at(in, ai, 329.63) - 40 && std::abs(at(L, a, 311.13) - at(in, ai, 329.63)) < 3, "C major to minor: E moves to Eb");
    expect(at(L, a, 622.25) > at(in, ai, 659.26) - 3, "and E's overtones move with it (its octave lands on Eb's)");
    expect(std::abs(at(L, a, 261.63) - at(in, ai, 261.63)) < 1 && std::abs(at(L, a, 392.0) - at(in, ai, 392.0)) < 1 && std::abs(at(L, a, 1176) - at(in, ai, 1176)) < 1,
           "C and G stay exactly where they were (and G's overtones too)");
}

static void testFlipside() {
    std::printf("Flipside\n");
    const auto& b = lgn::FlipBank::get();
    expect(b.time.size() >= 300 && b.vol.size() >= 500 && b.combos.size() >= 700, "library: " + std::to_string(b.time.size()) + " time, " + std::to_string(b.vol.size()) + " volume, " + std::to_string(b.combos.size()) + " combos");
    std::set<std::string> names; bool dup = false; for (auto& c : b.combos) dup |= !names.insert(c.category + "/" + c.name).second;
    expect(!dup, "combo names unique");
    const double sr = 48000, bpm = 120; const int n = (int)(sr * 4);   // 2 bars at 120
    auto render = [&](int ti, int vi, double f, std::vector<float>& L) {
        lgn::FlipsideDsp d; lgn::FlipParams p; d.set(p); d.prepare(sr); d.setCurves(b.time[(size_t)ti].curve, b.vol[(size_t)vi].curve);
        L.resize((size_t)n); std::vector<float> R((size_t)n);
        for (int i = 0; i < n; i++) L[(size_t)i] = R[(size_t)i] = (float)(0.5 * std::sin(2 * lgn::kPi * f * i / sr));
        for (int o = 0; o < n; o += 512) { float* c[2] = { L.data() + o, R.data() + o }; d.process(c, 2, std::min(512, n - o), o * bpm / 60.0 / sr, bpm, true); }
    };
    const int full = b.findVol("Full"); double worst = 0, peak = 0; std::string worstName;
    std::vector<float> y;
    for (int t = 0; t < (int)b.time.size(); t++) {
        render(t, full, 220, y);
        for (int i = 1; i < n; i++) { const double s = std::abs(y[(size_t)i] - y[(size_t)i - 1]); if (s > worst) { worst = s; worstName = b.time[(size_t)t].name; } peak = std::max(peak, (double)std::abs(y[(size_t)i])); }
    }
    expect(worst < 0.08, "no clicks in any time curve (worst step " + std::to_string(worst) + ", " + worstName + ")");
    expect(peak < 0.51, "jump crossfades never raise the level (peak " + std::to_string(peak) + ")");
    render(b.findTime("Half Speed 2 Bars"), full, 440, y);
    const size_t a = (size_t)(sr * 0.5);
    expect(toneLevelDb(y, a, (size_t)sr, 220, sr) > toneLevelDb(y, a, (size_t)sr, 440, sr) + 20, "half speed plays an octave down");
    double vworst = 0;
    for (int v = 0; v < (int)b.vol.size(); v++) { render(b.findTime("Pushed Late 1/16"), v, 220, y); for (int i = 1; i < n; i++) vworst = std::max(vworst, (double)std::abs(y[(size_t)i] - y[(size_t)i - 1])); }
    expect(vworst < 0.04, "volume curves gate without clicks (worst step " + std::to_string(vworst) + ")");
}

static void testHaze() {
    std::printf("Haze\n");
    const double sr = 48000;
    using Ev = std::tuple<double, int, bool>;
    auto render = [&](lgn::HazeParams p, std::vector<Ev> ev, double secs, bool playing) {
        lgn::HazeDsp d; d.set(p); d.prepare(sr);
        const int B = 256, N = (int)(secs * sr); std::vector<float> L((size_t)N), R((size_t)N); size_t e = 0; double ppq = 0;
        for (int o = 0; o < N; o += B) {
            const int m = std::min(B, N - o); d.setTransport(ppq, 120, playing);
            while (e < ev.size() && std::get<0>(ev[e]) * sr < o + m) { const int at = std::max(0, (int)(std::get<0>(ev[e]) * sr) - o); if (std::get<2>(ev[e])) d.noteOn(std::get<1>(ev[e]), 0.9, at); else d.noteOff(std::get<1>(ev[e]), at); e++; }
            d.process(L.data() + o, R.data() + o, m); ppq += m * 2.0 / sr;
        }
        return L;
    };
    auto zc = [&](const std::vector<float>& x, int a, int n) { int c = 0; double f0 = -1, l = -1; for (int i = a + 1; i < a + n; i++) if (x[(size_t)i - 1] < 0 && x[(size_t)i] >= 0) { const double t = i - 1 + x[(size_t)i - 1] / (x[(size_t)i - 1] - x[(size_t)i]); if (f0 < 0) f0 = t; l = t; c++; } return c > 1 ? (c - 1) * sr / (l - f0) : 0.0; };
    lgn::HazeParams base; base.osc1.wave = 0; base.fType = 9; base.envAmt = 0; base.drift = 0; base.limiter = false; base.ampEnv = { 0.005, 0.3, 1.0, 0.1 };
    { auto o = render(base, { { 0, 45, true } }, 1.0, false); expect(std::abs(zc(o, 9600, 24000) - 110) < 0.2, "A2 plays 110 Hz"); }
    { auto p = base; p.pEnvAmt = 12; p.pEnvTime = 0.2; auto o = render(p, { { 0, 36, true } }, 1.0, false);
      expect(zc(o, 0, 960) > 90 && std::abs(zc(o, 24000, 19200) - 65.4) < 0.5, "808 pitch envelope falls onto the note"); }
    { auto p = base; p.glideMode = 1; p.glide = 0.2; auto o = render(p, { { 0, 45, true }, { 0.5, 45, false }, { 0.5, 57, true } }, 1.2, false);
      const double mid = zc(o, (int)(0.53 * sr), 2400); expect(mid > 115 && mid < 210 && std::abs(zc(o, (int)(0.95 * sr), 9600) - 220) < 1, "glide moves between notes"); }
    { auto p = base; p.ampEnv = { 0.0003, 1.5, 0.0, 0.05 }; p.pEnvAmt = 7; p.pEnvTime = 0.06; std::vector<Ev> ev;
      for (int k = 0; k < 16; k++) { ev.push_back({ k * 0.12, 36 + (k % 3) * 5, true }); ev.push_back({ k * 0.12 + 0.1, 36 + (k % 3) * 5, false }); }
      auto o = render(p, ev, 2.2, false); double st = 0; for (size_t i = 1; i < o.size(); i++) st = std::max(st, (double)std::abs(o[i] - o[i - 1])); expect(st < 0.08, "fast 808 retriggers do not click"); }
    bool ok = true;
    for (int f = 0; f < 10; f++) { auto p = base; p.osc1.wave = 2; p.fType = f; p.res = 1; p.fDrive = 24; p.envAmt = 60; p.cutoff = 100; p.fEnv = { 0.2, 0.6, 0.3, 0.2 };
      auto o = render(p, { { 0, 33, true }, { 1.0, 33, false }, { 1.0, 60, true } }, 1.6, false); for (float x : o) ok = ok && std::isfinite(x) && std::abs(x) < 4; }
    expect(ok, "all ten filters stay finite at full resonance and drive");
    { auto p = base; p.osc1.wave = 2; p.fType = 0; p.cutoff = 3000; p.patMode = 3; p.patDiv = 3; p.gate = 0.5; p.ampEnv = { 0.001, 0.05, 1.0, 0.01 };
      auto o = render(p, { { 0.0, 48, true }, { 2.0, 48, false } }, 2.2, true); int on = 0; double env = 0; bool hi = false;
      for (float x : o) { env = std::max((double)std::abs(x), env * 0.995); if (!hi && env > 0.1) { hi = true; on++; } if (hi && env < 0.02) hi = false; }
      expect(on == 16, "sequencer plays 16 sixteenths in 2 s at 120 BPM"); }
    { auto p = base; p.patMode = 2; p.patDiv = 6; p.gate = 0.9; auto o = render(p, { { 0, 48, true }, { 0, 52, true }, { 0, 55, true } }, 0.8, false);
      expect(std::abs(zc(o, 2000, 8000) - 130.8) < 2 && std::abs(zc(o, 14000, 8000) - 164.8) < 2 && std::abs(zc(o, 26000, 8000) - 196) < 2, "arp plays the held chord upward"); }
}

static void testStrike() {
    std::printf("Strike\n");
    const double sr = 48000;
    bool ok = true; double worst = 0;
    for (int m = 0; m < (int)lgn::DrumModel::count; m++) for (double drive : { 0.0, 1.0 }) {   // every model, clean and fully driven, extreme settings
        lgn::PadParams p; p.model = m; p.drive = drive; p.tone = 1; p.snap = 1; p.click = 1; p.color = 1; p.pitch = 48; p.decay = 2000;
        std::vector<float> o((size_t)sr); lgn::StrikeDsp::preview(p, sr, o.data(), (int)o.size());
        for (float x : o) { ok = ok && std::isfinite(x); worst = std::max(worst, (double)std::abs(x)); }
    }
    expect(ok && worst < 3, "all 25 drum models stay finite and bounded at extreme settings");
    // closed hat chokes the open hat
    auto run = [&](lgn::StrikeGlobal g, std::vector<std::tuple<double, int>> hits, double secs, int ch = 0) {
        lgn::StrikeDsp d; d.prepare(sr); g.humanize = 0; d.setGlobal(g);
        lgn::PadParams oh; oh.model = (int)lgn::DrumModel::hatOpen; oh.decay = 1500; oh.choke = 1; oh.note = 46; d.setPad(4, oh);
        lgn::PadParams chh; chh.model = (int)lgn::DrumModel::hatClosed; chh.decay = 30; chh.choke = 1; chh.note = 42; d.setPad(3, chh);
        lgn::PadParams k; k.model = 0; k.decay = 800; k.pitch = 0; k.click = 0; k.snap = 0; k.drive = 0; k.color = 0; k.note = 36; d.setPad(0, k);
        const int N = (int)(secs * sr); std::vector<float> L((size_t)N), R((size_t)N); size_t e = 0;
        for (int o = 0; o < N; o += 256) {
            const int m = std::min(256, N - o);
            while (e < hits.size() && std::get<0>(hits[e]) * sr < o + m) { d.noteOn(std::get<1>(hits[e]), 1.0, std::max(0, (int)(std::get<0>(hits[e]) * sr) - o)); e++; }
            d.process(L.data() + o, R.data() + o, m);
        }
        (void)ch; return L;
    };
    lgn::StrikeGlobal clean; clean.character = 0; clean.glue = 0; clean.clip = 0; clean.verbMix = 0;
    auto rms = [](const std::vector<float>& x, double a, double b) { double e = 0; int n = 0; for (int i = (int)(a * 48000); i < (int)(b * 48000); i++) { e += x[(size_t)i] * x[(size_t)i]; n++; } return std::sqrt(e / std::max(1, n)); };
    { auto open = run(clean, { { 0.0, 46 } }, 1.0); auto choked = run(clean, { { 0.0, 46 }, { 0.3, 42 } }, 1.0);
      expect(rms(open, 0.5, 0.9) > 0.003 && rms(choked, 0.5, 0.9) < rms(open, 0.5, 0.9) * 0.05, "the closed hat chokes the open hat"); }
    // melodic pad: the kick on pad 1 played at C4 (72) is an octave above C3 (60)
    { lgn::StrikeGlobal g = clean; g.melodicPad = 0;
      auto zc = [&](const std::vector<float>& x) { int c = 0; for (int i = 4800; i < 4800 + 9600; i++) c += x[(size_t)i - 1] < 0 && x[(size_t)i] >= 0; return c; };
      const int lo = zc(run(g, { { 0.0, 60 } }, 0.5)), hi = zc(run(g, { { 0.0, 72 } }, 0.5));
      expect(std::abs(hi - 2 * lo) <= 2, "melodic pad plays chromatically (an octave doubles the pitch)"); }
    // fast retriggers fade the previous hit instead of cutting it
    { std::vector<std::tuple<double, int>> hits; for (int k = 0; k < 20; k++) hits.push_back({ k * 0.05, 36 });
      auto o = run(clean, hits, 1.2); double st = 0; for (size_t i = 1; i < o.size(); i++) st = std::max(st, (double)std::abs(o[i] - o[i - 1])); expect(st < 0.05, "rapid retriggers do not click"); }
    // every machine character is finite and keeps the level sensible
    bool chOk = true;
    for (int c = 0; c < 8; c++) { lgn::StrikeGlobal g; g.character = c; g.amount = 1; g.glue = 0.5; g.clip = 0.5; auto o = run(g, { { 0.0, 36 }, { 0.25, 42 }, { 0.5, 46 } }, 1.2);
      double pk = 0; for (float x : o) { chOk = chOk && std::isfinite(x); pk = std::max(pk, (double)std::abs(x)); } chOk = chOk && pk < 1.0 && pk > 0.05; }
    expect(chOk, "all eight machine characters (Clean .. SP-1200 .. Vinyl .. Modern) run clean and stay under 0 dBFS");
    // vinyl dust rides on the hits: audible under a hit, near silent in the gaps (not a constant crackle bed)
    { lgn::StrikeGlobal g; g.character = 6; g.amount = 1; g.glue = 0; g.clip = 0; g.verbMix = 0;
      auto o = run(g, { { 0.0, 42 } }, 3.0);
      double gap = 0; const size_t a = (size_t)(2.0 * sr), b = (size_t)(3.0 * sr); for (size_t i = a; i < b; i++) gap += (double)o[i] * o[i];
      gap = 10 * std::log10(gap / (double)(b - a) + 1e-14);
      expect(gap < -62, "vinyl noise falls away between hits (" + std::to_string(gap) + " dB)"); }
    // loop capture: a 2-bar pattern looped twice keeps the last full pass, timed from the loop start
    { lgn::HitCapture cap; const double blk = 0.25;
      auto play = [&](double from, double to, const std::vector<std::tuple<double, int, int>>& hits) {
          for (double b = from; b < to - 1e-9; b += blk) { cap.block(true, b, 90, 4, blk); for (auto& [t, pad, vel] : hits) if (t >= b && t < b + blk) cap.hit(t, pad, 60, vel); } };
      play(2.0, 8.0, { { 4.0, 0, 100 } });                       // started mid-loop: not a full pass, ignored
      play(0.0, 8.0, { { 0.0, 0, 110 }, { 2.0, 1, 90 }, { 6.0, 1, 95 }, { 6.5, 0, 80 } });
      play(0.0, 3.0, { { 0.0, 0, 30 } });                         // the third pass is stopped early
      cap.block(false, 3.0, 90, 4, blk);
      const auto t = cap.latest();
      bool ok = t.beats == 8 && t.hits.size() == 4 && t.hits[0].beat == 0 && t.hits[0].vel == 110 && t.hits[2].pad == 1 && t.hits[3].beat == 6.5 && t.bpm == 90;
      expect(ok, "loop capture keeps the last full 2-bar pass (" + std::to_string(t.hits.size()) + " hits, " + std::to_string(t.beats) + " beats)");
      // played once through a song section and stopped: the bars that hold notes, from the first bar line
      lgn::HitCapture once; for (double b = 16; b < 22; b += blk) { once.block(true, b, 120, 4, blk); if (b == 17.0) once.hit(17.0, 2, 60, 100); if (b == 21.5) once.hit(21.5, 2, 60, 100); }
      once.block(false, 22, 120, 4, blk); const auto u = once.latest();
      expect(u.beats == 8 && u.hits.size() == 2 && u.hits[0].beat == 1.0 && u.hits[1].beat == 5.5, "a single play-through keeps its bars, starting at the bar line"); }
}

static void testChop() {
    using namespace lgn::chop;
    std::printf("Chop\n");
    const double sr = 44100; const int n = (int)(4 * sr);
    // a 120 BPM loop: a kick on every beat over a quiet 440 Hz pad
    auto set = std::make_shared<SampleSet>(); set->sr = sr; set->len = n;
    for (int c = 0; c < 2; c++) set->ch[c].assign((size_t)n, 0.0f);
    std::vector<float> kick((size_t)n, 0.0f), pad((size_t)n, 0.0f);
    std::vector<int> beats; for (int b = 0; b < 8; b++) beats.push_back((int)(b * 0.5 * sr) + 300);
    for (int b : beats) for (int i = 0; i < (int)(0.3 * sr) && b + i < n; i++) {
        const double t = i / sr; kick[(size_t)(b + i)] += (float)(0.8 * std::sin(2 * lgn::kPi * (55 + 120 * std::exp(-t * 40)) * t) * std::exp(-t * 9));
    }
    for (int i = 0; i < n; i++) pad[(size_t)i] = (float)(0.1 * std::sin(2 * lgn::kPi * 440 * i / sr));
    for (int c = 0; c < 2; c++) for (int i = 0; i < n; i++) set->ch[c][(size_t)i] = kick[(size_t)i] + pad[(size_t)i];
    // stems: kick as drums, pad as other
    set->hasStems = true;
    for (int k = 0; k < kStems; k++) for (int c = 0; c < 2; c++) set->stem[k][c].assign((size_t)n, 0.0f);
    for (int c = 0; c < 2; c++) { set->stem[0][c] = kick; set->stem[2][c] = pad; }

    const auto tr = transients(set->ch[0].data(), n, sr, 0.5);
    bool hit = tr.size() == beats.size();
    for (size_t i = 0; hit && i < beats.size(); i++) hit = std::abs(tr[i] - beats[i]) < (int)(0.003 * sr);
    expect(hit, "transients finds all 8 kicks within 3 ms (found " + std::to_string(tr.size()) + ")");
    const double bpm = detectBpm(set->ch[0].data(), n, sr);
    expect(std::abs(bpm - 120) < 0.5, "tempo detection finds 120 BPM (got " + std::to_string(bpm) + ")");

    {   // resampler: a 1 kHz tone survives 48k -> 44.1k -> 48k; content above the new Nyquist is removed
        std::vector<float> t(48000); for (int i = 0; i < 48000; i++) t[(size_t)i] = (float)std::sin(2 * lgn::kPi * 1000 * i / 48000.0);
        auto d = resample(t.data(), 48000, 48000, 44100), u = resample(d.data(), (int)d.size(), 44100, 48000);
        double e = 0, p = 0; for (int i = 2000; i < 44000; i++) { e += std::pow(u[(size_t)i] - t[(size_t)i], 2); p += t[(size_t)i] * t[(size_t)i]; }
        std::vector<float> hi(48000); for (int i = 0; i < 48000; i++) hi[(size_t)i] = (float)std::sin(2 * lgn::kPi * 23000 * i / 48000.0);
        auto hd = resample(hi.data(), 48000, 48000, 44100); double hp = 0; for (size_t i = 2000; i < hd.size() - 2000; i++) hp = std::max(hp, (double)std::abs(hd[i]));
        expect(10 * std::log10(e / p) < -60 && hp < 0.01, "resampler round trip is clean (" + std::to_string((int)(10 * std::log10(e / p))) + " dB) and filters above Nyquist"); }
    std::shared_ptr<const SampleSet> src = set;
    RenderSpec r; r.start = beats[2]; r.end = beats[4];
    { auto b = renderPad(src, r); expect(b->L == src->ch[0].data() + r.start && b->len == r.end - r.start && b->own[0].empty(), "a plain pad plays straight from the sample (no copy)"); }
    { auto q = r; q.reverse = true; auto b = renderPad(src, q); bool ok = b->len == r.end - r.start;
      for (int i = 0; ok && i < b->len; i++) ok = b->L[i] == src->ch[0][(size_t)(r.end - 1 - i)]; expect(ok, "reverse plays the region backwards"); }
    { auto q = r; for (auto& s : q.stems) s = 0; q.stems[0] = 1; auto b = renderPad(src, q); bool ok = true;
      for (int i = 0; ok && i < b->len; i++) ok = std::abs(b->L[i] - kick[(size_t)(r.start + i)]) < 1e-6f; expect(ok, "a stem-soloed pad plays only that stem (drums)"); }
    auto zcHz = [&](const float* x, int a, int len) { int c = 0; for (int i = a + 1; i < a + len; i++) c += x[i - 1] < 0 && x[i] >= 0; return c * sr / len; };
    auto preEcho = [&](const PadBuffer& b, int at) { float pk = 0, pre = 0; for (int i = at - 400; i < at + 400; i++) if (i >= 0 && i < b.len) pk = std::max(pk, std::abs(b.L[i]));
        for (int i = at - (int)(0.02 * sr); i < at - (int)(0.002 * sr); i++) if (i >= 0) pre = std::max(pre, std::abs(b.L[i])); return 20 * std::log10(pre / std::max(1e-9f, pk) + 1e-9); };
    for (int algo = 0; algo < 2; algo++) {
        auto q = r; for (auto& s : q.stems) s = 0; q.stems[0] = 1; q.time = TimeMode::warp; q.sampleBpm = 120; q.hostBpm = 90; q.algo = (Algo)algo;
        auto b = renderPad(src, q);
        const int want = (int)std::lround((r.end - r.start) * 120.0 / 90.0);
        const int second = (int)std::lround((beats[3] - r.start) * 120.0 / 90.0);
        float pk = 0; int at = 0; for (int i = second - 2000; i < second + 2000; i++) if (std::abs(b->L[i]) > pk) { pk = std::abs(b->L[i]); at = i; }
        const double pe = preEcho(*b, second);
        expect(b->len == want && std::abs(at - second) < (int)(0.012 * sr) && (algo == 0 || pe < -40),
               std::string(algo ? "Beats" : "Tonal") + " warp 120 -> 90 BPM: exact length, hits land on the new grid" + (algo ? ", attacks stay clean (pre-echo " : " (pre-echo ") + std::to_string((int)pe) + " dB)");
    }
    { auto q = r; for (auto& s : q.stems) s = 0; q.stems[2] = 1; q.time = TimeMode::stretch; q.stretch = 1; q.semis = 12; auto b = renderPad(src, q);
      expect(b->len == r.end - r.start && std::abs(zcHz(b->L, 4000, 20000) - 880) < 6, "pitch shift without changing length (+12 st: 440 -> 880 Hz)"); }
    { auto q = r; for (auto& s : q.stems) s = 0; q.stems[2] = 1; q.time = TimeMode::stretch; q.stretch = 2; auto b = renderPad(src, q);
      expect(b->len == 2 * (r.end - r.start) && std::abs(zcHz(b->L, 4000, 40000) - 440) < 4, "time stretch x2 keeps the pitch (440 Hz)"); }

    // playback
    auto play = [&](std::function<void(ChopEngine&, std::vector<std::unique_ptr<PadBuffer>>&)> setup, std::vector<std::tuple<double, int, bool>> ev, double secs) {
        ChopEngine e; e.prepare(sr); std::vector<std::unique_ptr<PadBuffer>> bufs; setup(e, bufs);
        const int N = (int)(secs * sr); std::vector<float> L((size_t)N, 0.0f), R((size_t)N, 0.0f); size_t k = 0;
        for (int o = 0; o < N; o += 64) {
            while (k < ev.size() && std::get<0>(ev[k]) * sr <= o) { if (std::get<2>(ev[k])) e.noteOn(std::get<1>(ev[k]), 1.0f); else e.noteOff(std::get<1>(ev[k])); k++; }
            e.process(L.data() + o, R.data() + o, std::min(64, N - o));
        }
        return L;
    };
    auto padFrom = [&](RenderSpec q) { return renderPad(src, q); };
    auto lastSound = [](const std::vector<float>& x) { for (int i = (int)x.size() - 1; i >= 0; i--) if (std::abs(x[(size_t)i]) > 1e-4f) return i; return -1; };
    auto plain = [&](RenderSpec q, PadPlay pp) { return [=, &padFrom](ChopEngine& e, std::vector<std::unique_ptr<PadBuffer>>& bufs) { bufs.push_back(padFrom(q)); e.buffers[0] = bufs.back().get(); e.pads[0] = pp; }; };
    { PadPlay pp; pp.note = 36; pp.velSens = 0; auto o = play(plain(r, pp), { { 0.0, 36, true }, { 0.01, 36, false } }, 1.5);
      const int end = lastSound(o); expect(std::abs(end - (r.end - r.start)) < 200, "one-shot plays the whole chop and stops at its end"); }
    { PadPlay pp; pp.note = 36; pp.mode = PlayMode::noteOn; pp.releaseMs = 20; auto o = play(plain(r, pp), { { 0.0, 36, true }, { 0.2, 36, false } }, 1.5);
      const int end = lastSound(o); expect(end > (int)(0.2 * sr) && end < (int)(0.24 * sr), "note-on mode releases on note-off"); }
    { PadPlay pp; pp.note = 36; pp.mode = PlayMode::loop; auto o = play(plain(r, pp), { { 0.0, 36, true }, { 2.5, 36, false } }, 3.0);
      expect(lastSound(o) > (int)(2.45 * sr), "loop mode keeps looping while held"); }
    { PadPlay pp; pp.note = 36; pp.tune = 12; auto o = play(plain(r, pp), { { 0.0, 36, true } }, 1.5);
      expect(std::abs(lastSound(o) - (r.end - r.start) / 2) < 200, "repitch +12 plays twice as fast"); }
    {   // mute group: pad 2 cuts pad 1
        auto setup = [&](ChopEngine& e, std::vector<std::unique_ptr<PadBuffer>>& bufs) {
            auto q = r; q.start = 0; q.end = n; bufs.push_back(padFrom(q)); e.buffers[0] = bufs.back().get();
            auto q2 = r; bufs.push_back(padFrom(q2)); e.buffers[1] = bufs.back().get();
            e.pads[0].note = 36; e.pads[0].mute = 1; e.pads[1].note = 37; e.pads[1].mute = 1; };
        auto o = play(setup, { { 0.0, 36, true }, { 0.5, 37, true } }, 3.0);
        expect(lastSound(o) < (int)(0.5 * sr) + (r.end - r.start) + 400, "mute group: a new pad cuts the other pad in its group"); }
    {   // a chop starting mid-waveform does not click
        auto q = r; q.start = beats[2] + 777; q.end = q.start + 5000; for (auto& s : q.stems) s = 0; q.stems[2] = 1;
        PadPlay pp; pp.note = 36; auto o = play(plain(q, pp), { { 0.0, 36, true } }, 0.3);
        double st = 0; for (size_t i = 1; i < o.size(); i++) st = std::max(st, (double)std::abs(o[i] - o[i - 1])); expect(st < 0.03, "chop edges are de-clicked"); }
    {   // every voice gives its buffer back
        ChopEngine e; e.prepare(sr); auto b = padFrom(r); e.buffers[0] = b.get(); e.pads[0].note = 36;
        std::vector<float> L(4096), R(4096); for (int k = 0; k < 40; k++) { e.noteOn(36, 1); e.process(L.data(), R.data(), 64); }
        for (int k = 0; k < 2000; k++) e.process(L.data(), R.data(), 64);
        expect(b->users.load() == 0 && e.activeVoices() == 0, "voices release their buffers (40 overlapping hits, voice stealing)"); }
}

static void testClip() {
    using namespace lgn;
    std::printf("Clipper\n");
    const double sr = 48000;
    // curves: unity below the knee, never past the ceiling, continuous
    bool ok = true;
    for (int s = 0; s < 5; s++) for (double x = -4; x <= 4; x += 0.001) { const double y = clipCurve(x, (ClipShape)s, 0.5); ok = ok && std::abs(y) <= 1.0 + 1e-9; }
    expect(ok, "every shape stays inside the ceiling");
    ok = true; for (int s = 0; s < 5; s++) { double prev = clipCurve(-4, (ClipShape)s, 0.4); for (double x = -4; x <= 4; x += 0.0005) { const double y = clipCurve(x, (ClipShape)s, 0.4); ok = ok && std::abs(y - prev) < 0.002; prev = y; } }
    expect(ok, "every shape is continuous");
    expect(std::abs(clipCurve(0.3, ClipShape::hard, 0) - 0.3) < 1e-12 && std::abs(clipCurve(0.3, ClipShape::soft, 0) - 0.3) < 1e-12 && std::abs(clipCurve(0.01, ClipShape::tape, 0) - 0.01) < 1e-5,
           "quiet signals pass at unity gain");
    expect(std::abs(clipCurve(0.8, ClipShape::analog, 0) + clipCurve(-0.8, ClipShape::analog, 0)) > 0.05, "Analog is asymmetric (even harmonics)");

    auto run = [&](ClipParams q, const std::vector<float>& in, std::vector<float>& out, int& lat) {
        ClipDsp d; d.set(q); d.prepare(sr); lat = d.latency();
        std::vector<float> L(in), R(in); float* ch[2] = { L.data(), R.data() };
        for (size_t o = 0; o < in.size(); o += 256) { float* c2[2] = { ch[0] + o, ch[1] + o }; d.process(c2, 2, (int)std::min<size_t>(256, in.size() - o)); }
        out = L;
    };
    const int N = (int)sr;
    std::vector<float> sine((size_t)N); for (int i = 0; i < N; i++) sine[(size_t)i] = (float)(0.9 * std::sin(2 * kPi * 5003 * i / sr));
    // aliasing: a 5 kHz sine driven 12 dB into hard clipping. Harmonics above 24 kHz fold back to non-multiples of 5003.
    auto alias = [&](int os) {
        ClipParams q; q.inputDb = 12; q.os = os; q.strict = false; std::vector<float> y; int lat; run(q, sine, y, lat);
        Fft fft(15); std::vector<std::complex<double>> b(32768);
        for (int i = 0; i < 32768; i++) b[(size_t)i] = { y[(size_t)(8000 + i)] * (0.5 - 0.5 * std::cos(2 * kPi * i / 32768)), 0 };
        fft.transform(b.data(), false);
        double harm = 0, rest = 0;
        for (int k = 1; k < 16384; k++) {
            const double f = k * sr / 32768, m = std::norm(b[(size_t)k]);
            const double h = f / 5003; const bool isH = std::abs(h - std::round(h)) * 5003 < 40 && std::round(h) >= 1;
            (isH ? harm : rest) += m;
        }
        return 10 * std::log10(rest / harm);
    };
    const double a1 = alias(0), a8 = alias(3);
    expect(a8 < a1 - 20, "8x oversampling cuts aliasing by more than 20 dB (" + std::to_string((int)a1) + " -> " + std::to_string((int)a8) + " dB)");
    {   ClipParams q; q.inputDb = 18; q.ceilingDb = -1; q.os = 2; q.shape = ClipShape::smooth; std::vector<float> y; int lat; run(q, sine, y, lat);
        float pk = 0; for (float v : y) pk = std::max(pk, std::abs(v));
        expect(pk <= (float)dbToGain(-1) + 1e-6f, "strict ceiling holds after oversampling (" + std::to_string(gainToDb(pk)) + " dBFS)"); }
    {   // below the ceiling, delta (what clipping removes) is near silent: the dry path is aligned with the wet one
        std::vector<float> quiet((size_t)N); for (int i = 0; i < N; i++) quiet[(size_t)i] = (float)(0.2 * std::sin(2 * kPi * 997 * i / sr));
        ClipParams q; q.os = 3; q.delta = true; std::vector<float> y; int lat; run(q, quiet, y, lat);
        double e = 0; for (int i = 4000; i < N; i++) e += y[(size_t)i] * y[(size_t)i];
        const double db = 10 * std::log10(e / (N - 4000) / (0.02) + 1e-20);
        expect(db < -50, "latency compensation: delta of an unclipped signal is " + std::to_string((int)db) + " dB down (latency " + std::to_string(lat) + ")"); }
    {   // bass split leaves a quiet signal's level intact (the crossover sums flat)
        std::vector<float> two((size_t)N); for (int i = 0; i < N; i++) two[(size_t)i] = (float)(0.2 * std::sin(2 * kPi * 60 * i / sr) + 0.2 * std::sin(2 * kPi * 2000 * i / sr));
        ClipParams q; q.os = 1; q.splitHz = 120; std::vector<float> y; int lat; run(q, two, y, lat);
        double ei = 0, eo = 0; for (int i = 8000; i < N; i++) { ei += two[(size_t)i] * two[(size_t)i]; eo += y[(size_t)i] * y[(size_t)i]; }
        expect(std::abs(10 * std::log10(eo / ei)) < 0.2, "bass split sums flat");
        q.delta = true; run(q, two, y, lat); double ed = 0; for (int i = 8000; i < N; i++) ed += y[(size_t)i] * y[(size_t)i];
        expect(10 * std::log10(ed / ei) < -50, "bass split: dry path in phase (delta " + std::to_string((int)(10 * std::log10(ed / ei))) + " dB)"); }
    {   // auto gain: a quiet signal driven +6 dB comes out at the same level
        std::vector<float> quiet((size_t)N); for (int i = 0; i < N; i++) quiet[(size_t)i] = (float)(0.1 * std::sin(2 * kPi * 440 * i / sr));
        ClipParams q; q.inputDb = 6; q.autoGain = true; q.os = 1; std::vector<float> y; int lat; run(q, quiet, y, lat);
        double ei = 0, eo = 0; for (int i = 8000; i < N; i++) { ei += quiet[(size_t)i] * quiet[(size_t)i]; eo += y[(size_t)i] * y[(size_t)i]; }
        expect(std::abs(10 * std::log10(eo / ei)) < 0.1, "auto gain undoes the drive"); }
    {   // parallel: 50% mix of a heavily driven signal blends with the original, not the driven input
        ClipParams q; q.inputDb = 18; q.ceilingDb = -1; q.mix = 0.5; q.os = 1; std::vector<float> y; int lat; run(q, sine, y, lat);
        float pk = 0; for (int i = 4000; i < N; i++) pk = std::max(pk, std::abs(y[(size_t)i]));
        expect(pk < 0.9f * 0.5f + (float)dbToGain(-1) * 0.5f + 0.01f, "parallel mix blends with the undriven input (peak " + std::to_string(gainToDb(pk)) + " dBFS)"); }
}

static void testFreeze() {
    using namespace lgn;
    std::printf("Freeze\n");
    const double sr = 48000;
    // run a mono signal through, with params changing at given times
    auto run = [&](std::function<float(int)> sig, int len, std::function<void(FreezeParams&, int)> at, int& lat) {
        auto d = std::make_unique<FreezeDsp>(); FreezeParams q; at(q, 0); d->set(q); d->prepare(sr); lat = d->latency();
        std::vector<float> L((size_t)len), R((size_t)len);
        for (int o = 0; o < len; o += 256) {
            FreezeParams q2; at(q2, o); d->set(q2);
            const int m = std::min(256, len - o);
            for (int i = 0; i < m; i++) L[(size_t)(o + i)] = R[(size_t)(o + i)] = sig(o + i);
            float* ch[2] = { L.data() + o, R.data() + o }; d->process(ch, 2, m);
        }
        return L;
    };
    auto rms = [](const std::vector<float>& x, int a, int b) { double e = 0; for (int i = a; i < b; i++) e += x[(size_t)i] * x[(size_t)i]; return std::sqrt(e / std::max(1, b - a)); };
    auto zcHz = [&](const std::vector<float>& x, int a, int b) { int c = 0; for (int i = a + 1; i < b; i++) c += x[(size_t)i - 1] < 0 && x[(size_t)i] >= 0; return c * sr / (b - a); };
    int lat = 0;
    {   // nothing engaged: the input comes out unchanged, N samples later
        auto sig = [&](int i) { return (float)(0.3 * std::sin(2 * kPi * 441 * i / sr) + 0.1 * std::sin(2 * kPi * 3113 * i / sr)); };
        const int len = (int)sr; auto y = run(sig, len, [](FreezeParams&, int) {}, lat);
        double e = 0, s = 0; for (int i = lat + 4096; i < len; i++) { const double d = y[(size_t)i] - sig(i - lat); e += d * d; s += (double)sig(i) * sig(i); }
        expect(10 * std::log10(e / s) < -80, "transparent when idle (latency " + std::to_string(lat) + ", error " + std::to_string((int)(10 * std::log10(e / s))) + " dB)"); }
    {   // freeze a 440 Hz tone, then silence: the tone sustains at the same pitch and a steady level
        const int len = (int)(sr * 5);
        auto sig = [&](int i) { return i < (int)sr ? (float)(0.3 * std::sin(2 * kPi * 440 * i / sr)) : 0.0f; };
        auto y = run(sig, len, [&](FreezeParams& q, int o) { q.freeze = o >= (int)(0.6 * sr); q.fadeMs = 50; }, lat);
        const double a = rms(y, (int)(2 * sr), (int)(3 * sr)), b = rms(y, (int)(4 * sr), (int)(5 * sr)), in = 0.3 / std::sqrt(2.0);
        const double hz = zcHz(y, (int)(3 * sr), (int)(4 * sr));
        expect(std::abs(20 * std::log10(a / in)) < 3 && std::abs(20 * std::log10(b / a)) < 0.5 && std::abs(hz - 440) < 3,
               "freeze sustains a tone after the input stops (" + std::to_string(hz) + " Hz, " + std::to_string(20 * std::log10(a / in)) + " dB)"); }
    {   // shifted +12: the frozen tone an octave up
        const int len = (int)(sr * 3);
        auto sig = [&](int i) { return i < (int)sr ? (float)(0.3 * std::sin(2 * kPi * 440 * i / sr)) : 0.0f; };
        auto y = run(sig, len, [&](FreezeParams& q, int o) { q.freeze = o >= (int)(0.6 * sr); q.fadeMs = 50; q.shift = 12; }, lat);
        const double hz = zcHz(y, (int)(2 * sr), (int)(3 * sr));
        expect(std::abs(hz - 880) < 6, "shift moves the frozen tone (+12 st: " + std::to_string(hz) + " Hz)"); }
    {   // release: unfreezing fades back to the (silent) input
        const int len = (int)(sr * 4);
        auto sig = [&](int i) { return i < (int)sr ? (float)(0.3 * std::sin(2 * kPi * 440 * i / sr)) : 0.0f; };
        auto y = run(sig, len, [&](FreezeParams& q, int o) { q.freeze = o >= (int)(0.6 * sr) && o < (int)(2 * sr); q.fadeMs = 100; }, lat);
        expect(rms(y, (int)(3 * sr), len) < 1e-3, "unfreezing fades out"); }
    {   // automation on the downbeat: Freeze turns on exactly as a short hit starts (silence before it). It must hold
        // the hit, not the silence that came before it
        const int len = (int)(sr * 4), on = (int)sr;
        auto sig = [&](int i) { return i >= on && i < on + (int)(0.25 * sr) ? (float)(0.3 * std::sin(2 * kPi * 330 * i / sr)) : 0.0f; };
        auto y = run(sig, len, [&](FreezeParams& q, int o) { q.freeze = o >= on; q.fadeMs = 30; }, lat);
        const double a = rms(y, (int)(2.5 * sr), (int)(3.5 * sr)), in = 0.3 / std::sqrt(2.0);
        expect(20 * std::log10(a / in) > -4, "freeze switched on right at a hit holds the hit (" + std::to_string(20 * std::log10(a / in + 1e-12)) + " dB)"); }
    {   // Freeze already on before any sound (a clip that starts frozen): it waits and holds the first sound
        const int len = (int)(sr * 4), on = (int)sr;
        auto sig = [&](int i) { return i >= on && i < on + (int)(0.3 * sr) ? (float)(0.3 * std::sin(2 * kPi * 330 * i / sr)) : 0.0f; };
        auto y = run(sig, len, [&](FreezeParams& q, int) { q.freeze = true; q.fadeMs = 30; }, lat);
        const double a = rms(y, (int)(2.5 * sr), (int)(3.5 * sr)), in = 0.3 / std::sqrt(2.0);
        expect(20 * std::log10(a / in) > -4, "freeze on during silence holds the first sound that arrives (" + std::to_string(20 * std::log10(a / in + 1e-12)) + " dB)"); }
    {   // blur smears clicks: the peak-to-RMS ratio drops a lot
        const int len = (int)(sr * 3);
        auto sig = [&](int i) { return i % 12000 == 0 ? 0.9f : 0.0f; };
        auto y = run(sig, len, [&](FreezeParams& q, int) { q.blur = 0.5; q.smear = 0.3; }, lat);
        float pk = 0; for (int i = (int)sr; i < len; i++) pk = std::max(pk, std::abs(y[(size_t)i]));
        const double crest = 20 * std::log10(pk / rms(y, (int)sr, len));
        expect(crest < 15, "blur smears clicks into a wash (crest " + std::to_string((int)crest) + " dB, clicks are ~40 dB)"); }
}

// run a stereo pair through a processor in 256-sample blocks
template <typename D> static void runStereo(D& d, std::vector<float>& L, std::vector<float>& R) {
    for (size_t o = 0; o < L.size(); o += 256) { float* ch[2] = { L.data() + o, R.data() + o }; d.process(ch, 2, (int)std::min<size_t>(256, L.size() - o)); }
}
static double rmsOf(const std::vector<float>& x, int a, int b) { double e = 0; for (int i = a; i < b; i++) e += x[(size_t)i] * x[(size_t)i]; return std::sqrt(e / std::max(1, b - a)); }
static double toneLevel(const std::vector<float>& x, int a, int b, double f, double sr) {   // amplitude of one sinusoid
    double re = 0, im = 0; for (int i = a; i < b; i++) { re += x[(size_t)i] * std::cos(2 * lgn::kPi * f * i / sr); im += x[(size_t)i] * std::sin(2 * lgn::kPi * f * i / sr); }
    return 2 * std::sqrt(re * re + im * im) / (b - a);
}

static void testSnap() {
    using namespace lgn;
    std::printf("Snap\n");
    const double sr = 48000; const int N = (int)sr * 2;
    // a snare-like hit every 0.5 s: noise burst with a 120 ms decay
    std::vector<float> hit((size_t)N); std::mt19937 rng(3); std::uniform_real_distribution<float> u(-1, 1);
    for (int i = 0; i < N; i++) { const int t = i % 24000; hit[(size_t)i] = (float)(0.5 * u(rng) * std::exp(-t / (0.12 * sr))); }
    auto run = [&](SnapParams q) { SnapDsp d; d.set(q); d.prepare(sr); auto L = hit, R = hit; runStereo(d, L, R); return L; };
    auto attackVsTail = [&](const std::vector<float>& y) { double a = 0, t = 0; for (int k = 1; k < 4; k++) { a += rmsOf(y, k * 24000, k * 24000 + 480); t += rmsOf(y, k * 24000 + 9600, k * 24000 + 14400); } return 20 * std::log10(a / t); };
    SnapParams flat; flat.clipGuard = false;
    { auto y = run(flat); double e = 0; for (int i = 0; i < N; i++) e = std::max(e, (double)std::abs(y[(size_t)i] - hit[(size_t)i])); expect(e < 1e-6, "neutral settings change nothing"); }
    const double base = attackVsTail(hit);
    { SnapParams q = flat; q.attack = 1; const double r = attackVsTail(run(q)); expect(r > base + 4, "Attack +100% lifts hits over their tails by " + std::to_string((int)(r - base)) + " dB"); }
    { SnapParams q = flat; q.attack = -1; const double r = attackVsTail(run(q)); expect(r < base - 3, "Attack -100% softens hits (" + std::to_string((int)(r - base)) + " dB)"); }
    { SnapParams q = flat; q.sustain = -1; const double r = attackVsTail(run(q)); expect(r > base + 4, "Sustain -100% tightens tails (" + std::to_string((int)(r - base)) + " dB)"); }
    { SnapParams q = flat; q.sustain = 1; const double r = attackVsTail(run(q)); expect(r < base - 3, "Sustain +100% lengthens tails (" + std::to_string((int)(r - base)) + " dB)"); }
    { SnapParams q; q.attack = 1; q.outputDb = 12; auto y = run(q); float pk = 0; for (float v : y) pk = std::max(pk, std::abs(v)); expect(pk <= 1.0f, "clip guard keeps boosted hits under 0 dBFS"); }
}

static void testWidth() {
    using namespace lgn;
    std::printf("Width\n");
    const double sr = 48000; const int N = (int)sr;
    std::vector<float> L((size_t)N), R((size_t)N);
    for (int i = 0; i < N; i++) { const double lo = std::sin(2 * kPi * 50 * i / sr), hi = std::sin(2 * kPi * 2000 * i / sr);
        L[(size_t)i] = (float)(0.3 * lo + 0.3 * hi); R[(size_t)i] = (float)(-0.3 * lo + 0.1 * hi); }   // wide bass, partly wide highs
    auto run = [&](WidthParams q, std::vector<float>& a, std::vector<float>& b) { WidthDsp d; d.set(q); d.prepare(sr); a = L; b = R; runStereo(d, a, b); return d.correlation(); };
    std::vector<float> a, b;
    { WidthParams q; run(q, a, b); double e = 0; for (int i = 0; i < N; i++) e = std::max(e, (double)std::abs(a[(size_t)i] - L[(size_t)i]) + std::abs(b[(size_t)i] - R[(size_t)i])); expect(e < 1e-5, "100% width is untouched"); }
    { WidthParams q; q.width = 0; run(q, a, b); double e = 0; for (int i = 4800; i < N; i++) e = std::max(e, (double)std::abs(a[(size_t)i] - b[(size_t)i])); expect(e < 1e-5, "0% width is mono"); }
    {   WidthParams q; q.monoBass = true; q.monoHz = 150; run(q, a, b);
        std::vector<float> side((size_t)N), sideIn((size_t)N); for (int i = 0; i < N; i++) { side[(size_t)i] = 0.5f * (a[(size_t)i] - b[(size_t)i]); sideIn[(size_t)i] = 0.5f * (L[(size_t)i] - R[(size_t)i]); }
        const double lo = 20 * std::log10(toneLevel(side, 9600, N, 50, sr) / toneLevel(sideIn, 9600, N, 50, sr));
        const double hi = 20 * std::log10(toneLevel(side, 9600, N, 2000, sr) / toneLevel(sideIn, 9600, N, 2000, sr));
        expect(lo < -20 && std::abs(hi) < 0.3, "mono bass removes side below the crossover (50 Hz " + std::to_string((int)lo) + " dB, 2 kHz " + std::to_string(hi).substr(0, 5) + " dB)"); }
    {   std::vector<float> s((size_t)N); for (int i = 0; i < N; i++) s[(size_t)i] = (float)std::sin(2 * kPi * 440 * i / sr);
        WidthDsp d; WidthParams q; d.set(q); d.prepare(sr); auto x = s, y = s; runStereo(d, x, y); const double same = d.correlation();
        WidthDsp d2; WidthParams q2; q2.flipR = true; d2.set(q2); d2.prepare(sr); x = s; y = s; runStereo(d2, x, y); const double opp = d2.correlation();
        expect(same > 0.99 && opp < -0.99, "correlation reads +1 for mono, -1 for a flipped channel"); }
}

static void testMod() {
    using namespace lgn;
    std::printf("Mod\n");
    const double sr = 48000; const int N = (int)sr * 2;
    std::vector<float> s((size_t)N); for (int i = 0; i < N; i++) s[(size_t)i] = (float)(0.5 * std::sin(2 * kPi * 1000 * i / sr));
    {   // vibrato: the pitch moves (zero-crossing rate varies across the LFO cycle)
        ModDsp d; ModParams q; q.mode = ModMode::vibrato; q.rateHz = 2; q.depth = 1; d.set(q); d.prepare(sr); auto L = s, R = s; runStereo(d, L, R);
        double lo = 1e9, hi = 0; for (int w = 0; w < 16; w++) { int c = 0; const int a = 4800 + w * 2400; for (int i = a + 1; i < a + 2400; i++) c += L[(size_t)i - 1] < 0 && L[(size_t)i] >= 0; const double f = c * sr / 2400; lo = std::min(lo, f); hi = std::max(hi, f); }
        expect(hi - lo > 30, "vibrato wobbles the pitch (" + std::to_string((int)lo) + "-" + std::to_string((int)hi) + " Hz)"); }
    {   // phaser: a moving notch makes a steady tone's level swing
        ModDsp d; ModParams q; q.mode = ModMode::phaser; q.rateHz = 1; q.depth = 1; q.mix = 0.5; d.set(q); d.prepare(sr); auto L = s, R = s; runStereo(d, L, R);
        double lo = 1e9, hi = 0; for (int w = 0; w < 40; w++) { const double r = rmsOf(L, 4800 + w * 1000, 5800 + w * 1000); lo = std::min(lo, r); hi = std::max(hi, r); }
        expect(20 * std::log10(hi / lo) > 10, "phaser sweeps a notch (" + std::to_string((int)(20 * std::log10(hi / lo))) + " dB swing)"); }
    {   // stability: maximum feedback on noise stays bounded
        std::vector<float> nz((size_t)N); std::mt19937 rng(9); std::uniform_real_distribution<float> u(-0.5f, 0.5f); for (auto& v : nz) v = u(rng);
        bool ok = true;
        for (int m : { 1, 2 }) for (double fb : { 0.95, -0.95 }) { ModDsp d; ModParams q; q.mode = (ModMode)m; q.feedback = fb; q.depth = 1; q.rateHz = 0.3; q.mix = 1; d.set(q); d.prepare(sr);
            auto L = nz, R = nz; runStereo(d, L, R); for (float v : L) ok = ok && std::isfinite(v) && std::abs(v) < 20; }
        expect(ok, "flanger and phaser stay stable at full feedback"); }
    {   ModDsp d; ModParams q; q.mode = ModMode::chorus; q.voices = 4; q.depth = 0.8; q.mix = 1; d.set(q); d.prepare(sr); auto L = s, R = s; runStereo(d, L, R);
        double c = 0, l = 0, r = 0; for (int i = 4800; i < N; i++) { c += L[(size_t)i] * R[(size_t)i]; l += L[(size_t)i] * L[(size_t)i]; r += R[(size_t)i] * R[(size_t)i]; }
        expect(c / std::sqrt(l * r) < 0.9, "chorus spread widens a mono source (correlation " + std::to_string(c / std::sqrt(l * r)).substr(0, 4) + ")"); }
}

static void testLoudness() {
    using namespace lgn;
    std::printf("Meter\n");
    const double sr = 48000;
    auto measure = [&](std::function<float(int, int)> sig, int len) { auto d = std::make_unique<LoudnessDsp>(); d->prepare(sr);
        std::vector<float> L((size_t)len), R((size_t)len); for (int i = 0; i < len; i++) { L[(size_t)i] = sig(i, 0); R[(size_t)i] = sig(i, 1); }
        for (int o = 0; o < len; o += 512) { const float* ch[2] = { L.data() + o, R.data() + o }; d->process(ch, 2, std::min(512, len - o)); }
        return d; };
    {   // BS.1770: a 997 Hz sine at -20 dBFS on both channels reads -20 LUFS
        auto d = measure([&](int i, int) { return (float)(0.1 * std::sin(2 * kPi * 997 * i / sr)); }, (int)(sr * 10));
        expect(std::abs(d->integrated() + 20) < 0.1 && std::abs(d->momentary() + 20) < 0.1 && std::abs(d->shortTermL() + 20) < 0.1,
               "997 Hz at -20 dBFS reads -20.0 LUFS (integrated " + std::to_string(d->integrated()).substr(0, 6) + ")"); }
    {   // gating: silence after the tone does not pull the integrated reading down
        auto d = measure([&](int i, int) { return i < (int)(sr * 10) ? (float)(0.1 * std::sin(2 * kPi * 997 * i / sr)) : 0.0f; }, (int)(sr * 20));
        expect(std::abs(d->integrated() + 20) < 0.15, "silence is gated out of integrated loudness"); }
    {   // EBU Tech 3341 style: 20 s at -20 then 20 s at -30 (both above the gate) integrate to about -22.6 LUFS
        auto d = measure([&](int i, int) { return (float)((i < (int)(sr * 20) ? 0.1 : 0.0316228) * std::sin(2 * kPi * 997 * i / sr)); }, (int)(sr * 40));
        expect(std::abs(d->integrated() + 22.6) < 0.2, "integrated across a level change (" + std::to_string(d->integrated()).substr(0, 6) + " LUFS)");
        expect(std::abs(d->range() - 10) < 1.0, "loudness range of a 10 dB step reads ~10 LU (" + std::to_string(d->range()).substr(0, 5) + ")"); }
    {   // true peak: a quarter-rate sine phased between samples peaks at 0 dBTP while samples read -3 dB
        auto d = measure([&](int i, int) { return (float)std::sin(2 * kPi * (sr / 4) * i / sr + kPi / 4); }, (int)sr);
        expect(std::abs(d->truePeakDb()) < 0.3 && d->samplePeakDb() < -2.5, "true peak finds the inter-sample peak (" + std::to_string(d->truePeakDb()).substr(0, 5) + " dBTP, samples " + std::to_string(d->samplePeakDb()).substr(0, 5) + ")"); }
}

static void testMultiband() {
    using namespace lgn;
    std::printf("Multiband\n");
    const double sr = 48000; const int N = (int)sr * 2;
    std::vector<float> s((size_t)N); for (int i = 0; i < N; i++) s[(size_t)i] = (float)(0.25 * std::sin(2 * kPi * 60 * i / sr) + 0.25 * std::sin(2 * kPi * 800 * i / sr) + 0.25 * std::sin(2 * kPi * 6000 * i / sr));
    auto run = [&](MultibandParams q) { auto d = std::make_unique<MultibandDsp>(); d->set(q); d->prepare(sr); d->set(q); auto L = s, R = s; runStereo(*d, L, R); return L; };
    MultibandParams off; for (auto& b : off.band) { b.thresh = 0; b.ratio = 1; }
    {   auto y = run(off); bool ok = true; for (double f : { 60.0, 800.0, 6000.0 }) ok = ok && std::abs(20 * std::log10(toneLevel(y, 9600, N, f, sr) / 0.25)) < 0.1;
        expect(ok, "with no compression the three bands sum flat"); }
    {   MultibandParams q = off; q.band[0].thresh = -30; q.band[0].ratio = 8; auto y = run(q);
        const double lo = 20 * std::log10(toneLevel(y, 24000, N, 60, sr) / 0.25), mid = 20 * std::log10(toneLevel(y, 24000, N, 800, sr) / 0.25), hi = 20 * std::log10(toneLevel(y, 24000, N, 6000, sr) / 0.25);
        expect(lo < -6 && std::abs(mid) < 0.5 && std::abs(hi) < 0.5, "compressing the low band leaves mids and highs alone (" + std::to_string((int)lo) + " dB on 60 Hz)"); }
    {   MultibandParams q = off; q.band[2].solo = true; auto y = run(q);
        const double lo = toneLevel(y, 9600, N, 60, sr), hi = toneLevel(y, 9600, N, 6000, sr);
        expect(20 * std::log10(lo / 0.25) < -40 && std::abs(20 * std::log10(hi / 0.25)) < 0.3, "solo plays only that band"); }
}


static void testMelodyAndResonator() {
    std::printf("Melody + Resonator\n");
    namespace th = lgn::theory;
    std::vector<th::Slot> s = { { th::Chord{ 9, th::Q::Min7 }, 4 }, { th::Chord{ 5, th::Q::Maj7 }, 4 }, { th::Chord{ 0, th::Q::Maj }, 4 }, { th::Chord{ 7, th::Q::Maj }, 4 } };
    bool mono = true, inRange = true, nonEmpty = true, strongOnTones = true, inLoop = true;
    for (int st = 0; st < (int)th::MelodyStyle::count; st++) for (uint32_t seed = 1; seed < 30; seed++) {
        th::MelodyParams mp; mp.style = (th::MelodyStyle)st; mp.tonic = 9; mp.scale = th::Scale::Minor; mp.seed = seed; mp.density = (seed % 5) / 4.0; mp.range = (seed % 3) / 2.0;
        auto n = th::melody(s, mp);
        if (n.size() < 4) nonEmpty = false;
        for (size_t i = 0; i < n.size(); i++) {
            if (i && n[i].start < n[i - 1].start + n[i - 1].len - 1e-6) mono = false;
            if (n[i].pitch < mp.centre - 16 || n[i].pitch > mp.centre + 16) inRange = false;
            if (n[i].start < 0 || n[i].start + n[i].len > 16 + 1e-6) inLoop = false;
            // notes on beat one of a chord are chord tones (including colour tones)
            const double t = n[i].start; const int slot = (int)(t / 4);
            if (std::abs(t - slot * 4) < 1e-9) { auto pcs = th::pitchClasses(s[(size_t)slot].chord); pcs.push_back(th::pcOf(s[(size_t)slot].chord.root + 2));
                if (std::find(pcs.begin(), pcs.end(), th::pcOf(n[i].pitch)) == pcs.end()) strongOnTones = false; }
        }
    }
    expect(nonEmpty, "every style writes a melody");
    expect(mono, "melodies never overlap");
    expect(inRange, "melodies stay in their range");
    expect(inLoop, "melodies stay inside the loop");
    expect(strongOnTones, "downbeats land on chord tones");
    { th::MelodyParams mp; mp.seed = 7; auto a = th::melody(s, mp), b = th::melody(s, mp); bool same = a.size() == b.size(); for (size_t i = 0; same && i < a.size(); i++) same = a[i].pitch == b[i].pitch && a[i].start == b[i].start; expect(same, "melodies are deterministic per seed"); }
    // resonator: in tune, stable, glides
    const double sr = 48000;
    for (int mode = 0; mode < 3; mode++) {
        lgn::ResonatorBank b; b.prepare(sr); lgn::ResonatorBank::Settings st; st.mode = mode; st.mix = 1; b.set(st);
        int note = 57; b.setNotes(&note, 1);
        std::vector<float> L(48000, 0), R(48000, 0); L[10000] = R[10000] = 1;
        b.process(L.data(), R.data(), 48000);
        // zero crossings over the ringing tail
        // pitch by autocorrelation over the ringing tail (first peak within 90% of the strongest)
        std::vector<double> ac(1200); const size_t off = 12000, N = 8192;
        for (int lag = 0; lag < 1200; lag++) { double a = 0; for (size_t i = 0; i < N; i++) a += L[off + i] * L[off + i + (size_t)lag]; ac[(size_t)lag] = a; }
        int best = 40; for (int lag = 40; lag < 1199; lag++) if (ac[(size_t)lag] > ac[(size_t)best]) best = lag;
        for (int lag = 40; lag < best; lag++) if (ac[(size_t)lag] > 0.9 * ac[(size_t)best] && ac[(size_t)lag] >= ac[(size_t)lag - 1] && ac[(size_t)lag] >= ac[(size_t)lag + 1]) { best = lag; break; }
        const double a0 = ac[(size_t)best - 1], a1 = ac[(size_t)best], a2 = ac[(size_t)best + 1];
        const double hz = sr / (best + 0.5 * (a0 - a2) / (a0 - 2 * a1 + a2));
        expect(std::abs(hz - 220) < 3, "resonator mode " + std::to_string(mode) + " rings at 220 Hz (" + std::to_string(hz) + ")");
    }
    {   lgn::ResonatorBank b; b.prepare(sr); lgn::ResonatorBank::Settings st; st.decaySec = 10; st.mix = 1; b.set(st);
        int notes[24]; const int n = lgn::resonatorNotes({ 9, 0, 4, 7 }, 45, 4, notes); b.setNotes(notes, n);
        std::vector<float> L(96000), R(96000); uint32_t r = 1;
        double pk = 0; bool finite = true;
        for (int blk = 0; blk < 10; blk++) {
            for (size_t i = 0; i < L.size(); i++) { r = r * 1664525u + 1013904223u; L[i] = R[i] = ((r >> 9) / 4194304.0f - 1.0f) * 0.9f; }
            if (blk == 5) { int m[24]; const int k = lgn::resonatorNotes({ 5, 9, 0, 4 }, 41, 4, m); b.setNotes(m, k); }
            b.process(L.data(), R.data(), (int)L.size());
            for (float v : L) { finite &= std::isfinite(v); pk = std::max(pk, (double)std::abs(v)); }
        }
        expect(finite && pk < 1.5, "resonator stays bounded under loud noise with long decay (peak " + std::to_string(pk) + ")");
        expect(n == 16, "four notes over four octaves make 16 strings");
    }
}

static void testTheory() {
    using namespace lgn::theory;
    std::printf("Theory\n");
    {   const Chord cm9{ 0, Q::Min7, Ext::Nine }, f7{ 5, Q::Dom7 }, dmaj7{ 2, Q::Maj7 }, bb{ 10, Q::Maj, Ext::None, 1 };
        expect(chordName(cm9, true) == "Cm9" && chordName(f7, true) == "F7" && chordName(dmaj7, false) == "Dmaj7" && chordName(bb, true) == "Bb/D",
               "chord names (" + chordName(cm9, true) + " " + chordName(f7, true) + " " + chordName(dmaj7, false) + " " + chordName(bb, true) + ")"); }
    {   const Chord c = diatonic(0, theory::Scale::Major, 4, true), a = diatonic(9, theory::Scale::Minor, 0, false), b = diatonic(0, theory::Scale::Major, 6, true);
        expect(c.root == 7 && c.q == Q::Dom7 && a.q == Q::Min && b.q == Q::HalfDim, "diatonic chords: V7, i, viiø7"); }
    {   expect(numeral(Chord{ 8, Q::Maj7 }, 0) == "bVImaj7", "bVImaj7 numeral (" + numeral(Chord{ 8, Q::Maj7 }, 0) + ")");
        expect(numeral(Chord{ 2, Q::Min7, Ext::Nine }, 0) == "ii9", "ii9 numeral"); }
    {   // after G7 in C major, C should be on top
        const Chord g7{ 7, Q::Dom7 };
        auto s = suggest(0, theory::Scale::Major, Mood::Soulful, 0, &g7);
        expect(!s.empty() && s.front().chord.root == 0, "after G7 the top suggestion resolves to C (" + chordName(s.front().chord, false) + ")"); }
    {   // every mood, every scale: suggestions are well formed and normalised
        bool ok = true;
        for (int m = 0; m < (int)Mood::count; m++) for (int sc = 0; sc < (int)theory::Scale::count; sc++) for (int k = 0; k < 12; k += 5) {
            const Chord prev{ k, Q::Min };
            auto s = suggest(k, (theory::Scale)sc, (Mood)m, 0.5, &prev);
            ok = ok && s.size() >= 5 && std::abs(s.front().score - 1.0) < 1e-9;
            for (auto& x : s) ok = ok && x.score >= 0 && x.score <= 1.0 + 1e-9 && !x.why.empty() && !x.chord.sameHarmony(prev);
        }
        expect(ok, "suggestions are ranked, normalised and never repeat the previous chord"); }
    {   // generation: deterministic, fills every slot, keeps locked slots, no immediate repeats
        bool ok = true; int repeats = 0, starts = 0, total = 0;
        for (uint32_t seed = 1; seed < 200; seed++) {
            const Mood m = (Mood)(seed % (int)Mood::count); const theory::Scale sc = seed % 2 ? theory::Scale::Minor : theory::Scale::Major;
            std::vector<Chord> a(8), b(8); std::vector<bool> lock(8, false);
            generate(a, lock, (int)(seed % 12), sc, m, (seed % 3) / 2.0, seed); generate(b, lock, (int)(seed % 12), sc, m, (seed % 3) / 2.0, seed);
            ok = ok && a == b;
            for (int i = 1; i < 8; i++) { repeats += a[(size_t)i].sameHarmony(a[(size_t)i - 1]); total++; }
            starts += a[0].root == (int)(seed % 12);
            std::vector<Chord> c = a; lock[3] = true; c[3] = Chord{ 1, Q::Aug };
            generate(c, lock, (int)(seed % 12), sc, m, 0.5, seed + 99);
            ok = ok && c[3] == Chord{ 1, Q::Aug };
        }
        expect(ok, "generation is deterministic and keeps locked chords");
        expect(repeats * 50 < total, "consecutive chords rarely repeat (" + std::to_string(repeats) + "/" + std::to_string(total) + ")");
        expect(starts > 120, "most progressions start on the home chord (" + std::to_string(starts) + "/199)"); }
    {   // voice leading: a ii-V-I moves less than 8 semitones in total per change, all notes in range
        std::vector<int> prev; int worst = 0; bool range = true;
        for (const Chord c : { Chord{ 2, Q::Min7 }, Chord{ 7, Q::Dom7 }, Chord{ 0, Q::Maj7 }, Chord{ 9, Q::Min7 }, Chord{ 2, Q::Min7 } }) {
            auto v = voice(c, prev, 62, Voicing::Close);
            for (int x : v) range = range && x >= 45 && x <= 80;
            std::set<int> want; for (int pc : pitchClasses(c)) want.insert(pc);
            std::set<int> got; for (int x : v) got.insert(pcOf(x));
            range = range && got == want;
            if (!prev.empty()) { int mv = 0; for (int x : v) { int d = 99; for (int y : prev) d = std::min(d, std::abs(x - y)); mv += d; } worst = std::max(worst, mv); }
            prev = v;
        }
        expect(range && worst <= 6, "close voicings are complete, in range and move smoothly (worst " + std::to_string(worst) + " semitones)"); }
    {   bool ok = true;
        for (int v = 0; v < (int)Voicing::count; v++) for (int q = 0; q < (int)Q::count; q++) for (int e = 0; e < (int)Ext::count; e++) {
            auto n = voice(Chord{ 4, (Q)q, (Ext)e }, {}, 60, (Voicing)v);
            ok = ok && !n.empty() && n.front() >= 24 && n.back() <= 96;
        }
        expect(ok, "every quality, extension and voicing gives playable notes"); }
    {   // progression notes: each chord fills its slot exactly with the Hold rhythm
        std::vector<Slot> sl = { { Chord{ 0, Q::Min7 }, 4 }, { Chord{ 8, Q::Maj7 }, 4 }, { Chord{ 3, Q::Maj }, 2 }, { Chord{ 10, Q::Dom7 }, 6 } };
        ProgressionStyle st; st.bass = true;
        auto n = progressionNotes(sl, st);
        double end = 0; for (auto& x : n) end = std::max(end, x.start + x.len);
        int bass = 0; for (auto& x : n) bass += x.pitch < 48;
        expect(std::abs(end - 16) < 0.05 && bass == 4, "progression notes span the slots with one bass note per chord");
        bool all = true;
        for (int r = 0; r < (int)Rhythm::count; r++) { st.rhythm = (Rhythm)r; st.strumBeats = 0.04; st.humanize = 1; auto m = progressionNotes(sl, st); all = all && !m.empty(); for (auto& x : m) all = all && x.start >= 0 && x.len > 0 && x.start < 16 && x.vel >= 1 && x.vel <= 127; }
        expect(all, "every rhythm stays inside the loop with valid notes"); }
    {   // basslines: every style, deterministic, in range, starts each chord on its bass note
        std::vector<Slot> sl = { { Chord{ 9, Q::Min7 }, 4 }, { Chord{ 5, Q::Maj7 }, 4 }, { Chord{ 0, Q::Maj }, 4 }, { Chord{ 7, Q::Dom7, Ext::None, 1 }, 4 } };
        bool ok = true, det = true, roots = true; int slides808 = 0, slidesBoom = 0;
        for (int s = 0; s < (int)BassStyle::count; s++) for (int d = 0; d <= 2; d++) {
            BassParams bp; bp.style = (BassStyle)s; bp.density = d / 2.0; bp.syncopation = 0.5; bp.glide = 0.6; bp.seed = 7 + (uint32_t)d; bp.swing = d == 2 ? 0.5 : 0;
            auto a = bassline(sl, bp), b = bassline(sl, bp);
            det = det && a.size() == b.size();
            for (size_t i = 0; i < a.size() && i < b.size(); i++) det = det && a[i].pitch == b[i].pitch && a[i].start == b[i].start;
            for (auto& n : a) ok = ok && n.pitch >= 20 && n.pitch <= 60 && n.len > 0 && n.start >= 0 && n.start < 16 + 0.5;
            for (int c = 0; c < 4; c++) { bool f = false; for (auto& n : a) if (std::abs(n.start - c * 4) < 1e-6) f = f || pcOf(n.pitch) == bassPc(sl[(size_t)c].chord); roots = roots && f; }
            for (auto& n : a) { if (s == (int)BassStyle::Trap808) slides808 += n.slide; if (s == (int)BassStyle::BoomBap) slidesBoom += n.slide; }
        }
        expect(ok && det, "every bass style is deterministic with notes in range");
        expect(roots, "each chord starts on its bass note, slash chords included");
        expect(slides808 > slidesBoom, "808 styles slide more than boom bap (" + std::to_string(slides808) + " vs " + std::to_string(slidesBoom) + ")");
        BassParams lo, hi; lo.density = 0; hi.density = 1; lo.style = hi.style = BassStyle::Funk;
        expect(bassline(sl, hi).size() > bassline(sl, lo).size() + 6, "density adds notes"); }
    {   // detection round trip
        bool ok = true;
        for (const Chord c : { Chord{ 0, Q::Maj }, Chord{ 9, Q::Min }, Chord{ 7, Q::Dom7 }, Chord{ 2, Q::Min7 }, Chord{ 5, Q::Maj7 }, Chord{ 11, Q::HalfDim }, Chord{ 4, Q::Min7, Ext::Nine }, Chord{ 0, Q::Maj, Ext::None, 1 } }) {
            std::vector<int> notes; for (int i : intervals(c)) notes.push_back(48 + c.root + i);
            if (c.inv == 1) notes[0] += 12;
            const Chord d = detectChord(notes);
            ok = ok && d.root == c.root && d.q == c.q && d.ext == c.ext;
            if (!(d.root == c.root && d.q == c.q && d.ext == c.ext)) std::printf("    detected %s for %s\n", chordName(d, false).c_str(), chordName(c, false).c_str());
        }
        expect(ok, "chord detection recognises triads, sevenths, ninths and inversions");
        std::vector<Slot> sl = { { Chord{ 0, Q::Min7 }, 4 }, { Chord{ 8, Q::Maj7 }, 2 }, { Chord{ 10, Q::Dom7 }, 2 } };
        ProgressionStyle st; st.rhythm = Rhythm::Quarters;
        auto back = chordsFromNotes(progressionNotes(sl, st));
        bool same = back.size() == 3;
        for (size_t i = 0; same && i < 3; i++) same = back[i].chord.sameHarmony(sl[i].chord) && std::abs(back[i].beats - sl[i].beats) < 1e-6;
        expect(same, "chords read back from the notes the progression wrote"); }
    {   // MIDI file
        std::vector<Note> n = { { 60, 0, 1, 100 }, { 64, 0, 1, 90 }, { 36, 0.5, 3.5, 110, true } };
        auto f = writeMidi(n, 92, "Test");
        bool ok = f.size() > 40 && f[0] == 'M' && f[1] == 'T' && f[2] == 'h' && f[3] == 'd' && f[14] == 'M' && f[17] == 'k';
        const uint32_t L = (uint32_t)f[18] << 24 | (uint32_t)f[19] << 16 | (uint32_t)f[20] << 8 | f[21];
        ok = ok && L + 22 == f.size() && f[f.size() - 3] == 0xff && f[f.size() - 2] == 0x2f;
        int ons = 0; for (size_t i = 22; i + 2 < f.size(); i++) if ((f[i] & 0xf0) == 0x90 && f[i + 1] < 128 && f[i + 2] > 0 && f[i + 2] < 128) ons++;
        expect(ok && ons >= 3, "MIDI file is well formed"); }
    {   std::vector<double> times = { 0, 1.5, 3 }; int got = 0; double off = -1;
        eventsInRange(times, 4, 3.5, 5.75, [&](size_t i, double o) { got++; if (i == 1) off = o; });
        expect(got == 2 && std::abs(off - 2.0) < 1e-9, "loop events are found across the wrap"); }
    {   PreviewKeys k; k.prepare(48000); Preview808 b; b.prepare(48000); b.set(1.0, 0.5, 0.06);
        std::vector<float> L(48000), R(48000); bool ok = true;
        for (int snd = 0; snd < 3; snd++) {
            std::fill(L.begin(), L.end(), 0.0f); std::fill(R.begin(), R.end(), 0.0f); k.setSound(snd); k.kill();
            for (int nn : { 48, 55, 60, 63, 67, 70, 74 }) k.noteOn(nn, 1.0f);
            k.process(L.data(), R.data(), 24000); k.allOff(); k.process(L.data() + 24000, R.data() + 24000, 24000);
            float pk = 0, tail = 0; for (int i = 0; i < 48000; i++) { pk = std::max(pk, std::abs(L[(size_t)i])); if (i > 47000) tail = std::max(tail, std::abs(L[(size_t)i])); }
            ok = ok && pk > 0.05f && pk <= 1.0f && tail < pk * 0.5f && std::isfinite(pk);
        }
        std::fill(L.begin(), L.end(), 0.0f); std::fill(R.begin(), R.end(), 0.0f);
        b.noteOn(33, 1); b.process(L.data(), R.data(), 12000); b.noteOn(45, 1); b.noteOff(33); b.process(L.data() + 12000, R.data() + 12000, 12000);
        float pk = 0; for (float x : L) pk = std::max(pk, std::abs(x));
        ok = ok && pk > 0.1f && pk < 1.2f;
        expect(ok, "preview instruments play, stay in range and release"); }
}

// LGN Brass sample player, with synthetic "recordings" (sines) so pitch and timing can be measured exactly
static void testBrass() {
    using namespace lgn;
    std::printf("Brass\n");
    const double sr = 48000;
    // a sustain zone: a sine at its root, 1 s body with a loop of exactly 100 periods, then a 0.3 s decaying tail
    auto sineZone = [&](int inst, int art, int note, int layer, int layers, int rr, double amp, int kind) {
        BrassZone z; z.inst = inst; z.art = art; z.note = note; z.root = note; z.layer = layer; z.layers = layers; z.rr = rr; z.kind = kind; z.sr = 44100;
        const double f = 440.0 * std::pow(2.0, (note - 69) / 12.0);
        const int body = 44100, tail = kind == brass::Loop ? 13230 : 0, n = body + tail;
        std::vector<float> l((size_t)n);
        for (int i = 0; i < n; i++) { const double env = i < body ? 1.0 : std::exp(-(i - body) / 3000.0); l[(size_t)i] = (float)(amp * env * std::sin(2 * kPi * f * i / 44100.0)); }
        if (kind == brass::Loop) {
            const int per = (int)std::lround(100 * 44100.0 / f);
            // retune so the loop length holds a whole number of periods exactly
            const double f2 = 100 * 44100.0 / per;
            for (int i = 0; i < n; i++) { const double env = i < body ? 1.0 : std::exp(-(i - body) / 3000.0); l[(size_t)i] = (float)(amp * env * std::sin(2 * kPi * f2 * i / 44100.0)); }
            z.root = 69 + 12 * std::log2(f2 / 440.0);
            z.loopEnd = body; z.loopStart = body - per; z.bodyLen = body;
        }
        z.setAudio(l.data(), l.data(), n);
        return z;
    };
    auto lib = std::make_shared<BrassLibrary>();
    for (int note : { 48, 55, 60, 67, 72 }) {
        lib->zones.push_back(sineZone(brass::Trumpet, brass::Sustain, note, 0, 2, 0, 0.2, brass::Loop));
        lib->zones.push_back(sineZone(brass::Trumpet, brass::Sustain, note, 1, 2, 0, 0.6, brass::Loop));
        lib->zones.push_back(sineZone(brass::Trumpet, brass::Staccato, note, 0, 1, 0, 0.5, brass::Shot));
        lib->zones.push_back(sineZone(brass::Trumpet, brass::Staccato, note, 0, 1, 1, 0.3, brass::Shot));
        lib->zones.push_back(sineZone(brass::Trombone, brass::Sustain, note - 12, 0, 1, 0, 0.5, brass::Loop));
    }
    lib->index();
    auto run = [&](BrassEngine& e, int len, std::function<void(int)> at) {
        std::vector<float> L((size_t)len), R((size_t)len);
        for (int o = 0; o < len; o += 128) { at(o); e.process(L.data() + o, R.data() + o, std::min(128, len - o)); }
        return L;
    };
    auto rms = [](const std::vector<float>& x, int a, int b) { double s = 0; for (int i = a; i < b; i++) s += x[(size_t)i] * x[(size_t)i]; return std::sqrt(s / std::max(1, b - a)); };
    auto zcHz = [&](const std::vector<float>& x, int a, int b) { int c = 0; double first = -1, last = -1; for (int i = a + 1; i < b; i++) if (x[(size_t)i - 1] < 0 && x[(size_t)i] >= 0) { const double t = i - 1 + x[(size_t)i - 1] / (x[(size_t)i - 1] - x[(size_t)i]); if (first < 0) first = t; last = t; c++; } return c > 1 ? (c - 1) * sr / (last - first) : 0.0; };
    auto make = [&](BrassSettings s) { BrassEngine e; e.setLibrary(lib); e.prepare(sr); s.humanize = 0; e.set(s); return e; };
    {   // pitch: E4 from the C4 and G4 zones (nearest below), at the host rate
        BrassSettings s; auto e = make(s);
        auto y = run(e, (int)sr, [&](int o) { if (o == 0) e.noteOn(64, 0.9); });
        const double hz = zcHz(y, 4800, 40000), want = 440 * std::pow(2.0, (64 - 69) / 12.0);
        expect(std::abs(1200 * std::log2(hz / want)) < 2, "note 64 plays at " + std::to_string(hz) + " Hz (" + std::to_string(want) + ")");
    }
    {   // the loop: a 1 s sustain held for 5 s stays at a steady level, then the release tail ends the note
        BrassSettings s; s.releaseMs = 400; auto e = make(s);
        auto y = run(e, (int)(sr * 6.5), [&](int o) { if (o == 0) e.noteOn(60, 0.9); if (o == (int)(sr * 5)) e.noteOff(60); });
        const double a = rms(y, (int)(0.2 * sr), (int)(0.9 * sr)), b = rms(y, (int)(4.0 * sr), (int)(4.9 * sr));
        double jump = 0; for (int i = (int)(0.5 * sr); i < (int)(4.9 * sr); i++) jump = std::max(jump, (double)std::abs(y[(size_t)i] - y[(size_t)i - 1]));
        const double maxStep = 0.6 * 2 * kPi * 262 / sr * 1.3;   // the sine's own steepest step, with margin
        expect(std::abs(20 * std::log10(b / a)) < 0.3 && jump < maxStep, "a held note loops seamlessly (level " + std::to_string(20 * std::log10(b / a)) + " dB, biggest step " + std::to_string(jump) + ")");
        expect(rms(y, (int)(6.2 * sr), (int)(6.5 * sr)) < 1e-4 && e.activeVoices() == 0, "release ends the note");
    }
    {   // velocity picks the dynamic layer (soft 0.2, loud 0.6)
        BrassSettings s; s.velSens = 0; auto e1 = make(s), e2 = make(s);
        auto soft = run(e1, (int)(0.5 * sr), [&](int o) { if (o == 0) e1.noteOn(60, 0.2); });
        auto loud = run(e2, (int)(0.5 * sr), [&](int o) { if (o == 0) e2.noteOn(60, 0.95); });
        const double r = rms(loud, 4800, 20000) / rms(soft, 4800, 20000);
        expect(std::abs(r - 3.0) < 0.1, "velocity selects the layer (loud/soft " + std::to_string(r) + ", recorded 3.0)");
    }
    {   // staccato plays through a short note and round robins alternate
        BrassSettings s; s.art = brass::Staccato; auto e = make(s);
        auto y = run(e, (int)(2.4 * sr), [&](int o) { if (o == 0) e.noteOn(60, 0.9); if (o == 1280) e.noteOff(60); if (o == (int)(1.2 * sr)) e.noteOn(60, 0.9); if (o == (int)(1.2 * sr) + 1280) e.noteOff(60); });
        const double a = rms(y, (int)(0.5 * sr), (int)(0.9 * sr)), b = rms(y, (int)(1.7 * sr), (int)(2.1 * sr));
        expect(a > 0.2 && b > 0.1 && std::abs(a / b - 0.5 / 0.3) < 0.1, "staccato plays through and round robins alternate (" + std::to_string(a) + ", " + std::to_string(b) + ")");
    }
    {   // a missing articulation falls back to sustain, with vibrato added for Vibrato
        expect(lib->resolve(brass::Trombone, brass::Harmon) == brass::Sustain && lib->resolve(brass::Trumpet, brass::Staccato) == brass::Staccato, "missing articulations fall back to sustain");
    }
    {   // legato: the slide lands on the new pitch, with no second attack left sounding
        BrassSettings s; s.legato = true; s.glideMs = 80; auto e = make(s);
        auto y = run(e, (int)(2 * sr), [&](int o) { if (o == 0) e.noteOn(60, 0.9); if (o == (int)(0.8 * sr)) e.noteOn(65, 0.9); if (o == (int)(0.81 * sr)) e.noteOff(60); });
        const double hz = zcHz(y, (int)(1.3 * sr), (int)(1.9 * sr)), want = 440 * std::pow(2.0, (65 - 69) / 12.0);
        expect(std::abs(1200 * std::log2(hz / want)) < 3 && e.activeVoices() == 1, "legato slides to the new note (" + std::to_string(hz) + " Hz, " + std::to_string(e.activeVoices()) + " voice)");
    }
    {   // a section: trumpet plus trombone an octave down, both sounding
        BrassSettings s; s.members = { { brass::Trumpet, 0 }, { brass::Trombone, -1 } }; auto e = make(s);
        auto y = run(e, (int)(0.6 * sr), [&](int o) { if (o == 0) e.noteOn(60, 0.9); });
        auto level = [&](double f) { double re = 0, im = 0; for (int i = 4800; i < 28800; i++) { re += y[(size_t)i] * std::cos(2 * kPi * f * i / sr); im += y[(size_t)i] * std::sin(2 * kPi * f * i / sr); } return 2 * std::sqrt(re * re + im * im) / 24000; };
        expect(level(261.6) > 0.3 && level(130.8) > 0.3 && e.activeVoices() == 2, "a section plays each player at its octave");
    }
    {   // a fall bends the note down as it ends
        BrassSettings s; s.fall = 1.0; s.releaseMs = 1500; auto e = make(s);
        auto y = run(e, (int)(1.6 * sr), [&](int o) { if (o == 0) e.noteOn(72, 0.9); if (o == (int)(0.6 * sr)) e.noteOff(72); });
        const double a = zcHz(y, (int)(0.2 * sr), (int)(0.55 * sr)), b = zcHz(y, (int)(0.78 * sr), (int)(0.86 * sr));
        expect(b > a * 0.3 && b < a * 0.85, "fall drops the pitch on release (" + std::to_string(a) + " -> " + std::to_string(b) + " Hz)");
    }
}

// Guitar shapes for LGN Progression: playable, right bass, the chord's colour tones present
static void testGuitarChords() {
    using namespace lgn::theory;
    std::printf("Guitar chords\n");
    int bad = 0, total = 0, maxSpan = 0; std::string example;
    const Q qs[] = { Q::Maj, Q::Min, Q::Dom7, Q::Maj7, Q::Min7, Q::HalfDim, Q::Dim7, Q::Sus4, Q::Min6 };
    for (int root = 0; root < 12; root++) for (Q q : qs) for (int inv = 0; inv < 2; inv++) for (int pos = 0; pos < 3; pos++) {
        Chord c{ root, q, Ext::None, inv };
        const auto sh = guitarShape(c, (GuitarPosition)pos);
        total++;
        const auto pcs = pitchClasses(c);
        bool ok = sh.valid();
        const auto notes = sh.notes();
        if (ok && pcOf(notes.front()) != bassPc(c)) ok = false;
        for (int n : notes) if (std::find(pcs.begin(), pcs.end(), pcOf(n)) == pcs.end()) ok = false;
        // the third and the seventh are there
        for (int i : intervals(c)) if (i == 3 || i == 4 || i == 10 || i == 11) { bool have = false; for (int n : notes) have |= pcOf(n) == pcOf(root + i); ok &= have; }
        int lo = 99, hi = 0; for (int f : sh.fret) if (f > 0) { lo = std::min(lo, f); hi = std::max(hi, f); }
        if (hi > 0) maxSpan = std::max(maxSpan, hi - lo);
        if (!ok) { bad++; if (example.empty()) example = std::to_string(root) + "/" + std::to_string((int)q) + " " + sh.text(); }
    }
    expect(bad == 0 && maxSpan <= 3, "every chord gets a playable shape (" + std::to_string(total) + " tried, " + std::to_string(bad) + " bad " + example + ", widest stretch " + std::to_string(maxSpan) + " frets)");
    const auto C = guitarShape({ 0, Q::Maj }, GuitarPosition::Open), G = guitarShape({ 7, Q::Maj }, GuitarPosition::Open), Am = guitarShape({ 9, Q::Min }, GuitarPosition::Open), D = guitarShape({ 2, Q::Maj }, GuitarPosition::Open);
    expect(C.text() == "x32010" && Am.text() == "x02210" && D.text() == "xx0232", "open position finds the classic shapes (C " + C.text() + ", G " + G.text() + ", Am " + Am.text() + ", D " + D.text() + ")");
    std::vector<Slot> sl = { { { 9, Q::Min7 }, 4 }, { { 2, Q::Min7 }, 4 }, { { 7, Q::Dom7 }, 4 }, { { 0, Q::Maj7 }, 4 } };
    const auto shapes = guitarShapes(sl, GuitarPosition::Middle);
    bool fromShape = true; int notes = 0;
    for (int pat = 0; pat < (int)GuitarPattern::count; pat++) {
        GuitarStyle st; st.pattern = (GuitarPattern)pat;
        const auto n = guitarNotes(sl, shapes, st);
        notes += (int)n.size();
        for (auto& x : n) { const int slot = std::min(3, (int)((x.start + 0.6) / 4)); const auto v = shapes[(size_t)slot].notes(); const int prevSlot = std::max(0, slot - 1); const auto pv = shapes[(size_t)prevSlot].notes();
            fromShape &= std::find(v.begin(), v.end(), x.pitch) != v.end() || std::find(pv.begin(), pv.end(), x.pitch) != pv.end(); }
    }
    expect(fromShape && notes > 100, "every pattern plays the shape's strings (" + std::to_string(notes) + " notes)");
}

static void testPixel() {
    std::printf("Pixel\n");
    const double sr = 48000;
    auto render = [&](PixelDsp& d, int n, std::vector<float>& L, std::vector<float>& R) {
        const size_t o = L.size(); L.resize(o + (size_t)n); R.resize(o + (size_t)n);
        for (int k = 0; k < n; k += 256) d.process(L.data() + o + k, R.data() + o + k, std::min(256, n - k));
    };
    auto plain = [] { PixelParams p; p.console = 0; p.limiter = false; p.steps = false; p.att = 0.001; p.sus = 1; return p; };
    {   // pitch
        PixelDsp d; auto p = plain(); p.a.wave = px::triangle; d.set(p); d.prepare(sr); d.setTransport(0, 120, false);
        std::vector<float> L, R; d.noteOn(69, 1); render(d, 48000, L, R);
        const double hz = dominantHz(L, 8000, 32768, sr);
        expect(std::abs(hz - 440) < 1.0, "A4 plays 440 Hz (got " + std::to_string(hz) + ")");
    }
    {   // band-limited: a thin pulse high up keeps its energy on the harmonics
        PixelDsp d; auto p = plain(); p.a.wave = px::pulse12; d.set(p); d.prepare(sr); d.setTransport(0, 120, false);
        std::vector<float> L, R; d.noteOn(100, 1); render(d, 40000, L, R);
        const int n = 1 << 15; Fft f(15); std::vector<std::complex<double>> b((size_t)n);
        for (int i = 0; i < n; i++) b[(size_t)i] = { L[(size_t)(6000 + i)] * (0.5 - 0.5 * std::cos(2 * kPi * i / n)), 0.0 };
        f.transform(b.data(), false);
        const double f0 = px::mtof(100); double harm = 0, other = 0;
        for (int k = 1; k < n / 2; k++) {
            const double hz = k * sr / n, e = std::norm(b[(size_t)k]);
            const double h = hz / f0; const bool onHarm = std::abs(h - std::round(h)) * f0 < 25;
            (onHarm ? harm : other) += e;
        }
        const double db = 10 * std::log10(other / harm);
        expect(db < -30, "Pulse 12 at 2.6 kHz: aliasing " + std::to_string(db) + " dB below the harmonics");
    }
    {   // chord lock
        PixelDsp d; auto p = plain();
        p.chord = 2; d.set(p); auto v = d.expand(60);
        expect(v == std::vector<int>({ 60, 63, 67 }), "Chord Lock Minor on C: C Eb G");
        p.chord = 12; p.key = 0; p.scale = 0; d.set(p);
        expect(d.expand(62) == std::vector<int>({ 62, 65, 69 }) && d.expand(61) == std::vector<int>({ 60, 64, 67 }), "Key Triads in C major: D gives D F A, C# snaps to C E G");
        p.chord = 13; p.key = 9; p.scale = 1; d.set(p);
        expect(d.expand(57) == std::vector<int>({ 57, 60, 64, 67 }) && d.expand(62) == std::vector<int>({ 62, 65, 69, 72 }), "Key 7ths in A minor: Am7 on A, Dm7 on D");
        p.chord = 1; p.voicing = 2; d.set(p);
        expect(d.expand(60) == std::vector<int>({ 48, 60, 64, 67 }), "Wide voicing adds the root an octave down");
    }
    {   // chip arp: the Octave arpeggio flips the pitch every frame
        PixelDsp d; auto p = plain(); p.a.wave = px::triangle; p.chipArp = 1; p.chipArpSpeed = 1; p.tick = 0; d.set(p); d.prepare(sr); d.setTransport(0, 120, false);
        std::vector<float> L, R; d.noteOn(57, 1); render(d, 48000, L, R);
        auto crossings = [&](int a, int len) { int c = 0; for (int i = a + 1; i < a + len; i++) c += (L[(size_t)i - 1] < 0) != (L[(size_t)i] < 0); return c; };
        int lo = 99, hi = 0;
        for (int t = 10; t < 30; t++) { const int c = crossings(t * 960 + 120, 720); lo = std::min(lo, c); hi = std::max(hi, c); }
        expect(lo >= 5 && lo <= 8 && hi >= 12 && hi <= 15, "Octave chip arp alternates 220/440 Hz per 50 Hz frame (crossings " + std::to_string(lo) + "/" + std::to_string(hi) + " per 15 ms)");
    }
    {   // Cascade arp: a gate past the step lets notes overlap
        for (double gate : { 0.5, 4.0 }) {
            PixelDsp d; auto p = plain(); p.arp = 1; p.arpDiv = 3; p.arpGate = gate; p.rel = 0.3; d.set(p); d.prepare(sr); d.setTransport(0, 120, false);
            d.noteOn(60, 1); d.noteOn(64, 1); d.noteOn(67, 1);
            std::vector<float> L, R; int most = 0; std::set<int> heard;
            for (int b = 0; b < 200; b++) { render(d, 480, L, R); const auto w = d.view(); most = std::max(most, w.count); for (int k = 0; k < w.count; k++) heard.insert(w.notes[k]); }
            if (gate < 1) expect(most == 1 && heard == std::set<int>({ 60, 64, 67 }), "arp up plays C E G one at a time");
            else expect(most >= 4, "Cascade gate 400%: " + std::to_string(most) + " arp notes ring together");
        }
    }
    {   // mono legato glides from key to key on one voice
        PixelDsp d; auto p = plain(); p.a.wave = px::triangle; p.mode = 2; p.glide = 0.08; d.set(p); d.prepare(sr); d.setTransport(0, 120, false);
        std::vector<float> L, R; d.noteOn(57, 1); render(d, 12000, L, R); d.noteOn(69, 1); render(d, 40000, L, R);
        const auto w = d.view(); const double hz = dominantHz(L, 20000, 32000, sr);
        expect(w.count == 1 && std::abs(hz - 440) < 2, "legato: one voice, glided to the new key (" + std::to_string(hz) + " Hz)");
        d.noteOff(69); render(d, 30000, L, R); const double back = dominantHz(L, (int)L.size() - 24000, 24000, sr);
        expect(std::abs(back - 220) < 2, "letting go returns to the held key (" + std::to_string(back) + " Hz)");
    }
    {   // anything goes: every wave, console and crush stays finite and bounded
        std::mt19937 g(7); std::uniform_real_distribution<double> u(0, 1); bool ok = true; float worst = 0;
        for (int run = 0; run < 40; run++) {
            PixelDsp d; PixelParams p;
            p.a.wave = (int)(u(g) * px::waveCount) % px::waveCount; p.b.wave = (int)(u(g) * px::waveCount) % px::waveCount; p.b.level = u(g); p.a.duty = (int)(u(g) * 5) % 5;
            p.a.octave = (int)(u(g) * 5) - 2; p.chipArp = (int)(u(g) * px::kChipArps) % px::kChipArps; p.sweep = u(g) * 96 - 48; p.vibDepth = u(g);
            p.mode = (int)(u(g) * 3) % 3; p.glide = u(g) * 0.5; p.chord = (int)(u(g) * px::kChords) % px::kChords; p.arp = (int)(u(g) * 6) % 6; p.arpGate = u(g) * 8;
            p.console = (int)(u(g) * 5) % 5; p.bits = 1 + u(g) * 15; p.rateHz = 1000 + u(g) * 47000; p.fType = (int)(u(g) * 4) % 4; p.res = u(g); p.cutoff = 20 + u(g) * 19000; p.drive = u(g);
            p.twin = u(g); p.echoMix = u(g); p.echoFb = u(g); p.verbMix = u(g); p.echoCrush = u(g) > 0.5; p.pingPong = u(g) > 0.5;
            d.set(p); d.prepare(run % 2 ? 44100 : 96000); d.setTransport(run * 1.0, 80 + run * 3, run % 3 == 0);
            std::vector<float> L, R;
            for (int k = 0; k < 30; k++) {
                if (k % 4 == 0) d.noteOn(30 + (int)(u(g) * 80), u(g)); if (k % 5 == 2) d.noteOff(30 + (int)(u(g) * 80));
                if (k == 12) d.pitchBend(u(g) * 2 - 1); if (k == 20) d.allNotesOff();
                render(d, 1 + (int)(u(g) * 2000), L, R);
            }
            for (float x : L) { if (!std::isfinite(x)) ok = false; worst = std::max(worst, std::abs(x)); }
        }
        expect(ok && worst < 1.01f, "fuzzed settings stay finite and under the ceiling (peak " + std::to_string(worst) + ")");
    }
}


static void testGagaku() {
    std::printf("Gagaku\n");
    using namespace gk;
    expect(noteFromName("A4") == 69 && noteFromName("C#6") == 85 && noteFromName("sho_E5_rr2") == 76 && noteFromName("Db3") == 49, "note names in file names");
    expect(noteFromName("069") == 69 && noteFromName("take") == -1 && noteFromName("Bamboo 12") == -1, "bare MIDI numbers, nothing in plain words");
    expect(tagNumber("sho_A4_rr3", "rr") == 3 && tagNumber("A4_v2", "v") == 2 && tagNumber("A4", "rr") == 0, "take and layer tags");
    expect(breathTag("A4_in") == 2 && breathTag("A4 out") == 1 && breathTag("Ainsley A4") == 0, "breath tags");
    {   // every chord is made of sounding pipes; the shō has 15 pitches
        bool ok = true; int sounding = 0;
        for (auto& c : chords()) for (int m : c.midi) ok = ok && pipeForMidi(m) >= 0;
        for (auto& p : pipes()) sounding += p.midi >= 0;
        expect(ok && sounding == 15 && chords()[0].midi[0] == 69 && chords()[1].midi[0] == 71 && chords()[2].midi[0] == 73, "aitake use real pipes; kotsu on A, ichi on B, ku on C#");
        expect(nearestPipe(70) >= 0 && pipes()[(size_t)nearestPipe(70)].midi == 69 && pipes()[(size_t)nearestPipe(60)].midi == 69, "keys between pipes play the nearer pipe");
    }
    auto sine = [](double f, double sr, int n) { Zone z; z.rate = sr; z.l.resize((size_t)n); for (int i = 0; i < n; i++) z.l[(size_t)i] = 0.5f * (float)std::sin(2 * 3.141592653589793 * f * i / sr); return z; };
    {   // reach: a recording plays at most 2 semitones from its pitch
        Bank b; auto a = sine(430, 48000, 4800); a.root = 69; b.zones.push_back(a); auto e = a; e.root = 76; b.zones.push_back(e);
        auto wide = a; wide.root = 88; wide.lo = 40; wide.hi = 120; b.zones.push_back(wide);
        b.finish();
        expect(b.find(69, 100, 1) && b.find(71, 100, 1) && b.find(71, 100, 1)->root == 69, "a recording covers its neighbours");
        expect(!b.find(72, 100, 1) && !b.find(73, 100, 1) && b.find(74, 100, 1)->root == 76, "no recording is pitched more than 2 semitones");
        expect(b.zones[2].lo == 86 && b.zones[2].hi == 90, "an instrument file's wide key range is held to 2 semitones");
    }
    {   // takes rotate; velocity layers pick by velocity
        Bank b; auto a = sine(430, 48000, 480); a.root = 69; a.rr = 1; b.zones.push_back(a); a.rr = 2; b.zones.push_back(a);
        auto loud = a; loud.rr = 0; loud.loVel = 100; loud.hiVel = 127; b.zones.push_back(loud);
        b.zones[0].hiVel = b.zones[1].hiVel = 99; b.finish();
        const Zone* x = b.find(69, 60, 1); const Zone* y = b.find(69, 60, 1);
        expect(x && y && x != y && b.find(69, 120, 1) == &b.zones[2], "round robin and velocity layers");
    }
    auto period = [](const std::vector<float>& s, int from) -> double {   // autocorrelation peak, in samples
        std::vector<double> ac(400, 0.0); double top = 0;
        for (int lag = 60; lag < 400; lag++) { for (int i = from; i < from + 4800; i++) ac[(size_t)lag] += (double)s[(size_t)i] * s[(size_t)i + (size_t)lag]; top = std::max(top, ac[(size_t)lag]); }
        for (int lag = 61; lag < 399; lag++) if (ac[(size_t)lag] > 0.9 * top && ac[(size_t)lag] >= ac[(size_t)lag - 1] && ac[(size_t)lag] >= ac[(size_t)lag + 1]) return (double)lag;
        return 1.0;
    };
    {   // the modeled reed: A4 at gagaku pitch, speaks, and stops after release
        Sho s; s.prepare(48000); s.pipeOn(pipeForMidi(69), 1.0f);
        std::vector<float> L(48000), R(48000); s.render(L.data(), R.data(), 24000);
        const int per = period(L, 12000);
        expect(std::abs(48000.0 / per - 430.0) < 6, "modeled kotsu pipe sounds at 430 Hz (" + std::to_string(48000.0 / per) + ")");
        double rms = 0; for (int i = 12000; i < 24000; i++) rms += L[(size_t)i] * L[(size_t)i]; rms = std::sqrt(rms / 12000);
        s.pipeOff(pipeForMidi(69)); std::fill(L.begin(), L.end(), 0.0f); std::fill(R.begin(), R.end(), 0.0f); s.render(L.data(), R.data(), 48000);
        double tail = 0; for (int i = 36000; i < 48000; i++) tail = std::max(tail, (double)std::abs(L[(size_t)i]));
        expect(rms > 0.01 && rms < 0.3 && tail < 1e-4, "reed level sensible and silent after release");
    }
    {   // a recording at A4 plays B4 two semitones up; with recordings the model stays quiet
        auto bank = std::make_shared<Bank>(); auto a = sine(430, 48000, 96000); a.root = 69; bank->zones.push_back(a); bank->finish();
        Sho s; s.prepare(48000); s.bank = bank; s.pipeOn(pipeForMidi(71), 1.0f);
        std::vector<float> L(30000), R(30000); s.render(L.data(), R.data(), 24000);
        const double f = 48000.0 / period(L, 6000);
        expect(std::abs(f - 430.0 * std::pow(2.0, 2 / 12.0)) < 6, "recording pitched two semitones (" + std::to_string(f) + " Hz)");
    }
    {   // breath turns each time the shō is lifted
        Sho s; s.prepare(48000); s.chordOn(0, 1); const int a = s.breathNow(); s.chordOff(0); s.chordOn(1, 1); const int b = s.breathNow();
        s.chordOn(2, 1); const int c = s.breathNow();   // moving between chords without lifting keeps the breath
        expect(a != b && b == c, "breath turns between lifts, not between joined chords");
        expect(__builtin_popcount(s.heldMask.load()) == (int)chords()[2].midi.size(), "chord change leaves exactly the new chord's pipes");
    }
    {   // a chord rolls in lowest pipe first, like a player's fingers
        Sho s; s.prepare(48000); s.set.roll = 1; s.chordOn(1, 1.0f);   // ichi: B4 D5 E5 A5 B5 E6
        std::vector<float> L(2400), R(2400); s.render(L.data(), R.data(), 2400);   // first 50 ms
        auto band = [&](double hz) { double c = 0, q = 0; for (int i = 600; i < 2400; i++) { c += L[(size_t)i] * std::cos(2 * 3.14159265 * hz * i / 48000); q += L[(size_t)i] * std::sin(2 * 3.14159265 * hz * i / 48000); } return std::sqrt(c * c + q * q); };
        const double b4 = 430.0 * std::pow(2.0, (200 + 3.91) / 1200.0), e6 = 430.0 * std::pow(2.0, (1900 + 1.96) / 1200.0);
        // B4's second harmonic is there; E6 (the top pipe, 4th harmonic of nothing below it in this window) isn't yet
        expect(band(2 * b4) > 5 * band(2 * e6), "a chord rolls in from its lowest pipe");
    }
    {   // pure (Pythagorean) tuning: B4 to D5 is the narrow 32:27 third, not equal temperament's
        const double ratio = std::pow(2.0, (3 * 100 + pythagoreanCents(74) - pythagoreanCents(71)) / 1200.0);
        expect(std::abs(ratio - 32.0 / 27.0) < 1e-4, "pure tuning: B to D is 32:27");
        expect(std::abs(pythagoreanCents(76) - 1.955f) < 0.01f && pythagoreanCents(69) == 0, "pure tuning: E is a pure fifth above A");
    }
    // ---- the flutes
    auto toneAt = [](const std::vector<float>& x, int from, int len, double hz) {   // amplitude of one frequency
        double c = 0, q = 0; for (int i = from; i < from + len; i++) { c += x[(size_t)i] * std::cos(2 * 3.14159265 * hz * i / 48000); q += x[(size_t)i] * std::sin(2 * 3.14159265 * hz * i / 48000); }
        return 2 * std::sqrt(c * c + q * q) / len;
    };
    auto pitchOf = [&](const std::vector<float>& x, int from, int len, double guess) {   // finest peak within +-60 cents
        double best = 0, bh = guess;
        for (int c = -60; c <= 60; c++) { const double hz = guess * std::pow(2.0, c / 1200.0); const double a = toneAt(x, from, len, hz); if (a > best) { best = a; bh = hz; } }
        return bh;
    };
    {   // a held ryūteki A6 sounds at gagaku pitch, as pure as the measured high register, and stops cleanly
        Flute f; f.prepare(48000, ryuteki()); f.set.wander = 0; f.noteOn(93, 0.8f);
        std::vector<float> L(96000), R(96000); f.render(L.data(), R.data(), 48000);
        const double hz = 430.0 * 4, got = pitchOf(L, 24000, 19200, hz);
        expect(std::abs(1200 * std::log2(got / hz)) < 6, "ryuteki A6 at 1720 Hz (" + std::to_string(got) + ")");
        const double h2 = 20 * std::log10(toneAt(L, 24000, 19200, 2 * got) / toneAt(L, 24000, 19200, got));
        expect(h2 < -20 && h2 > -36, "ryuteki high register: 2nd harmonic far under the fundamental (" + std::to_string(h2) + " dB)");
        f.noteOff(93); std::fill(L.begin(), L.end(), 0.0f); f.render(L.data(), R.data(), 48000);
        double tail = 0; for (int i = 30000; i < 48000; i++) tail = std::max(tail, (double)std::abs(L[(size_t)i]));
        expect(tail < 1e-4 && !f.busy(), "ryuteki silent after release");
    }
    {   // overlapping keys slide to the new note without starting over; letting go returns to the held one
        Flute f; f.prepare(48000, komabue()); f.set.wander = 0; f.set.glide = 0.1f; f.noteOn(88, 0.8f);
        std::vector<float> L(48000), R(48000); f.render(L.data(), R.data(), 24000);
        double before = 0; for (int i = 20000; i < 24000; i++) before = std::max(before, (double)std::abs(L[(size_t)i]));
        f.noteOn(91, 0.8f); std::fill(L.begin(), L.end(), 0.0f); f.render(L.data(), R.data(), 24000);
        double dip = 1e9; for (int i = 0; i < 6000; i += 480) { double pk = 0; for (int j = i; j < i + 480; j++) pk = std::max(pk, (double)std::abs(L[(size_t)j])); dip = std::min(dip, pk); }
        const double g = pitchOf(L, 12000, 9600, 430.0 * std::pow(2.0, (91 - 69) / 12.0));
        expect(dip > before * 0.6 && std::abs(1200 * std::log2(g / (430.0 * std::pow(2.0, 22 / 12.0)))) < 8, "komabue slides legato to the new note, no re-attack");
        f.noteOff(91); std::fill(L.begin(), L.end(), 0.0f); f.render(L.data(), R.data(), 24000);
        expect(f.soundingNote.load() == 88 && std::abs(1200 * std::log2(pitchOf(L, 12000, 9600, 430.0 * std::pow(2.0, 19 / 12.0)) / (430.0 * std::pow(2.0, 19 / 12.0)))) < 8, "letting go slides back to the held key");
    }
    {   // the hichiriki: a double reed's full harmonic series with its strongest resonance near 3 kHz, and the
        // embai: a fresh note starts well under pitch and swoops up into it
        Flute f; f.prepare(48000, hichiriki()); f.set.wander = 0; f.noteOn(71, 0.8f);
        std::vector<float> L(96000), R(96000); f.render(L.data(), R.data(), 96000);
        const double hz = 430.0 * std::pow(2.0, 2 / 12.0);
        const double early = pitchOf(L, 1200, 2400, hz * std::pow(2.0, -150 / 1200.0)), late = pitchOf(L, 60000, 19200, hz);
        const double h1 = toneAt(L, 60000, 19200, late), h6 = toneAt(L, 60000, 19200, 6 * late), h3 = toneAt(L, 60000, 19200, 3 * late);
        expect(std::abs(1200 * std::log2(late / hz)) < 8 && 1200 * std::log2(early / hz) < -100, "hichiriki B4 swoops up from under pitch (embai) and settles (" + std::to_string(1200 * std::log2(early / hz)) + " cents at 25 ms)");
        expect(h6 > 2 * h1 && h6 > h3, "hichiriki: the 3 kHz resonance outweighs a weak fundamental");
    }
    {   // the shakuhachi: yuri vibrato eases in after the attack; the lower mode sounds faintly under an upper-register note
        Flute f; f.prepare(48000, shakuhachi()); f.set.wander = 0; f.noteOn(79, 0.8f);
        std::vector<float> L(96000), R(96000); f.render(L.data(), R.data(), 96000);
        const double hz = 430.0 * std::pow(2.0, 10 / 12.0);
        auto spread = [&](int from) { double lo = 1e9, hi = 0; for (int w = 0; w < 10; w++) { const double p = pitchOf(L, from + w * 1920, 1920, hz); lo = std::min(lo, p); hi = std::max(hi, p); } return 1200 * std::log2(hi / lo); };
        const double early = spread(4800), late = spread(60000);
        const double sub = 20 * std::log10(toneAt(L, 60000, 19200, hz / 2) / toneAt(L, 60000, 19200, hz));
        expect(late > early + 4 && late > 8, "shakuhachi yuri eases in (" + std::to_string(early) + " -> " + std::to_string(late) + " cents)");
        expect(sub < -35 && sub > -55, "shakuhachi: the lower mode an octave under, faint (" + std::to_string(sub) + " dB)");
    }
    {   // koto: a plucked D4 sounds at pitch, its low partials outlast its high ones, and the pitch wheel presses it up
        Pluck k; k.prepare(48000, koto()); k.set.ring = 1; k.noteOn(62, 0.75f);
        std::vector<float> L(96000), R(96000); k.render(L.data(), R.data(), 96000);
        const double hz = 430.0 * std::pow(2.0, -7 / 12.0), got = pitchOf(L, 4800, 9600, hz);
        expect(std::abs(1200 * std::log2(got / hz)) < 5, "koto D4 at gagaku pitch (" + std::to_string(got) + " Hz)");
        const double h1a = toneAt(L, 2400, 4800, got), h1b = toneAt(L, 72000, 4800, got);
        const double h8a = toneAt(L, 2400, 4800, 8 * got * std::pow(2.0, 4.4 / 1200)), h8b = toneAt(L, 40000, 4800, 8 * got * std::pow(2.0, 4.4 / 1200));
        const double d1 = 20 * std::log10(h1b / h1a) / 1.45, d8 = 20 * std::log10(h8b / h8a) / 0.78;
        expect(d1 > -27 && d1 < -8 && d8 < -40 && d8 < d1 - 20, "koto partials die at their measured rates (h1 " + std::to_string(d1) + ", h8 " + std::to_string(d8) + " dB/s)");
        const double h2 = 20 * std::log10(toneAt(L, 2400, 2400, 2 * got) / toneAt(L, 2400, 2400, got));
        expect(std::abs(h2 - 1.6) < 3, "koto 2nd partial starts about level with the fundamental (" + std::to_string(h2) + " dB)");
    }
    {   // re-plucking a ringing string stops its old vibration; the pitch wheel bends a ringing string up
        Pluck k; k.prepare(48000, koto()); k.set.ring = 1; k.noteOn(67, 0.75f);
        std::vector<float> L(48000), R(48000); k.render(L.data(), R.data(), 24000);
        k.noteOn(67, 0.75f); k.render(L.data(), R.data(), 4800);
        int voices = 0; const uint32_t lo = k.ringingLo.load(); for (int b = 0; b < 32; b++) voices += lo >> b & 1;
        k.set.bend = 2.0f; std::fill(L.begin(), L.end(), 0.0f); k.render(L.data(), R.data(), 24000);
        const double want = 430.0 * std::pow(2.0, (69 - 69) / 12.0), got = pitchOf(L, 9600, 9600, want);
        expect(voices == 1 && std::abs(1200 * std::log2(got / want)) < 8, "re-pluck replaces the string; the wheel presses G4 up to A4 (" + std::to_string(got) + " Hz)");
    }
    {   // gakusō: silk strings die faster than the koto's at the same pitch, and its pick is quieter
        auto decayAt = [&](const PluckSpec& sp) {
            Pluck k; k.prepare(48000, sp); k.set.ring = 1; k.noteOn(71, 0.75f);
            std::vector<float> L(96000), R(96000); k.render(L.data(), R.data(), 96000);
            const double hz = 430.0 * std::pow(2.0, 2 / 12.0);
            return 20 * std::log10(toneAt(L, 62400, 4800, hz) / toneAt(L, 14400, 4800, hz));
        };
        const double g = decayAt(gakuso()), k = decayAt(koto());
        expect(g < k - 8 && gakuso().clickDb < koto().clickDb, "gakuso B4 dies faster than the koto's (" + std::to_string(g) + " vs " + std::to_string(k) + " dB over 1 s)");
    }
    {   // biwa and shamisen: a weak fundamental under strong upper partials, as measured; both sound at pitch
        auto rel = [&](const PluckSpec& sp, int midi, int k) {
            Pluck p; p.prepare(48000, sp); p.set.ring = 1; p.noteOn(midi, 0.75f);
            std::vector<float> L(48000), R(48000); p.render(L.data(), R.data(), 48000);
            const double hz = 430.0 * std::pow(2.0, (midi - 69) / 12.0), got = pitchOf(L, 2400, 9600, hz);
            const double s = sp.stretchCents[k - 1] - sp.stretchCents[0];
            return std::make_pair(1200 * std::log2(got / hz), 20 * std::log10(toneAt(L, 2400, 4800, k * got * std::pow(2.0, s / 1200)) / toneAt(L, 2400, 4800, got)));
        };
        const auto b = rel(biwa(), 52, 4), s = rel(shamisen(), 60, 2);
        expect(std::abs(b.first) < 8 && b.second > 2, "biwa E3: 4th partial above the fundamental (" + std::to_string(b.second) + " dB)");
        expect(std::abs(s.first) < 8 && s.second > 6, "shamisen C4: 2nd partial well above the fundamental (" + std::to_string(s.second) + " dB)");
    }
    {   // court drums: the big drum's head modes slide down after a hard stroke and the 70 Hz body tone outlasts them;
        // the kakko is over in ~30 ms; the shōko rings at its measured 2.5 kHz; a held katarai roll accelerates
        Drums d; d.prepare(48000, courtKit()); d.noteOn(36, 1.0f);
        std::vector<float> L(96000), R(96000); d.render(L.data(), R.data(), 96000);
        const double early = pitchOf(L, 1200, 4800, 263 * 1.04), late = pitchOf(L, 14400, 9600, 263);
        const double low = toneAt(L, 48000, 9600, 70) / toneAt(L, 2400, 4800, 70), mid = toneAt(L, 48000, 9600, 263) / toneAt(L, 2400, 4800, 263);
        expect(1200 * std::log2(early / late) > 20 && 20 * std::log10(low) > 20 * std::log10(mid) + 20, "tsuridaiko: modes slide down (" + std::to_string(1200 * std::log2(early / late)) + " cents) and the body tone outlasts them");
        Drums k; k.prepare(48000, courtKit()); k.noteOn(38, 1.0f); std::fill(L.begin(), L.end(), 0.0f); std::fill(R.begin(), R.end(), 0.0f); k.render(L.data(), R.data(), 9600);
        double e1 = 0, e2 = 0; for (int i = 0; i < 1440; i++) e1 += L[(size_t)i] * L[(size_t)i]; for (int i = 2400; i < 9600; i++) e2 += L[(size_t)i] * L[(size_t)i];
        expect(10 * std::log10(e2 / e1 + 1e-12) < -30, "kakko stroke is over within ~30 ms");
        Drums s; s.prepare(48000, courtKit()); s.noteOn(41, 1.0f); std::fill(L.begin(), L.end(), 0.0f); s.render(L.data(), R.data(), 24000);
        expect(toneAt(L, 2400, 4800, 2499) > 3 * toneAt(L, 2400, 4800, 2200), "shoko rings at 2.5 kHz");
        Drums r; r.prepare(48000, courtKit()); r.noteOn(39, 0.8f); std::vector<float> RL(48000 * 3), RR(48000 * 3); r.render(RL.data(), RR.data(), 48000 * 3);
        std::vector<int> on; double prev = 0; for (int i = 0; i < 48000 * 3; i += 96) { double e = 0; for (int j = i; j < i + 96; j++) e += RL[(size_t)j] * RL[(size_t)j]; if (e > 4 * prev + 1e-9 && (on.empty() || i - on.back() > 1500)) on.push_back(i); prev = e; }
        const bool accel = on.size() >= 8 && (on[2] - on[1]) > 2 * (on[on.size() - 1] - on[on.size() - 2]);
        expect(accel, "katarai roll accelerates while held (" + std::to_string(on.size()) + " strokes in 3 s)");
    }
    {   // temple bell: the Todai-ji bell still sounds 8 s after the stroke, its partials beating (uneri); the odaiko's
        // boom sits near 76 Hz
        Drums b; b.prepare(48000, templeKit()); b.noteOn(36, 1.0f);
        std::vector<float> L(48000 * 9), R(48000 * 9); b.render(L.data(), R.data(), 48000 * 9);
        const double early = toneAt(L, 24000, 48000, 128), late = toneAt(L, 48000 * 8, 24000, 128);
        // the 264 Hz partial's level around its straight-line decay: the beating shows as a swing of several dB
        std::vector<double> db; for (int w = 0; w < 14; w++) db.push_back(20 * std::log10(toneAt(L, 48000 + w * 12000, 12000, 264)));
        const double slope = (db.back() - db.front()) / 13.0; double lo = 1e9, hi = -1e9;
        for (int w = 0; w < 14; w++) { const double r = db[(size_t)w] - (db.front() + slope * w); lo = std::min(lo, r); hi = std::max(hi, r); }
        expect(late > early * 0.05 && hi - lo > 3, "bonsho rings on and its 264 Hz partial beats (" + std::to_string(hi - lo) + " dB swing around the decay)");
        Drums t; t.prepare(48000, taikoKit()); t.noteOn(36, 1.0f); std::fill(L.begin(), L.end(), 0.0f); t.render(L.data(), R.data(), 24000);
        expect(toneAt(L, 2400, 9600, 76) > 2 * toneAt(L, 2400, 9600, 150), "odaiko booms at its measured 76 Hz");
    }
    {   // keys beyond the flute's range fold in by octaves
        Flute f; f.prepare(48000, ryuteki());
        expect(f.fold(60) == 84 && f.fold(110) == 98 && f.fold(80) == 80, "keys outside the range fold in by octaves");
    }
}

int main() {
    testEq(); testComp(); testDeEss(); testSat(); testVerb(); testDelay(); testLimit(); testGravity(); testDuck(); testGuitar(); testDistance(); testEra(); testSwing(); testMood(); testFlipside(); testHaze(); testStrike(); testChop(); testClip(); testFreeze(); testSnap(); testWidth(); testMod(); testLoudness(); testMultiband(); testTheory(); testMelodyAndResonator(); testBrass(); testGuitarChords(); testPixel(); testGagaku();
    std::printf(fails ? "FAILED (%d)\n" : "ALL PASS\n", fails);
    return fails ? 1 : 0;
}
