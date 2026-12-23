// LGN Mod: chorus, flanger, phaser and vibrato.
//  Chorus   up to 4 delayed voices (7-30 ms) swept by phase-offset LFOs, Juno-style when spread is wide
//  Flanger  one short swept delay (0.2-6 ms) with positive or negative feedback
//  Phaser   4-12 first-order all-pass stages swept exponentially across the spectrum, with feedback
//  Vibrato  a fully wet swept delay: pitch wobble, tape-warble at low rates
// The right channel's LFO runs Spread degrees ahead of the left. Tone low-passes the wet signal.
#pragma once
#include "Common.h"

namespace lgn {

enum class ModMode { chorus = 0, flanger = 1, phaser = 2, vibrato = 3 };

struct ModParams {
    ModMode mode = ModMode::chorus;
    double rateHz = 0.6, depth = 0.5, feedback = 0, spreadDeg = 90;
    int voices = 2, stages = 6;
    double delayMs = 12;        // chorus centre delay
    double toneHz = 18000, mix = 0.5, outputDb = 0;
};

class ModDsp {
public:
    void prepare(double rate) {
        sr = rate;
        for (auto& d : line) d.prepare((int)(0.06 * sr));
        for (auto& c : ap) for (auto& s : c) s = 0;
        fb[0] = fb[1] = 0; phase = 0;
        for (auto& t : tone) t.reset();
        mixS.setTime(sr, 0.02); mixS.reset(p.mix); outS.setTime(sr, 0.02); outS.reset(dbToGain(p.outputDb));
        dS.setTime(sr, 0.05); dS.reset(p.delayMs);
    }
    void set(const ModParams& np) {
        // a new mode (or a different voice count) starts its stages from silence: state left from an earlier setting
        // would burst (the host fades the output around the switch)
        if (np.mode != p.mode || np.voices != p.voices) { for (auto& c : ap) for (auto& v : c) v = 0; fb[0] = fb[1] = 0; for (auto& t : tone) t.reset(); }
        p = np;
    }
    double lfoPhase() const { return phase; }

    void process(float* const* ch, int nch, int n) {
        nch = std::min(nch, 2);
        const double inc = p.rateHz / sr;
        for (int c = 0; c < 2; c++) tone[(size_t)c].set(Svf::lowpass, sr, clampv(p.toneHz, 200.0, sr * 0.45), 0.6);
        const double spread = p.spreadDeg / 360.0;
        const int voices = clampv(p.voices, 1, 4), stages = clampv(p.stages, 2, 12);
        const double fbk = clampv(p.feedback, -0.95, 0.95);
        for (int i = 0; i < n; i++) {
            const double base = dS.next(p.delayMs);
            const double mx = p.mode == ModMode::vibrato ? 1.0 : mixS.next(p.mix), og = outS.next(dbToGain(p.outputDb));
            const double in[2] = { ch[0][i], ch[nch > 1 ? 1 : 0][i] };
            double out[2];
            for (int c = 0; c < 2; c++) {
                const double x = in[c];
                const double ph = phase + (c == 1 ? spread : 0.0);
                double wet = 0;
                switch (p.mode) {
                    case ModMode::chorus: {
                        line[(size_t)c].push((float)x);
                        for (int v = 0; v < voices; v++) {
                            // voices are evenly spaced; the right side sits Spread of one spacing away so the two sides never line up
                            const double l = sine(phase + (v + (c == 1 ? spread : 0.0)) / voices);
                            const double d = (base + p.depth * 6.0 * l) * 0.001 * sr;
                            wet += line[(size_t)c].read(std::max(2.0, d));
                        }
                        wet /= std::sqrt((double)voices);
                        break;
                    }
                    case ModMode::flanger: {
                        line[(size_t)c].push((float)(x + fbk * fb[c]));
                        const double l = 0.5 + 0.5 * tri(ph);
                        const double d = (0.2 + p.depth * 5.8 * l) * 0.001 * sr;
                        wet = line[(size_t)c].read(std::max(1.5, d));
                        fb[c] = wet;
                        break;
                    }
                    case ModMode::phaser: {
                        line[(size_t)c].push((float)x);   // keep the delay line fed, so a switch to the other modes never reads stale audio
                        // sweep 200 Hz .. 200 Hz * 2^(depth * 6) exponentially
                        const double l = 0.5 + 0.5 * sine(ph);
                        const double f = clampv(200.0 * std::pow(2.0, p.depth * 6.0 * l), 30.0, sr * 0.45);
                        const double t = std::tan(kPi * f / sr), a = (t - 1) / (t + 1);
                        double y = x + fbk * fb[c];
                        for (int s = 0; s < stages; s++) { const double o = a * y + ap[(size_t)c][(size_t)s]; ap[(size_t)c][(size_t)s] = y - a * o; y = o; }
                        fb[c] = y; wet = y;
                        break;
                    }
                    case ModMode::vibrato: {
                        line[(size_t)c].push((float)x);
                        const double d = (5.0 + p.depth * 4.5 * sine(ph)) * 0.001 * sr;
                        wet = line[(size_t)c].read(std::max(2.0, d));
                        break;
                    }
                }
                wet = tone[(size_t)c].process(wet);
                // the phaser's notches come from mixing: an even blend gives the deepest ones
                out[c] = (x + (wet - x) * mx) * og;
            }
            if (nch > 1) { ch[0][i] = (float)out[0]; ch[1][i] = (float)out[1]; }
            else ch[0][i] = (float)(0.5 * (out[0] + out[1]));
            phase += inc; if (phase >= 1) phase -= 1;
        }
    }
private:
    static double sine(double ph) { return std::sin(2 * kPi * ph); }
    static double tri(double ph) { ph -= std::floor(ph); return ph < 0.5 ? 4 * ph - 1 : 3 - 4 * ph; }
    ModParams p; double sr = 48000, phase = 0;
    std::array<DelayLine, 2> line;
    std::array<std::array<double, 12>, 2> ap{};
    double fb[2] = { 0, 0 };
    std::array<Svf, 2> tone;
    Smooth mixS, outS, dS;
};

} // namespace lgn
