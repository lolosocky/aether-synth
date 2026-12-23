// LGN Strike: a synthesized drum machine. Every sound is generated, nothing is sampled.
//
// Sixteen pads. Each pad runs one of 31 drum models (808 / 909 / modern / acoustic kicks, an 808 boom, four snare
// families, clap, snap, rim, clave, closed and open hats, cymbal, cowbell, analog and Simmons toms, conga,
// shaker, tambourine, FM percussion, zap and noise FX, and six "Real" models: a kick, snare, tom, hi-hat, ride and
// side stick modelled on how real drums vibrate - several inharmonic head modes struck by a felt beater or a stick,
// wires that buzz with the head, and dense clusters of ringing plate modes for the cymbals), shaped by the same set of controls: tune, decay,
// pitch sweep, tone, snap (the noise layer), colour (a model-specific control), drive and click.
// Pads can choke each other (open / closed hats), one pad can be played melodically across the keyboard,
// and Humanize varies every hit slightly. The mix then runs through a machine character
// (Analog, MPC60, SP-1200, LinnDrum, Cassette, Vinyl or a modern clipper), glue compression, a room reverb
// send and an output clipper.
#pragma once
#include "Common.h"
#include "Comp.h"
#include "Reverb.h"
#include <atomic>

namespace lgn {

enum class DrumModel { kick808, kick909, kickModern, kickAcoustic, boom808, snare808, snare909, snareModern, snareAcoustic, clap, snap, rim, clave,
                       hatClosed, hatOpen, cymbal, cowbell, tomAnalog, tomSimmons, conga, shaker, tambourine, fmPerc, zap, noiseFx,
                       kickReal, snareReal, tomReal, hatReal, rideReal, sideStick, count };

struct DrumModelInfo { const char* name; const char* family; const char* colour; double f0; };
inline const DrumModelInfo& drumModel(int m) {
    static const DrumModelInfo info[] = {
        { "Kick 808", "Kick", "Saturation", 50 },    { "Kick 909", "Kick", "Triangle", 55 },        { "Kick Modern", "Kick", "Punch", 48 },
        { "Kick Acoustic", "Kick", "Skin", 62 },     { "808 Boom", "Kick", "Harmonics", 44 },       { "Snare 808", "Snare", "Upper tone", 180 },
        { "Snare 909", "Snare", "Upper tone", 185 }, { "Snare Modern", "Snare", "Crack", 200 },      { "Snare Acoustic", "Snare", "Wires", 190 },
        { "Clap", "Clap", "Spread", 1200 },          { "Snap", "Clap", "Body", 2000 },              { "Rim", "Perc", "Wood", 1700 },
        { "Clave", "Perc", "Ring", 2500 },           { "Hat Closed", "Hat", "Noise", 205.3 },        { "Hat Open", "Hat", "Noise", 205.3 },
        { "Cymbal", "Cymbal", "Wash", 260 },         { "Cowbell", "Perc", "Detune", 540 },           { "Tom Analog", "Tom", "Noise", 110 },
        { "Tom Simmons", "Tom", "Noise", 150 },      { "Conga", "Perc", "Slap", 220 },              { "Shaker", "Perc", "Attack", 6000 },
        { "Tambourine", "Perc", "Jingle", 380 },     { "FM Perc", "Perc", "Ratio", 400 },           { "Zap", "FX", "Wave", 120 },
        { "Noise FX", "FX", "Sweep", 2000 },
        { "Kick Real", "Kick", "Skin", 56 },          { "Snare Real", "Snare", "Ring", 190 },         { "Tom Real", "Tom", "Heads", 120 },
        { "Hat Real", "Hat", "Plates", 400 },         { "Ride Real", "Cymbal", "Bell", 300 },         { "Side Stick", "Perc", "Wood", 480 } };
    return info[clampv(m, 0, (int)DrumModel::count - 1)];
}

// One pad's sound. Units: tune / pitch in semitones, times in ms, levels in dB, the rest 0..1 (pan -1..1).
struct PadParams {
    int model = 0;
    double tune = 0, decay = 400, pitch = 12, pdecay = 30, tone = 0.5, snap = 0.3, ndecay = 120, color = 0.3, drive = 0.1, click = 0.3, dust = 0;
    double level = 0, pan = 0, vel = 0.7, send = 0; int choke = 0, note = -1;   // note -1: not mapped
};

// The per-pad controls: one table drives the plugin's parameters, the sound library and the kits.
struct PadKey { const char* key; const char* name; float lo, hi, def, skewMid; const char* unit; };
inline const std::vector<PadKey>& padKeys() {
    static const std::vector<PadKey> k = {
        { "tune", "Tune", -24, 24, 0, 0, "st" },           { "decay", "Decay", 5, 5000, 400, 400, "ms" },     { "pitch", "Pitch Sweep", 0, 48, 12, 0, "st" },
        { "pdecay", "Sweep Time", 1, 1000, 30, 60, "ms" }, { "tone", "Tone", 0, 100, 50, 0, "%" },            { "snap", "Snap", 0, 100, 30, 0, "%" },
        { "ndecay", "Snap Decay", 5, 2000, 120, 200, "ms" }, { "color", "Colour", 0, 100, 30, 0, "%" },       { "drive", "Drive", 0, 100, 10, 0, "%" },
        { "click", "Click", 0, 100, 30, 0, "%" },          { "dust", "Dust", 0, 100, 0, 0, "%" },             { "level", "Level", -36, 6, 0, 0, "dB" },          { "pan", "Pan", -100, 100, 0, 0, "%" },
        { "vel", "Velocity", 0, 100, 70, 0, "%" },         { "send", "Reverb Send", 0, 100, 0, 0, "%" } };
    return k;
}
// convert table units (percent where the unit is %) to PadParams
inline void padSet(PadParams& p, const std::string& key, double v) {
    if (key == "model") p.model = (int)std::lround(v);
    else if (key == "tune") p.tune = v; else if (key == "decay") p.decay = v; else if (key == "pitch") p.pitch = v; else if (key == "pdecay") p.pdecay = v;
    else if (key == "tone") p.tone = v / 100; else if (key == "snap") p.snap = v / 100; else if (key == "ndecay") p.ndecay = v; else if (key == "color") p.color = v / 100;
    else if (key == "drive") p.drive = v / 100; else if (key == "click") p.click = v / 100; else if (key == "dust") p.dust = v / 100; else if (key == "level") p.level = v; else if (key == "pan") p.pan = v / 100;
    else if (key == "vel") p.vel = v / 100; else if (key == "send") p.send = v / 100; else if (key == "choke") p.choke = (int)std::lround(v); else if (key == "note") p.note = (int)std::lround(v);
}

namespace drum {
struct Rng { uint32_t s = 0x1234567u; double next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s / 4294967296.0) * 2 - 1; } };
// band-limited square (polyBLEP) for the metallic banks
struct Sq {
    double ph = 0, inc = 0;
    static double blep(double t, double dt) { if (t < dt) { t /= dt; return t + t - t * t - 1; } if (t > 1 - dt) { t = (t - 1) / dt; return t * t + t + t + 1; } return 0; }
    double next() {
        ph += inc; if (ph >= 1) ph -= 1;
        double v = ph < 0.5 ? 1.0 : -1.0;
        v += blep(ph, inc); double t2 = ph + 0.5; if (t2 >= 1) t2 -= 1; v -= blep(t2, inc);
        return v;
    }
};
// a bank of two-pole resonators: the modes of a drum head, a shell or a cymbal plate. Each mode rings at its own frequency
// and decay; the bank can be retuned as a whole (the head's pitch drops as it settles) without restarting the modes.
struct Modal {
    static constexpr int kMax = 32;
    int count = 0; double sr = 48000;
    double f[kMax] = {}, g[kMax] = {}, r[kMax] = {}, a1[kMax] = {}, a2[kMax] = {}, b[kMax] = {}, y1[kMax] = {}, y2[kMax] = {};
    void clear(double rate) { count = 0; sr = rate; }
    void add(double hz, double gain, double t60s) {
        if (count >= kMax || gain <= 0) return;
        const int i = count++;
        f[i] = hz; g[i] = gain; r[i] = std::exp(-6.907755 / std::max(1.0, t60s * sr)); y1[i] = y2[i] = 0; tune(i, 1.0);
    }
    void tune(int i, double mul) {
        const double hz = f[i] * mul;
        if (hz >= sr * 0.45 || hz < 10) { a1[i] = a2[i] = b[i] = 0; return; }
        const double w = 2 * 3.14159265358979323846 * hz / sr;
        a1[i] = 2 * r[i] * std::cos(w); a2[i] = r[i] * r[i]; b[i] = std::sin(w) * g[i];   // sin(w): an impulse rings at unit amplitude
    }
    void retune(double mul) { for (int i = 0; i < count; i++) tune(i, mul); }
    double process(double x) {
        double s = 0;
        for (int i = 0; i < count; i++) { const double y = b[i] * x + a1[i] * y1[i] - a2[i] * y2[i]; y2[i] = y1[i]; y1[i] = y; s += y; }
        return s;
    }
};
// a repeatable scatter in -1..1 (the same partials every hit, like a sample of one real cymbal)
inline double scatter(int i, int salt) { uint32_t h = (uint32_t)i * 374761393u + (uint32_t)salt * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; return (h / 4294967296.0) * 2 - 1; }
// exponential decay: reaches -60 dB after `ms`
inline double decayCoef(double ms, double sr) { return std::exp(-6.907755 / std::max(1.0, ms * 0.001 * sr)); }
} // namespace drum

// ---------------------------------------------------------------- one drum hit
class DrumVoice {
public:
    bool active() const { return on; }
    void start(const PadParams& pp, double sampleRate, double velocity, double tuneOffset, drum::Rng& r) {
        p = pp; sr = sampleRate; on = true; t = 0; n = 0; fade = 1; fadeStep = 0; rng.s = (uint32_t)(r.next() * 2147483647.0) * 2654435761u + 0x9E3779B9u; if (rng.s == 0) rng.s = 1;
        const double vs = clampv(p.vel, 0.0, 1.0);
        gain = dbToGain(p.level) * (1 - vs * (1 - clampv(velocity, 0.0, 1.0)));
        bright = 1 + vs * (velocity - 0.8) * 0.3;   // harder hits are a little brighter
        const auto& m = drumModel(p.model);
        f = m.f0 * std::exp2((p.tune + tuneOffset) / 12.0);
        ph1 = ph2 = 0; ampE = 1; noiseE = 1; pitchE = 1; clickE = 1; tail = 0; burst = 0;
        aC = drum::decayCoef(p.decay, sr); nC = drum::decayCoef(p.ndecay, sr); pC = std::exp(-1.0 / std::max(1.0, p.pdecay * 0.001 * sr));
        cC = drum::decayCoef(1.5 + 6 * (1 - p.click), sr);
        pitchMul = std::exp2(p.pitch / 12.0) - 1;
        driveG = 1 + p.drive * 9; driveN = 1.0 / std::tanh(driveG);
        for (auto& s : flt) s.reset();
        flt[2].set(Svf::highpass, sr, std::min(sr * 0.45, 4000.0), 0.7);   // transients and extra noise
        setupModel();
        setupDust();
    }
    void release(double ms) { if (on) fadeStep = 1.0 / std::max(1.0, ms * 0.001 * sr); }   // a choke or a retrigger: fade out fast
    double next() {
        if (!on) return 0;
        double x = render();
        // drive (every model)
        if (p.drive > 0.001) x = std::tanh(x * driveG) * driveN;
        if (dustOn) x = dusty(x);
        // 0.15 ms declick at the start
        const double atk = n < atkN ? (double)n / atkN : 1.0;
        x *= gain * atk * fade;
        if (fadeStep > 0) { fade -= fadeStep; if (fade <= 0) { on = false; return 0; } }
        t += 1.0 / sr; n++;
        if (n > minLen && ampE < 1e-4 && noiseE < 1e-4 && tail < 1e-4) on = false;
        return x;
    }
    double pan() const { return p.pan; }
    double send() const { return p.send; }

private:
    double sine(double& ph, double fr) { ph += fr / sr; if (ph >= 1) ph -= 1; return std::sin(2 * kPi * ph); }
    double tri(double& ph, double fr) { ph += fr / sr; if (ph >= 1) ph -= 1; return 1 - 4 * std::abs(ph - 0.5); }
    double white() { return rng.next(); }
    void setupModel() {
        atkN = std::max(1, (int)(0.00015 * sr)); minLen = (int)(0.005 * sr);
        const auto M = (DrumModel)p.model;
        const double toneHz = 200 * std::pow(80.0, clampv(p.tone * bright, 0.0, 1.0));   // 200 Hz .. 16 kHz
        switch (M) {
            case DrumModel::kick808: case DrumModel::kick909: case DrumModel::kickModern: case DrumModel::boom808:
                flt[0].set(Svf::lowpass, sr, std::min(sr * 0.45, toneHz * 0.6 + 400), 0.7);    // click / noise colour
                flt[1].set(Svf::highpass, sr, 900, 0.7);
                break;
            case DrumModel::kickAcoustic:
                flt[0].set(Svf::bandpass, sr, std::min(sr * 0.45, 1500 + toneHz * 0.3), 1.2);   // beater
                flt[1].set(Svf::lowpass, sr, std::min(sr * 0.45, toneHz + 200), 0.7);
                break;
            case DrumModel::snare808: flt[0].set(Svf::highpass, sr, std::min(sr * 0.45, 600 + toneHz * 0.4), 0.7); break;
            case DrumModel::snare909: flt[0].set(Svf::lowpass, sr, std::min(sr * 0.45, 3000 + toneHz * 0.7), 0.7); flt[1].set(Svf::highpass, sr, 450, 0.7); break;
            case DrumModel::snareModern: flt[0].set(Svf::highpass, sr, std::min(sr * 0.45, 1200 + toneHz * 0.3), 0.7); flt[1].set(Svf::bell, sr, 5000, 0.8, 4); break;
            case DrumModel::snareAcoustic: flt[0].set(Svf::bandpass, sr, std::min(sr * 0.45, 2500 + toneHz * 0.3), 0.8); flt[1].set(Svf::highpass, sr, 300, 0.7); break;
            case DrumModel::clap: flt[0].set(Svf::bandpass, sr, std::min(sr * 0.45, 600 + toneHz * 0.25), 1.6); flt[1].set(Svf::highpass, sr, 350, 0.7); break;
            case DrumModel::snap: flt[0].set(Svf::bandpass, sr, std::min(sr * 0.45, 1200 + toneHz * 0.3), 2.5); break;
            case DrumModel::rim: flt[0].set(Svf::highpass, sr, 300, 0.7); break;
            case DrumModel::clave: flt[0].set(Svf::bandpass, sr, std::min(sr * 0.45, f), 18); break;
            case DrumModel::hatClosed: case DrumModel::hatOpen:
                flt[0].set(Svf::bandpass, sr, std::min(sr * 0.45, 3500 + toneHz * 0.5), 0.9);
                flt[1].set(Svf::highpass, sr, std::min(sr * 0.45, 5000 + toneHz * 0.15), 0.7);
                break;
            case DrumModel::cymbal: flt[0].set(Svf::bandpass, sr, std::min(sr * 0.45, 2500 + toneHz * 0.4), 0.7); flt[1].set(Svf::highpass, sr, 1800, 0.7); break;
            case DrumModel::cowbell: flt[0].set(Svf::bandpass, sr, std::min(sr * 0.45, 900 + toneHz * 0.15), 2.5); break;
            case DrumModel::tomAnalog: case DrumModel::tomSimmons: flt[0].set(Svf::bandpass, sr, std::min(sr * 0.45, 400 + toneHz * 0.25), 1.2); break;
            case DrumModel::conga: flt[0].set(Svf::bandpass, sr, std::min(sr * 0.45, f), 12 + 20 * (1 - p.color)); flt[1].set(Svf::bandpass, sr, std::min(sr * 0.45, 2500.0), 1.5); break;
            case DrumModel::shaker: flt[0].set(Svf::highpass, sr, std::min(sr * 0.45, 2500 + toneHz * 0.4), 0.8); break;
            case DrumModel::tambourine: flt[0].set(Svf::bandpass, sr, std::min(sr * 0.45, 6000 + toneHz * 0.2), 1.5); flt[1].set(Svf::highpass, sr, 3000, 0.7); break;
            case DrumModel::noiseFx: flt[0].set(Svf::bandpass, sr, std::min(sr * 0.45, toneHz), 2.0 + 6 * p.color); break;
            default: break;
        }
        setupReal(toneHz);
        // metallic banks (808 hat / cymbal ratios), band-limited squares
        static const double ratios[6] = { 1.0, 1.4827, 1.8003, 2.5460, 2.6300, 3.8967 };
        for (int i = 0; i < 6; i++) { metal[(size_t)i].ph = 0.13 * i; metal[(size_t)i].inc = std::min(0.45, f * ratios[i] * (M == DrumModel::cymbal ? 1.37 : 1.0) / sr); }
        for (int i = 0; i < 6; i++) { metal2[(size_t)i].ph = 0.07 * i; metal2[(size_t)i].inc = std::min(0.45, f * ratios[i] * 1.91 / sr); }
        if (M == DrumModel::cowbell) { metal[0].inc = std::min(0.45, f / sr); metal[1].inc = std::min(0.45, f * (1.4815 + 0.05 * p.color) / sr); }
        if (M == DrumModel::tambourine) for (int i = 0; i < 6; i++) metal[(size_t)i].inc = std::min(0.45, f * 16 * ratios[i] / sr);
        dc = 0;
    }
    double clickBurst() {   // the shared transient: a few samples of filtered noise plus a 1-cycle pulse
        const double c = clickE; clickE *= cC;
        return (white() * 0.5 + (n < (int)(0.0003 * sr) ? 0.45 : 0.0)) * c;
    }

    // ---- the Real models: the strike (a raised-cosine pulse, wide for a felt beater, narrow for a stick tip; a harder hit is
    // narrower and so brighter) rings a bank of modes. Sizes in samples come from the pulse width in ms.
    void setExciter(double ms) { excN = std::max(2, (int)(ms * 0.001 * sr)); excScale = 2.0 / excN; }
    double exciter() const { return n < excN ? 0.5 * (1 - std::cos(2 * kPi * n / excN)) * excScale : 0.0; }
    void setupReal(double toneHz) {
        const auto M = (DrumModel)p.model;
        if (M < DrumModel::kickReal) return;
        modal.clear(sr); modal2.clear(sr); wireEnv = 0; gatePk = 0; retick = 0; lastBody = 0;
        const double D = std::max(0.005, p.decay * 0.001), hard = clampv(p.tone * bright, 0.0, 1.0), c = clampv(p.color, 0.0, 1.0);
        switch (M) {
            case DrumModel::kickReal: {
                // a kick head loaded by the air in the shell: the modes sit closer than an ideal membrane's. Colour opens the resonant head
                static const double rat[7] = { 1.00, 1.50, 1.98, 2.44, 2.90, 3.36, 3.85 }, gn[7] = { 1.0, 0.34, 0.24, 0.17, 0.12, 0.09, 0.06 }, dk[7] = { 1.0, 0.42, 0.31, 0.24, 0.19, 0.15, 0.12 };
                for (int i = 0; i < 7; i++) modal.add(f * rat[i], gn[i] * (i == 0 ? 1.0 : 0.35 + 1.6 * c), D * dk[i] * (i == 0 ? 1.0 : 0.6 + 1.2 * c));
                modal2.add(f * 7.1, 0.05, 0.07); modal2.add(f * 11.3, 0.035, 0.045);   // the wooden shell
                setExciter(4.6 - 3.4 * hard);                                              // felt beater
                flt[0].set(Svf::bandpass, sr, std::min(sr * 0.45, 2600 + 2400 * hard), 0.9);  // beater slap
                flt[1].set(Svf::lowpass, sr, 140, 0.7);                                    // the air pushed out of the port
                break;
            }
            case DrumModel::snareReal: case DrumModel::tomReal: {
                // an ideal circular membrane (Bessel zeros); the stick hits off-centre, so the upper modes speak
                static const double rat[12] = { 1.0, 1.594, 2.136, 2.296, 2.653, 2.918, 3.156, 3.501, 3.600, 3.652, 4.060, 4.154 };
                static const double gn[12] = { 1.0, 0.75, 0.55, 0.62, 0.45, 0.42, 0.33, 0.30, 0.27, 0.24, 0.19, 0.17 };
                const bool sn = M == DrumModel::snareReal;
                const int nm = sn ? 12 : 8;
                for (int i = 0; i < nm; i++) {
                    const double ring = i == 0 ? 1.0 : (sn ? 0.35 + 1.3 * c : 0.8);
                    const double t = D * (i == 0 ? 1.0 : std::pow(rat[i], -0.7) * (sn ? 0.6 + 0.8 * c : 0.9));
                    modal.add(f * rat[i] * (1 + 0.004 * drum::scatter(i, 3)), gn[i] * ring * (sn ? 1.0 : 1.0 - 0.06 * i), t);
                }
                if (sn) {
                    modal.add(f * 1.31, 0.35, D * 0.6);   // the snare-side head
                    // the shell and rim: a short crack when the stick catches the rim (Click)
                    static const double cr[4] = { 5.9, 8.3, 12.1, 17.5 }, cg[4] = { 0.5, 0.42, 0.35, 0.25 }, ct[4] = { 0.020, 0.015, 0.011, 0.008 };
                    for (int i = 0; i < 4; i++) modal2.add(f * cr[i], cg[i], ct[i]);
                    setExciter(1.15 - 0.8 * hard);
                    // wires: three bands; Snap Decay is how long they keep buzzing after the head
                    flt[3].set(Svf::bandpass, sr, std::min(sr * 0.45, 2100 + 900 * hard), 0.9);
                    flt[4].set(Svf::bandpass, sr, std::min(sr * 0.45, 4700 + 2500 * hard), 0.8);
                    flt[5].set(Svf::highpass, sr, std::min(sr * 0.45, 7500.0), 0.7);
                    wireC = drum::decayCoef(std::max(8.0, p.ndecay), sr);
                    flt[0].set(Svf::bandpass, sr, std::min(sr * 0.45, 5200.0), 0.7);   // the stick tip
                } else {
                    // the other head, tuned a little apart: the slow beating of a real tom (Colour)
                    for (int i = 0; i < 4; i++) modal2.add(f * rat[i] * (1.0 + 0.012 + 0.05 * c), gn[i] * c * 0.7, D * (i == 0 ? 0.9 : 0.5));
                    setExciter(1.6 - 1.0 * hard);
                    flt[0].set(Svf::bandpass, sr, std::min(sr * 0.45, 1400 + 2000 * hard), 0.8);
                }
                break;
            }
            case DrumModel::hatReal: case DrumModel::rideReal: {
                // a cymbal: many closely packed, inharmonic plate modes that blur into a shimmer. The set is fixed (one cymbal);
                // Colour makes the plates thicker and darker (hat) or brings out the bell (ride)
                const bool hat = M == DrumModel::hatReal;
                const int nm = hat ? 26 : 30;
                const double lo = hat ? 6.5 * (1.15 - 0.35 * c) : 1.3, hi = hat ? 42.0 * (1.1 - 0.3 * c) : 44.0;
                for (int i = 0; i < nm; i++) {
                    const double x = (double)i / (nm - 1);
                    const double hz = f * lo * std::pow(hi / lo, x) * (1 + 0.035 * drum::scatter(i, hat ? 11 : 17));
                    const double gain = (0.55 + 0.45 * std::abs(drum::scatter(i, 23))) / (1 + 0.6 * x);
                    const double t = D * (0.45 + 0.8 * std::abs(drum::scatter(i, 29))) * (hat ? 1.0 : 0.55 + 0.45 * x);
                    modal.add(hz, gain, t);
                }
                if (hat) { static const double br[4] = { 2.1, 2.9, 3.7, 4.6 }; for (int i = 0; i < 4; i++) modal.add(f * br[i] * (1.1 - 0.3 * c), 0.4 * (0.3 + c), D * 0.5); }
                else { static const double bl[5] = { 2.0, 2.76, 3.9, 5.2, 6.75 }, bg[5] = { 1.0, 0.7, 0.5, 0.35, 0.25 }; for (int i = 0; i < 5; i++) modal2.add(f * bl[i], bg[i] * c * 1.2, D * 0.7); }
                setExciter(hat ? 0.45 - 0.3 * hard : 0.6 - 0.35 * hard);
                burstC = drum::decayCoef(hat ? 6 : 10, sr);
                wireC = drum::decayCoef(std::max(10.0, p.decay * 0.6), sr);
                flt[1].set(Svf::highpass, sr, std::min(sr * 0.45, hat ? 6500.0 : 5000.0), 0.7);   // sizzle (Snap)
                flt[3].set(Svf::lowpass, sr, std::min(sr * 0.45, 4000 * std::pow(5.0, clampv(p.tone * bright, 0.0, 1.0))), 0.7);
                flt[4].set(Svf::highpass, sr, hat ? 320 : 180, 0.7);
                flt[0].set(Svf::bandpass, sr, std::min(sr * 0.45, 4500.0), 0.8);   // the stick tip on the plate
                break;
            }
            case DrumModel::sideStick: {
                // a cross-stick: the stick's wood and the rim knock, with the head thumping underneath
                static const double rat[6] = { 0.42, 1.0, 1.53, 2.28, 3.19, 4.6 }, gn[6] = { 0.9, 1.0, 0.7, 0.5, 0.35, 0.2 }, dk[6] = { 1.6, 1.0, 0.8, 0.6, 0.45, 0.3 };
                for (int i = 0; i < 6; i++) modal.add(f * rat[i] * (1 + 0.006 * drum::scatter(i, 41)), gn[i] * (i < 2 ? 1.0 : 0.4 + 1.2 * c), D * 0.35 * dk[i]);
                setExciter(0.4 - 0.2 * hard);
                flt[0].set(Svf::bandpass, sr, std::min(sr * 0.45, 3800.0), 0.9);
                break;
            }
            default: break;
        }
        (void)toneHz;
        minLen = std::max(minLen, (int)(0.02 * sr));
    }
    double renderReal(DrumModel M, double pe) {
        double y = 0;
        const double e = exciter();
        switch (M) {
            case DrumModel::kickReal: {
                if ((retick++ & 7) == 0) modal.retune(1 + pitchMul * pe);   // the head's pitch falls as it settles
                const double body = modal.process(e);
                y = body + modal2.process(e) * (0.5 + p.click)
                  + flt[0].process(e * 0.5 + clickBurst() * 0.6) * p.click * 0.9
                  + flt[1].process(white()) * p.snap * 2.5 * noiseE;
                break;
            }
            case DrumModel::snareReal: {
                if ((retick++ & 7) == 0) modal.retune(1 + pitchMul * pe);
                const double head = modal.process(e);
                // the wires rest on the bottom head: they rattle with its motion, slapping once per head cycle
                const double drive = std::abs(head);
                wireEnv = drive > wireEnv ? wireEnv + (drive - wireEnv) * 0.25 : wireEnv * wireC;
                const double gate = 0.6 * wireEnv + 0.4 * std::max(0.0, head);
                // the top of the wires dies first, so the buzz darkens as it fades
                gatePk = std::max(gatePk, wireEnv); const double fadeHi = gatePk > 1e-9 ? wireEnv / gatePk : 0.0;
                const double nz = white();
                const double wires = 0.6 * flt[3].process(nz) + (0.35 + 0.65 * fadeHi) * flt[4].process(nz) + 0.4 * fadeHi * fadeHi * flt[5].process(nz);
                y = (head * 0.55 + wires * gate * p.snap * 2.6 + modal2.process(e) * p.click * 0.8 + flt[0].process(clickBurst()) * p.click * 0.35) * 0.22;
                tail = wireEnv;
                break;
            }
            case DrumModel::tomReal: {
                if ((retick++ & 7) == 0) { const double m = 1 + pitchMul * pe; modal.retune(m); modal2.retune(m); }
                y = (modal.process(e) + modal2.process(e)) * 0.4 + flt[0].process(white() * p.snap * 0.5 * noiseE + clickBurst() * p.click * 0.2);
                break;
            }
            case DrumModel::hatReal: case DrumModel::rideReal: {
                // the stick sets the plate ringing: a tick plus a short scrape of noise
                burst = n == 0 ? 1.0 : burst * burstC;
                const double exc = e + white() * burst * 0.08;
                double plate = modal.process(exc) * 0.25 + modal2.process(e) * 0.2;
                // a real plate is not linear: its modes trade energy and smear into noise. A soft curve mixes the modes into one
                // another, and a sizzle that follows the plate's own motion fills in between them (Snap is how much)
                plate = std::tanh(plate * 2.2) / 2.2;
                const double drive = std::abs(plate);
                wireEnv = drive > wireEnv ? wireEnv + (drive - wireEnv) * 0.05 : wireEnv * wireC;
                const double sizzle = flt[1].process(white()) * (wireEnv * (0.6 + 2.4 * p.snap) + 0.15 * p.snap * noiseE);
                y = flt[4].process(flt[3].process(plate + sizzle)) * 1.6 + flt[0].process(clickBurst()) * p.click * 0.3;
                tail = wireEnv;
                break;
            }
            case DrumModel::sideStick: {
                y = (modal.process(e) * 0.9 + flt[0].process(clickBurst()) * p.click * 0.5 + white() * p.snap * 0.08 * noiseE) * 0.6;
                break;
            }
            default: break;
        }
        return y;
    }
    double render() {
        const auto M = (DrumModel)p.model;
        const double pe = pitchE; pitchE *= pC;
        const double fr = f * (1 + pitchMul * pe);
        double y = 0;
        switch (M) {
            case DrumModel::kick808: {   // bridged-T style sine with a gentle sweep; colour = second-harmonic saturation
                double b = sine(ph1, fr);
                if (p.color > 0.001) b = std::tanh(b * (1 + 3 * p.color)) / std::tanh(1 + 3 * p.color) + 0.15 * p.color * b * b;
                y = b * ampE + flt[0].process(clickBurst() * p.click * 0.6) + flt[1].process(white() * p.snap * 0.25 * noiseE);
                break;
            }
            case DrumModel::kick909: {   // sine / triangle body, fast deep sweep, noise click
                const double b = sine(ph1, fr) * (1 - p.color) + tri(ph2, fr) * p.color;
                y = b * ampE + flt[0].process(white()) * p.snap * 0.6 * noiseE + flt[1].process(clickBurst()) * p.click * 0.8;
                break;
            }
            case DrumModel::kickModern: {   // clean sine with a punch bump and a bright transient, clipped
                const double b = sine(ph1, fr);
                const double punch = 1 + p.color * 1.5 * std::exp(-t / 0.012);
                y = std::tanh(b * ampE * punch * (1 + p.color)) * (0.9 + 0.1 * (1 - p.color)) + flt[1].process(clickBurst() * p.click + white() * p.snap * 0.4 * noiseE);
                break;
            }
            case DrumModel::kickAcoustic: {   // body + an inharmonic skin mode + beater
                const double b = sine(ph1, fr) + 0.35 * p.color * sine(ph2, fr * 1.59) * std::exp(-t / 0.05);
                y = flt[1].process(b * ampE) + flt[0].process(white()) * (p.snap * 0.8 + 0.1) * noiseE + clickBurst() * p.click * 0.4;
                break;
            }
            case DrumModel::boom808: {   // long sub with harmonics on top (the colour control)
                const double b = sine(ph1, fr);
                const double h = p.color > 0.001 ? std::tanh(b * (1 + 6 * p.color)) / std::tanh(1 + 6 * p.color) : b;
                y = (b * (1 - p.color * 0.5) + h * p.color * 0.5) * ampE + flt[0].process(clickBurst()) * p.click * 0.4;
                break;
            }
            case DrumModel::snare808: case DrumModel::snare909: {   // two tuned bodies + filtered noise
                const double b1 = M == DrumModel::snare808 ? sine(ph1, fr) : tri(ph1, fr);
                const double b2 = M == DrumModel::snare808 ? sine(ph2, fr * 1.833) : tri(ph2, fr * 1.784);
                double nz = flt[0].process(white()); if (M == DrumModel::snare909) nz = flt[1].process(nz);
                y = (b1 * (1 - 0.6 * p.color) + b2 * (0.3 + 0.7 * p.color)) * 0.7 * ampE + nz * p.snap * 1.3 * noiseE + clickBurst() * p.click * 0.3;
                break;
            }
            case DrumModel::snareModern: {   // pitched body, bright noise, a clap-like double hit (colour)
                const double b = sine(ph1, fr) * 0.8;
                double env = noiseE; if (p.color > 0.01 && t < 0.012) env *= (std::fmod(t, 0.006) < 0.0015 ? 1.0 : 0.35);
                y = b * ampE + flt[1].process(flt[0].process(white())) * p.snap * 1.4 * env + clickBurst() * p.click * 0.6;
                break;
            }
            case DrumModel::snareAcoustic: {   // shell modes + wires (colour = wire amount) + rim crack
                const double b = sine(ph1, fr) + 0.5 * sine(ph2, fr * 1.6) * std::exp(-t / 0.04) + 0.3 * std::sin(2 * kPi * fr * 2.3 * t) * std::exp(-t / 0.025);
                const double wires = flt[1].process(flt[0].process(white()));
                y = b * 0.55 * ampE + wires * (0.4 + 1.2 * p.color) * p.snap * 1.2 * noiseE + clickBurst() * p.click * 0.7;
                break;
            }
            case DrumModel::clap: {   // several noise bursts a few ms apart, then a tail
                const double spread = 0.004 + 0.012 * p.color; const int bursts = 4;
                double env;
                if (t < spread * (bursts - 1)) { const double ph = std::fmod(t, spread); env = std::exp(-ph / 0.0022); }
                else { env = std::exp(-(t - spread * (bursts - 1)) / std::max(0.001, p.decay * 0.001 / 6.9)); }
                y = flt[1].process(flt[0].process(white())) * env * 1.6 + clickBurst() * p.click * 0.3;
                tail = env;
                break;
            }
            case DrumModel::snap: {
                const double env = std::exp(-t / std::max(0.001, p.decay * 0.001 / 6.9));
                y = flt[0].process(white()) * env * 2.2 + sine(ph1, fr * 0.25) * p.color * 0.4 * env + clickBurst() * p.click * 0.4;
                tail = env;
                break;
            }
            case DrumModel::rim: {   // 808-style: a high and a low ping through a little distortion
                const double b = sine(ph1, fr) * 0.8 + tri(ph2, fr * 0.28) * (0.3 + 0.5 * p.color);
                y = flt[0].process(std::tanh(b * 2.5)) * ampE * 0.6 + clickBurst() * p.click * 0.4;
                break;
            }
            case DrumModel::clave: {   // a ringing resonator struck by a click
                const double exc = n < 3 ? (n == 0 ? 1.0 : -0.5) : 0.0;
                y = flt[0].process(exc * 30) * (0.6 + 0.4 * p.color) + sine(ph1, fr) * ampE * 0.5;
                tail = ampE;
                break;
            }
            case DrumModel::hatClosed: case DrumModel::hatOpen: case DrumModel::cymbal: {   // six squares (808 ratios) and/or noise
                double mtl = 0; for (auto& s : metal) mtl += s.next();
                if (M == DrumModel::cymbal) for (auto& s : metal2) mtl += 0.6 * s.next();
                mtl *= M == DrumModel::cymbal ? 0.12 : 0.17;
                const double mix = clampv(p.color, 0.0, 1.0);
                double src = mtl * (1 - mix) + white() * mix * 0.6;
                double out = flt[1].process(flt[0].process(src));
                const double extra = (M == DrumModel::cymbal ? white() * p.snap * 0.3 * noiseE : 0.0) + clickBurst() * p.click * 0.25;
                y = out * 2.2 * ampE + flt[2].process(extra);
                break;
            }
            case DrumModel::cowbell: {   // two squares through a band-pass, a fast drop then a ringing tail
                const double src = metal[0].next() + metal[1].next();
                const double env = 0.6 * std::exp(-t / 0.012) + 0.4 * ampE;
                y = flt[0].process(src) * env * 1.3;
                tail = env;
                break;
            }
            case DrumModel::tomAnalog: case DrumModel::tomSimmons: {
                const double b = M == DrumModel::tomAnalog ? sine(ph1, fr) : sine(ph1, fr) * 0.7 + tri(ph2, fr) * 0.3;
                y = b * ampE + flt[0].process(white()) * p.snap * (0.3 + 0.7 * p.color) * noiseE + clickBurst() * p.click * 0.3;
                break;
            }
            case DrumModel::conga: {   // a high-Q resonator plus the skin's pitch drop; colour = slap
                const double exc = n < 2 ? 1.0 : 0.0;
                y = flt[0].process(exc * 18) * 0.8 + sine(ph1, fr) * ampE * 0.6 + flt[1].process(white()) * p.color * 0.8 * noiseE + clickBurst() * p.click * 0.2;
                tail = ampE;
                break;
            }
            case DrumModel::shaker: {   // noise with a soft attack (colour) and a short decay
                const double att = 0.002 + 0.04 * p.color;
                const double env = (t < att ? t / att : 1.0) * ampE;
                y = flt[0].process(white()) * env * 1.6;
                break;
            }
            case DrumModel::tambourine: {   // jingles: high metal clusters retriggered twice, plus noise
                double mtl = 0; for (auto& s : metal) mtl += s.next(); mtl *= 0.15;
                const double jing = 0.002 + 0.02 * p.color;
                const double env = (t < jing * 2 ? 0.6 + 0.4 * std::exp(-std::fmod(t, jing) / 0.003) : 1.0) * ampE;
                y = flt[1].process(flt[0].process(mtl + white() * 0.5)) * env * 2.0;
                break;
            }
            case DrumModel::fmPerc: {   // two-operator FM: the pitch sweep is the FM index, colour picks the ratio
                static const double rat[8] = { 0.5, 1.0, 1.41, 2.0, 2.76, 3.5, 5.19, 7.0 };
                const double ratio = rat[clampv((int)(p.color * 7.99), 0, 7)];
                ph2 += f * ratio / sr; if (ph2 >= 1) ph2 -= 1;
                const double mod = std::sin(2 * kPi * ph2) * (p.pitch / 6.0) * pe;
                ph1 += f / sr; if (ph1 >= 1) ph1 -= 1;
                y = std::sin(2 * kPi * ph1 + mod) * ampE + clickBurst() * p.click * 0.3;
                break;
            }
            case DrumModel::zap: {   // a deep, fast laser sweep; colour = sine to triangle
                y = (sine(ph1, fr) * (1 - p.color) + tri(ph2, fr) * p.color) * ampE;
                break;
            }
            case DrumModel::noiseFx: {   // filtered noise whose band sweeps with the pitch control
                if ((n & 15) == 0) flt[0].set(Svf::bandpass, sr, clampv(200 * std::pow(80.0, p.tone) * (1 + pitchMul * pe), 40.0, sr * 0.45), 2.0 + 6 * p.color);
                y = flt[0].process(white()) * ampE * 2.0;
                break;
            }
            default: y = renderReal(M, pe); break;
        }
        ampE *= aC; noiseE *= nC;
        if (M == DrumModel::clap || M == DrumModel::snap || M == DrumModel::clave || M == DrumModel::cowbell || M == DrumModel::conga || M == DrumModel::snareReal || M == DrumModel::hatReal || M == DrumModel::rideReal) { /* tail set above */ }
        else tail = 0;
        // remove any DC the shaping added
        dc += (y - dc) * 0.0008;
        return y - dc;
    }

    PadParams p; double sr = 48000; bool on = false; double t = 0; int n = 0, atkN = 8, minLen = 0;
    double gain = 1, bright = 1, f = 100, ph1 = 0, ph2 = 0, ampE = 0, noiseE = 0, pitchE = 0, clickE = 0, tail = 0, burst = 0;
    double aC = 0, nC = 0, pC = 0, cC = 0, pitchMul = 0, driveG = 1, driveN = 1, fade = 1, fadeStep = 0, dc = 0;
    std::array<Svf, 6> flt; drum::Modal modal, modal2; int excN = 1, retick = 0; double excScale = 1, gatePk = 0, wireEnv = 0, wireC = 0, burstC = 0, lastBody = 0; std::array<drum::Sq, 6> metal, metal2; drum::Rng rng;
    // Dust: this hit as if it had been sampled off a record into an old sampler, built into the hit itself rather than laid over the mix.
    // The record's band (no deep lows, no air), the mid honk of a miked drum, a room baked into the hit, a slow sampler with no
    // anti-alias filter, and the quantisation grain of a sample normalised up from a quiet recording (so the decays go grainy).
    void setupDust() {
        const double d = clampv(p.dust, 0.0, 1.0);
        dustOn = d > 0.001; if (!dustOn) return;
        dHp.set(Svf::highpass, sr, 35 + 110 * d, 0.7);
        dLp.set(Svf::lowpass, sr, std::min(sr * 0.45, 17000 * std::pow(4000.0 / 17000.0, d)), 0.75);
        dLp2.set(Svf::lowpass, sr, std::min(sr * 0.45, 19000 * std::pow(6000.0 / 19000.0, d)), 0.6);
        dMid.set(Svf::bell, sr, 1250, 0.8, 7.0 * d); dLow.set(Svf::bell, sr, 210, 0.9, 3.0 * d);
        dRoomLp.set(Svf::lowpass, sr, 3200, 0.7);
        dRate = std::min(1.0, 32000 * std::pow(12500.0 / 32000.0, d) / sr);
        dQ = std::exp2(12.0 - 5.0 * d - 1.0);
        dCrunch = 1 + 2.5 * d; dCrunchN = 1.0 / std::tanh(dCrunch);
        dRoomG = 0.55 * d; dPh = 1; dHold = 0; roomPos = 0; room.fill(0.0f);
        const double ms[4] = { 6.1, 10.7, 16.3, 23.9 };
        for (int k = 0; k < 4; k++) roomTap[k] = std::min((int)room.size() - 1, (int)(ms[k] * 0.001 * sr));
        minLen = std::max(minLen, (int)(0.03 * sr));
    }
    double dusty(double x) {
        x = dLow.process(dMid.process(dHp.process(x)));
        x = std::tanh(x * dCrunch) * dCrunchN * 0.8;
        // a slow sampler with no anti-alias filter: the hit folds into gritty images
        dPh += dRate; if (dPh >= 1) { dPh -= 1; dHold = std::round(x * dQ) / dQ; }
        x = dHold;
        // the room it was recorded in, a few short reflections that come with every hit
        room[(size_t)roomPos] = (float)x;
        const int N = (int)room.size();
        const double r = 0.5 * room[(size_t)((roomPos - roomTap[0] + N) % N)] - 0.38 * room[(size_t)((roomPos - roomTap[1] + N) % N)]
                       + 0.3 * room[(size_t)((roomPos - roomTap[2] + N) % N)] - 0.22 * room[(size_t)((roomPos - roomTap[3] + N) % N)];
        roomPos = (roomPos + 1) % N;
        x += dRoomLp.process(r) * dRoomG;
        return dLp2.process(dLp.process(x));
    }
    bool dustOn = false; Svf dHp, dLp, dLp2, dMid, dLow, dRoomLp; double dRate = 1, dQ = 2048, dPh = 1, dHold = 0, dCrunch = 1, dCrunchN = 1, dRoomG = 0;
    std::array<float, 2048> room{}; int roomPos = 0; int roomTap[4] = { 1, 1, 1, 1 };
};

// ---------------------------------------------------------------- the machine
struct StrikeGlobal {
    int character = 0; double amount = 0.6, glue = 0.2, clip = 0.2, verbMix = 1.0, verbSize = 0.35, humanize = 0.15, width = 1.0, volumeDb = 0;
    int melodicPad = -1;   // -1 off, else notes 48..84 play this pad chromatically (C3 = original pitch)
    int padMap = 0;        // which notes play the pads: 0 each pad's own note, 1 MPC bank A chromatic from C1 (A01 = 36 ..
                           // A16 = 51), 2 the classic MPC pad notes (A01 = 37, A02 = 36, A03 = 42 ...)
};
// Bank A pads 1-16 on the classic MPC note map
inline const int* mpcClassicPadNotes() { static const int n[16] = { 37, 36, 42, 82, 40, 38, 46, 44, 48, 47, 45, 43, 49, 55, 51, 53 }; return n; }
inline const char* const* strikeCharacters() { static const char* n[] = { "Clean", "Analog", "MPC60", "SP-1200", "LinnDrum", "Cassette", "Vinyl", "Modern" }; return n; }

class StrikeDsp {
public:
    static constexpr int kPads = 16;
    void prepare(double rate) {
        sr = rate; for (auto& v : voices) for (auto& x : v) x = DrumVoice();
        CompParams cp; cp.style = CompDsp::glue; comp.prepare(sr); comp.set(cp);
        verb.prepare(sr); setVerb();
        hold[0] = hold[1] = 0; crushPh = 0; wowPh = 0; for (auto& d : wowLine) d.prepare((int)(0.02 * sr) + 8);
        for (int c = 0; c < 2; c++) { aa[c].set(Svf::lowpass, sr, 18000, 0.7); post[c].set(Svf::lowpass, sr, 18000, 0.7); hp[c].set(Svf::highpass, sr, 25, 0.7); }
        hiss.s = 777; lastChar = -1; envFast = envDust = envPk = hissLp = crackle = 0; for (auto& b : body) b.reset();
    }
    void setPad(int i, const PadParams& p) { pads[(size_t)clampv(i, 0, kPads - 1)] = p; }
    const PadParams& pad(int i) const { return pads[(size_t)clampv(i, 0, kPads - 1)]; }
    void setGlobal(const StrikeGlobal& g) { glob = g; }

    // a MIDI note: which pad(s) it plays
    void noteOn(int note, double vel, int offset) { queue.push_back({ offset, note, vel }); }
    void trigger(int padIndex, double vel, double tuneOffset = 0) {
        const int i = clampv(padIndex, 0, kPads - 1);
        auto pp = pads[(size_t)i];
        if (glob.humanize > 0) {   // a living drummer: every hit a little different
            const double h = glob.humanize;
            vel = clampv(vel * (1 + 0.25 * h * rng.next()), 0.05, 1.0);
            tuneOffset += 0.18 * h * rng.next();
            pp.decay *= 1 + 0.12 * h * rng.next();
            pp.tone = clampv(pp.tone + 0.05 * h * rng.next(), 0.0, 1.0);
        }
        // choke: every other pad in the same group is cut
        if (pp.choke > 0) for (int k = 0; k < kPads; k++) if (k != i && pads[(size_t)k].choke == pp.choke) for (auto& v : voices[(size_t)k]) v.release(6);
        auto& slot = voices[(size_t)i];
        slot[(size_t)cur[(size_t)i]].release(4);               // the previous hit fades in 4 ms
        cur[(size_t)i] = (cur[(size_t)i] + 1) % 2;
        slot[(size_t)cur[(size_t)i]].start(pp, sr, vel, tuneOffset, rng);
        flash[(size_t)i] = 1.0f;
    }
    void allOff() { for (auto& v : voices) for (auto& x : v) x.release(10); queue.clear(); }
    std::array<float, kPads> flash{};   // for the pad lights (the editor fades them)

    void process(float* L, float* R, int n) {
        std::stable_sort(queue.begin(), queue.end(), [](const Ev& a, const Ev& b) { return a.off < b.off; });
        size_t qi = 0;
        if (glob.character != lastChar) { setCharacter(); lastChar = glob.character; }
        setVerb();
        CompParams cp; cp.style = CompDsp::glue; cp.thresh = -glob.glue * 24; cp.ratio = 2 + 2 * glob.glue; cp.attackMs = 10; cp.releaseMs = 120; cp.autoMakeup = true; cp.kneeDb = 6; cp.scHpf = 80;
        comp.set(cp);
        sendL.assign((size_t)n, 0.0f); sendR.assign((size_t)n, 0.0f);
        for (int i = 0; i < n; i++) {
            while (qi < queue.size() && queue[qi].off <= i) { route(queue[qi]); qi++; }
            double l = 0, r = 0, sl = 0, sr2 = 0;
            for (int k = 0; k < kPads; k++) for (auto& v : voices[(size_t)k]) {
                if (!v.active()) continue;
                const double x = v.next(), pn = v.pan();
                const double gl = std::cos((pn + 1) * kPi / 4) * 1.41421356, gr = std::sin((pn + 1) * kPi / 4) * 1.41421356;
                l += x * gl; r += x * gr;
                if (v.send() > 0.001) { sl += x * gl * v.send(); sr2 += x * gr * v.send(); }
            }
            L[i] = (float)l; R[i] = (float)r; sendL[(size_t)i] = (float)sl; sendR[(size_t)i] = (float)sr2;
        }
        queue.clear();
        // reverb send (100% wet), returned into the mix
        if (glob.verbMix > 0.001) {
            float* s[2] = { sendL.data(), sendR.data() };
            verb.process(s, 2, n);
            for (int i = 0; i < n; i++) { L[i] += sendL[(size_t)i] * (float)glob.verbMix; R[i] += sendR[(size_t)i] * (float)glob.verbMix; }
        }
        character(L, R, n);
        float* ch[2] = { L, R };
        if (glob.glue > 0.001) comp.process(ch, 2, n);
        const double vol = dbToGain(glob.volumeDb), drive = 1 + glob.clip * 4;
        for (int i = 0; i < n; i++) {
            double l = L[i], r = R[i];
            const double m = 0.5 * (l + r), s = 0.5 * (l - r) * glob.width; l = m + s; r = m - s;
            l *= vol; r *= vol;
            // output clipper: soft above -6 dB, scaled by the Clip control, never past 0 dBFS
            const double knee = 0.92 - 0.42 * glob.clip;
            l = clipOut(l * drive, knee) / std::sqrt(drive); r = clipOut(r * drive, knee) / std::sqrt(drive);
            L[i] = (float)clampv(l, -0.995, 0.995); R[i] = (float)clampv(r, -0.995, 0.995);
        }
    }
    // render one pad alone, dry, for the editor's waveform and the level tool
    static void preview(const PadParams& p, double sr, float* out, int n) {
        DrumVoice v; drum::Rng r; v.start(p, sr, 1.0, 0, r);
        for (int i = 0; i < n; i++) out[i] = (float)v.next();
    }

private:
    struct Ev { int off, note; double vel; };
    void route(const Ev& e) {
        // bank A (notes 36-51) stays on the pads; the melodic pad plays above it
        if (glob.padMap == 1 && e.note >= 36 && e.note < 36 + kPads) { trigger(e.note - 36, e.vel); return; }
        if (glob.melodicPad >= 0 && e.note >= 48 && e.note <= 84) { trigger(glob.melodicPad, e.vel, e.note - 60); return; }
        if (glob.padMap == 1) return;
        if (glob.padMap == 2) { for (int k = 0; k < kPads; k++) if (mpcClassicPadNotes()[k] == e.note) trigger(k, e.vel); return; }
        for (int k = 0; k < kPads; k++) if (pads[(size_t)k].note == e.note) trigger(k, e.vel);
    }
    static double clipOut(double x, double k) { const double a = std::abs(x); return a <= k ? x : std::copysign(k + (0.99 - k) * std::tanh((a - k) / (0.99 - k)), x); }
    void setVerb() { VerbParams vp; vp.mix = 1.0; vp.sizePct = 15 + 70 * glob.verbSize; vp.decayS = 0.3 + 2.7 * glob.verbSize; vp.character = glob.verbSize > 0.6 ? VerbDsp::plate : VerbDsp::room; vp.lowCutHz = 200; vp.dampHz = 7000; vp.preMs = 8; verb.set(vp); }
    void setCharacter() {
        // anti-alias / output filters per machine
        double aaHz = 20000, postHz = 20000;
        switch (glob.character) {
            case 1: postHz = 15000; break;            // analog
            case 2: aaHz = 15000; postHz = 10000; break;   // MPC60: 40 kHz, 12-bit, filtered
            case 3: aaHz = 20000; postHz = 9500; break;   // SP-1200: 26 kHz, unfiltered input (it aliases), soft output filter
            case 4: aaHz = 12000; postHz = 11000; break;   // LinnDrum: 28 kHz, 8-bit companded
            case 5: postHz = 8000; break;             // cassette (opens on each hit)
            case 6: postHz = 9000; break;             // vinyl (opens towards 17 kHz on each hit)
            default: break;
        }
        for (int c = 0; c < 2; c++) { aa[c].set(Svf::lowpass, sr, std::min(aaHz, sr * 0.45), 0.7); post[c].set(Svf::lowpass, sr, std::min(postHz, sr * 0.45), 0.7); }
        // low-mid body for the sampler / tape / vinyl machines (scaled by Amount through the dry/wet blend)
        const double bodyDb = glob.character == 3 ? 3.0 : glob.character == 2 ? 2.0 : (glob.character == 5 || glob.character == 6) ? 2.5 : 0.0;
        for (int c = 0; c < 2; c++) body[c].set(Svf::bell, sr, glob.character == 3 ? 160 : 190, 0.8, bodyDb);
        postHzBase = postHz;
    }
    // The dusty machines behave like drums sampled off a record or tape, not like a filter laid over the mix:
    //  - the noise (crackle, hiss) rides on each hit, the way it is baked into a sampled break, and falls away between hits
    //  - the output filter opens on every transient and closes on the tail, so snares still crack while the decays go dark
    //  - a low-mid body bump replaces the flat treble cut, so dusty kits get warmer and fuller, not just duller
    void character(float* L, float* R, int n) {
        const int c = glob.character; const double a = clampv(glob.amount, 0.0, 1.0);
        if (c == 0 || a < 0.001) return;
        double rate = 0, bits = 0;
        // the samplers' 12 bits, less at higher Amount: drums were sampled in quiet and turned up, so the grain shows in the decays
        if (c == 2) { rate = 40000; bits = 12 - 2.0 * a; } else if (c == 3) { rate = 26040; bits = 12 - 3.0 * a; } else if (c == 4) { rate = 28000; bits = 8; }
        const bool dusty = c == 2 || c == 3 || c == 5 || c == 6;
        // followers: fast (transient tone), slow (how long dust lingers after a hit), and a slow peak for normalising
        const double atkC = std::exp(-1.0 / (0.0005 * sr)), fastRel = std::exp(-1.0 / (0.030 * sr)), dustRel = std::exp(-1.0 / (0.160 * sr)), pkRel = std::exp(-1.0 / (1.5 * sr));
        for (int i = 0; i < n; i++) {
            double x[2] = { L[i], R[i] }, dry[2] = { L[i], R[i] };
            const double lvl = std::max(std::abs(dry[0]), std::abs(dry[1]));
            envFast = lvl > envFast ? lvl + (envFast - lvl) * atkC : envFast * fastRel;
            envDust = lvl > envDust ? lvl + (envDust - lvl) * atkC : envDust * dustRel;
            envPk = std::max(lvl, envPk * pkRel);
            const double norm = 1.0 / std::max(envPk, 0.02);
            const double hit = clampv(envFast * norm, 0.0, 1.0), dust = clampv(envDust * norm, 0.0, 1.0);
            if (dusty && (++toneTick & 15) == 0) {   // the output filter follows the hits
                // tails sit below the base and hits open above it; the samplers' fixed output filters open far less than tape or vinyl
                const double open = (c == 2 || c == 3) ? 0.5 : 0.9;
                const double hz = std::min(sr * 0.45, postHzBase * (0.85 + open * std::sqrt(hit)));
                for (int k = 0; k < 2; k++) post[k].set(Svf::lowpass, sr, hz, 0.7);
            }
            if (c == 1 || c == 5) for (auto& v : x) v = std::tanh(v * (1 + 1.5 * a)) / (1 + 0.5 * a);   // tape warmth
            if (c == 7) for (auto& v : x) v = std::tanh(v * (1 + 3 * a)) / std::tanh(1 + 3 * a) * 0.9;   // modern loudness
            if (rate > 0) {
                for (int k = 0; k < 2; k++) x[k] = aa[k].process(x[k]);
                crushPh += std::min(1.0, rate / sr);
                if (crushPh >= 1) {
                    crushPh -= 1;
                    for (int k = 0; k < 2; k++) {
                        double v = x[k];
                        if (c == 4) { const double mu = 255; v = std::copysign(std::log1p(mu * std::min(1.0, std::abs(v))) / std::log1p(mu), v); }   // companded 8-bit
                        const double q = std::exp2(bits - 1); v = std::round(v * q) / q;
                        if (c == 4) { const double mu = 255; v = std::copysign((std::pow(1 + mu, std::abs(v)) - 1) / mu, v); }
                        hold[k] = v;
                    }
                }
                x[0] = hold[0]; x[1] = hold[1];
                if (c == 2) for (auto& v : x) v = std::tanh(v * 1.3) / 1.2;   // the MPC's warm converter
                if (c == 3) for (auto& v : x) v = std::tanh(v * 1.6) / 1.35;  // the SP's hot input stage: transients round off and thicken
            }
            if (c == 5 || c == 6) {   // wow / flutter through a short modulated delay
                wowPh += (c == 5 ? 0.9 : 0.55) / sr; if (wowPh >= 1) wowPh -= 1;
                const double d = (0.004 + 0.0012 * a * std::sin(2 * kPi * wowPh) + 0.0003 * a * std::sin(2 * kPi * wowPh * 11.3)) * sr;
                for (int k = 0; k < 2; k++) { wowLine[k].push((float)x[k]); x[k] = wowLine[k].read(d); }
            }
            for (int k = 0; k < 2; k++) { x[k] = hp[k].process(post[k].process(x[k])); if (dusty) x[k] = body[k].process(x[k]); }
            // the dust lives inside the hits: full under a hit, a faint floor between them
            const double gate = 0.06 + 0.94 * dust;
            if (c == 5) for (auto& v : x) v += hiss.next() * 0.0025 * a * (0.3 + 0.7 * dust);
            if (c == 6) {
                const double cr = hiss.next();
                if (std::abs(cr) > 1.0 - 0.0006 * (0.15 + dust)) crackle = cr * 0.22 * a;   // pops land more often while a hit rings
                crackle *= 0.88;
                const double surf = hissLp += (hiss.next() - hissLp) * 0.25;   // surface noise, a little darker than white
                for (auto& v : x) v += (crackle + surf * 0.004 * a) * gate;
            }
            L[i] = (float)(dry[0] + (x[0] - dry[0]) * a); R[i] = (float)(dry[1] + (x[1] - dry[1]) * a);
        }
    }

    double sr = 48000;
    std::array<PadParams, kPads> pads{}; StrikeGlobal glob;
    std::array<std::array<DrumVoice, 2>, kPads> voices; std::array<int, kPads> cur{};
    std::vector<Ev> queue; drum::Rng rng, hiss;
    CompDsp comp; VerbDsp verb; std::vector<float> sendL, sendR;
    Svf aa[2], post[2], hp[2], body[2]; double hold[2] = {}, crushPh = 0, wowPh = 0, crackle = 0, hissLp = 0, postHzBase = 20000, envFast = 0, envDust = 0, envPk = 0; unsigned toneTick = 0; std::array<DelayLine, 2> wowLine; int lastChar = -1;
};
// ---------------------------------------------------------------- loop capture
// Strike listens while the host plays and keeps the last full pass of the loop, so the pads can be split out into
// their own channels (one sound + its notes per drum). No JUCE here: the plugin feeds it the transport once per block.
struct CapturedHit { double beat; int pad, pitch, vel; };   // beat from the start of the take; pitch 60 = the pad's own pitch
struct CapturedTake { std::vector<CapturedHit> hits; double beats = 0, bpm = 0; int serial = 0; };

class HitCapture {
public:
    static constexpr size_t kMax = 8192;
    HitCapture() { pass.reserve(kMax); take.hits.reserve(kMax); }
    // once per audio block, before its hits: is the host playing, where (in beats), tempo, bar length, and the block's length in beats
    void block(bool playing, double ppq, double bpm, double barBeats, double blockBeats) {
        if (barBeats > 0.5) bar = barBeats;
        if (bpm > 1) tempo = bpm;
        if (!playing) {   // stopped: keep what was played, unless a full loop pass already came in
            if (wasPlaying && !looped) commit(false);
            wasPlaying = false; return;
        }
        if (!wasPlaying) { begin(ppq); looped = false; }
        else if (ppq < last - 1e-6) {   // the host looped back: a full pass is finished if it started where the loop starts
            if (passStart <= ppq + 1e-3) { commit(true); looped = true; }
            begin(ppq);
        } else if (ppq > end + 0.5) begin(ppq);   // jumped ahead: start over from here
        wasPlaying = true; last = ppq; end = ppq + blockBeats;
    }
    void hit(double ppq, int pad, int pitch, int vel) { if (wasPlaying && pass.size() < kMax) pass.push_back({ ppq, pad, pitch, vel }); }
    CapturedTake latest() const { lock(); CapturedTake t = take; unlock(); return t; }
    int serial() const { return serialNo.load(std::memory_order_relaxed); }
private:
    void begin(double ppq) { pass.clear(); passStart = ppq; }
    void commit(bool fullPass) {
        if (pass.empty()) return;
        double first = 1e18, last = -1e18; for (auto& h : pass) { first = std::min(first, h.beat); last = std::max(last, h.beat); }
        // a full loop pass runs from the loop start to where it wrapped; a stop keeps the bars that hold notes
        const double start = std::floor((fullPass ? passStart : first) / bar + 1e-6) * bar;
        const double stop = fullPass ? end : last + 1e-3;
        const double beats = std::max(bar, std::ceil((stop - start) / bar - (fullPass ? 0.05 : 0.0)) * bar);
        lock();
        take.hits.clear();
        for (auto& h : pass) { const double b = h.beat - start; if (b >= -1e-6 && b < beats) take.hits.push_back({ std::max(0.0, b), h.pad, h.pitch, h.vel }); }
        take.beats = beats; take.bpm = tempo; take.serial = ++serialCount;
        unlock();
        serialNo.store(serialCount, std::memory_order_relaxed);
    }
    void lock() const { while (busy.test_and_set(std::memory_order_acquire)) {} }
    void unlock() const { busy.clear(std::memory_order_release); }
    std::vector<CapturedHit> pass; CapturedTake take;
    double passStart = 0, last = 0, end = 0, bar = 4, tempo = 120; bool wasPlaying = false, looped = false; int serialCount = 0;
    std::atomic<int> serialNo{ 0 }; mutable std::atomic_flag busy = ATOMIC_FLAG_INIT;
};
} // namespace lgn
