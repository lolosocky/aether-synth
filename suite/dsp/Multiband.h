// LGN Multiband: three-band compressor.
// Linkwitz-Riley crossovers split low / mid / high; the low band passes through an all-pass at the upper crossover
// so all three bands share the same phase and sum back flat. Each band has its own compressor (the suite's
// CompDsp, Clean style), solo and bypass.
#pragma once
#include "Comp.h"

namespace lgn {

struct BandParams { double thresh = -18, ratio = 3, attackMs = 10, releaseMs = 120, makeupDb = 0; bool bypass = false, solo = false; };
struct MultibandParams {
    double lowHz = 150, highHz = 2500;
    std::array<BandParams, 3> band;
    double inputDb = 0, outputDb = 0, mix = 1;
};

class MultibandDsp {
public:
    void prepare(double rate) {
        sr = rate; configured[0] = configured[1] = -1;
        for (auto& c : chans) { c.lp1.reset(); c.hp1.reset(); c.lp2.reset(); c.hp2.reset(); c.apL.reset(); c.apH.reset(); }
        for (auto& b : comp) b.prepare(sr);
        inS.setTime(sr, 0.02); inS.reset(dbToGain(p.inputDb)); outS.setTime(sr, 0.02); outS.reset(dbToGain(p.outputDb)); mixS.setTime(sr, 0.02); mixS.reset(p.mix);
    }
    void set(const MultibandParams& np) {
        p = np;
        p.lowHz = clampv(p.lowHz, 20.0, 1000.0); p.highHz = clampv(p.highHz, p.lowHz * 1.5, std::min(16000.0, sr * 0.4));
        for (int b = 0; b < 3; b++) {
            CompParams c; c.thresh = p.band[(size_t)b].thresh; c.ratio = p.band[(size_t)b].ratio; c.attackMs = p.band[(size_t)b].attackMs; c.releaseMs = p.band[(size_t)b].releaseMs;
            c.makeupDb = p.band[(size_t)b].makeupDb; c.kneeDb = 6; c.style = CompDsp::clean;
            comp[(size_t)b].set(c);
        }
    }
    double reductionDb(int b) const { return comp[(size_t)b].reductionDb(); }
    double bandLevelDb(int b) const { return lvl[b]; }

    void process(float* const* ch, int nch, int n) {
        nch = std::min(nch, 2);
        if (std::abs(configured[0] - p.lowHz) > 1e-6 || std::abs(configured[1] - p.highHz) > 1e-6) {
            for (auto& c : chans) { c.lp1.set(Svf::lowpass, sr, p.lowHz); c.hp1.set(Svf::highpass, sr, p.lowHz);
                                     c.lp2.set(Svf::lowpass, sr, p.highHz); c.hp2.set(Svf::highpass, sr, p.highHz);
                                     c.apL.set(Svf::lowpass, sr, p.highHz); c.apH.set(Svf::highpass, sr, p.highHz); }
            configured[0] = p.lowHz; configured[1] = p.highHz;
        }
        bool anySolo = false; for (auto& b : p.band) anySolo = anySolo || b.solo;
        for (int o = 0; o < n; o += 1024) {
            const int m = std::min(1024, n - o);
            // split
            for (int c = 0; c < nch; c++) {
                auto& C = chans[(size_t)c];
                for (int i = 0; i < m; i++) {
                    const double x = ch[c][o + i] * (c == 0 ? (gin[i] = inS.next(dbToGain(p.inputDb))) : gin[i]);
                    const double lo = C.lp1.process(x), rest = C.hp1.process(x);
                    const double low = C.apL.process(lo) + C.apH.process(lo);   // all-pass at the upper crossover
                    const double mid = C.lp2.process(rest), high = C.hp2.process(rest);
                    bands[0][c][(size_t)i] = (float)low; bands[1][c][(size_t)i] = (float)mid; bands[2][c][(size_t)i] = (float)high;
                    dry[c][(size_t)i] = (float)(low + mid + high);   // the uncompressed sum: same phase as the processed bands
                }
            }
            // compress each band, then sum
            for (int b = 0; b < 3; b++) {
                double pk = 0;
                for (int c = 0; c < nch; c++) for (int i = 0; i < m; i++) pk = std::max(pk, (double)std::abs(bands[b][c][(size_t)i]));
                lvl[b] = gainToDb(pk + 1e-9);
                if (!p.band[(size_t)b].bypass) { float* ptr[2] = { bands[b][0].data(), bands[b][1].data() }; comp[(size_t)b].process(ptr, nch, m); }
            }
            for (int c = 0; c < nch; c++) for (int i = 0; i < m; i++) {
                double y = 0;
                for (int b = 0; b < 3; b++) if (!anySolo || p.band[(size_t)b].solo) y += bands[b][c][(size_t)i];
                const double d = dry[c][(size_t)i];
                const double mx = c == 0 ? (mixv[i] = mixS.next(p.mix)) : mixv[i];
                const double og = c == 0 ? (outv[i] = outS.next(dbToGain(p.outputDb))) : outv[i];
                ch[c][o + i] = (float)((d + (y - d) * mx) * og);
            }
        }
    }
private:
    struct Chan { LR4 lp1, hp1, lp2, hp2, apL, apH; };
    MultibandParams p; double sr = 48000, configured[2] = { -1, -1 };
    std::array<Chan, 2> chans;
    std::array<CompDsp, 3> comp;
    std::array<std::array<std::array<float, 1024>, 2>, 3> bands{};
    std::array<std::array<float, 1024>, 2> dry{};
    double gin[1024]{}, mixv[1024]{}, outv[1024]{};
    double lvl[3] = { -120, -120, -120 };
    Smooth inS, outS, mixS;
};

} // namespace lgn
