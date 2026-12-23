// LGN Resonator DSP: a bank of tuned resonators that makes any sound ring at the notes of a chord.
// Drums, noise, a vocal or a sample excite up to 24 strings (or glass bars) tuned to the chord, spread over
// octaves. When the chord changes, each string glides to its note in the new chord (strings are matched in
// pitch order, so they move the shortest way, like voice leading).
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

namespace lgn {

class ResonatorBank {
public:
    static constexpr int kMax = 24;
    enum Mode { Strings, Hollow, Glass, numModes };
    struct Settings {
        int mode = Strings;
        double decaySec = 1.5;     // time for a string to ring down 60 dB
        double tone = 0.6;         // 0 dark .. 1 bright
        double glideSec = 0.06;
        double width = 0.7;        // stereo spread of the strings
        double inputDb = 0;
        double mix = 0.5;          // dry / wet
        double outputDb = 0;
    };

    void prepare(double sampleRate) {
        sr = sampleRate;
        const int len = 1 << (int)std::ceil(std::log2(sr / 15.0 + 8));
        for (auto& v : voices) { v = Voice{}; v.buf.assign((size_t)len, 0.0f); v.mask = len - 1; }
        hpX = hpY = 0; wetEnv = 0; count = 0;
    }
    void reset() { for (auto& v : voices) { std::fill(v.buf.begin(), v.buf.end(), 0.0f); v.y1 = v.y2 = v.lp = v.dcx = v.dcy = 0; v.energy = 0; } wetEnv = 0; }
    void set(const Settings& s) { st = s; }

    // The notes to ring (MIDI numbers, any order, up to kMax). Call from the audio thread.
    void setNotes(const int* notes, int n) {
        std::array<int, kMax> sorted{};
        n = std::clamp(n, 0, kMax);
        for (int i = 0; i < n; i++) sorted[(size_t)i] = notes[i];
        std::sort(sorted.begin(), sorted.begin() + n);
        bool same = n == count;
        for (int i = 0; same && i < n; i++) same = sorted[(size_t)i] == voices[(size_t)i].note;
        if (same) return;
        for (int i = 0; i < kMax; i++) {
            auto& v = voices[(size_t)i];
            if (i < n) {
                const double hz = 440.0 * std::pow(2.0, (sorted[(size_t)i] - 69) / 12.0);
                if (!v.on || v.hz <= 0) v.hz = hz;   // a string coming in starts at its note
                v.target = hz; v.note = sorted[(size_t)i]; v.on = true;
                v.pan = n > 1 ? (double)i / (double)(n - 1) : 0.5;
                // alternate sides so neighbouring notes separate
                if (i % 2) v.pan = 1.0 - v.pan;
            } else { v.on = false; v.note = -1; }
        }
        count = n;
    }

    // In place, stereo (R may equal L for mono).
    void process(float* L, float* R, int n) {
        const double inT = std::pow(10.0, st.inputDb / 20.0), outT = std::pow(10.0, st.outputDb / 20.0);
        if (inNow < 0) { inNow = inT; outNow = outT; }
        const double gEase = 1 - std::exp(-1.0 / (0.02 * sr));   // input and output levels glide (20 ms)
        const double glide = 1.0 - std::exp(-1.0 / (std::max(0.001, st.glideSec) * sr / 3.0));
        const double ampRate = 1.0 - std::exp(-1.0 / (0.03 * sr));
        // loop low-pass: brighter keeps more harmonics ringing
        const double loopA = 0.18 + 0.8 * st.tone;
        const double hpA = std::exp(-6.283185307 * 60.0 / sr);   // input high-pass at 60 Hz
        const double relA = std::exp(-1.0 / (0.25 * sr)), atkA = std::exp(-1.0 / (0.002 * sr));
        const double eA = std::exp(-1.0 / (0.05 * sr));
        const int mode = st.mode;
        for (int i = 0; i < n; i++) {
            const double dryL = L[i], dryR = R[i];
            inNow += (inT - inNow) * gEase; outNow += (outT - outNow) * gEase;
            const double inG = inNow, outG = outNow;
            double x = 0.5 * (dryL + dryR) * inG;
            // high-pass the excitation so low end doesn't pile up in the strings
            const double hp = hpA * (hpY + x - hpX); hpX = x; hpY = hp; x = hp;
            double wl = 0, wr = 0;
            for (auto& v : voices) {
                v.amp += ((v.on ? 1.0 : 0.0) - v.amp) * ampRate;
                if (v.amp < 1e-5 && !v.on) { if (v.energy > 0) v.energy *= 0.99f; continue; }
                v.hz += (v.target - v.hz) * glide;
                double y;
                if (mode == Glass) {
                    // two-pole resonator plus a quieter octave partial
                    const double r = std::pow(10.0, -3.0 / (st.decaySec * sr));
                    const double w = 6.283185307 * std::min(v.hz, sr * 0.45) / sr;
                    const double norm = (1 - r * r) * 0.5 * std::sqrt(1.0 / std::max(1e-6, 1 - r)) * 0.3;
                    const double in = x * v.amp;
                    const double y0 = norm * (in - v.x2) + 2 * r * std::cos(w) * v.y1 - r * r * v.y2;
                    v.y2 = v.y1; v.y1 = y0;
                    const double r2 = std::pow(r, 1.8), w2 = std::min(2 * w, 2.9);
                    const double z0 = norm * 0.55 * (in - v.x2) + 2 * r2 * std::cos(w2) * v.z1 - r2 * r2 * v.z2;
                    v.z2 = v.z1; v.z1 = z0; v.x2 = v.x1; v.x1 = in;
                    y = y0 + z0 * (0.3 + 0.6 * st.tone);
                } else {
                    // comb string: delay of one period with a damping low-pass in the loop.
                    // Hollow inverts the feedback (odd harmonics) and halves the delay to keep the pitch.
                    const bool hollow = mode == Hollow;
                    double period = sr / std::max(15.0, v.hz) * (hollow ? 0.5 : 1.0);
                    {   // the loop low-pass adds delay: its exact phase delay at the loop's frequency
                        const double w = 6.283185307 / period, b = 1.0 - loopA;
                        period -= std::atan2(b * std::sin(w), 1.0 - b * std::cos(w)) / w;
                    }
                    period = std::clamp(period, 2.0, (double)v.mask - 2);
                    const double g = std::pow(10.0, -3.0 * (period / sr) / st.decaySec) * (hollow ? -1.0 : 1.0);
                    const double rp = (double)v.w - period;
                    const int i0 = (int)std::floor(rp); const double fr = rp - i0;
                    const double a = v.buf[(size_t)(i0 & v.mask)], b = v.buf[(size_t)((i0 + 1) & v.mask)];
                    const double d = a + (b - a) * fr;
                    v.lp += (d - v.lp) * loopA;
                    // excitation scaled so long decays don't simply get louder
                    const double ex = x * v.amp * std::pow(std::max(1e-6, 1.0 - g * g), 0.38) * (hollow ? 0.7 : 0.55);
                    double s = ex + g * v.lp;
                    // DC blocker inside the loop
                    const double dc = s - v.dcx + 0.9995 * v.dcy; v.dcx = s; v.dcy = dc; s = dc;
                    v.buf[(size_t)(v.w & v.mask)] = (float)s; v.w++;
                    y = s;
                }
                y *= v.amp;
                const double ay = std::abs(y);
                v.energy = (float)(ay > v.energy ? ay : v.energy * eA);
                wl += y * (1 - v.pan * st.width - (1 - st.width) * 0.5);
                wr += y * (v.pan * st.width + (1 - st.width) * 0.5);
            }
            // keep the ringing in check: a smooth limiter on the wet, then a soft clip
            const double peak = std::max(std::abs(wl), std::abs(wr));
            wetEnv = peak > wetEnv ? atkA * wetEnv + (1 - atkA) * peak : relA * wetEnv + (1 - relA) * peak;
            const double lim = wetEnv > 0.7 ? 0.7 / wetEnv : 1.0;
            wl = std::tanh(wl * lim * 1.2) / 1.2; wr = std::tanh(wr * lim * 1.2) / 1.2;
            const double m = st.mix;
            L[i] = (float)((dryL * (1 - m) + wl * m * 0.85) * outG);
            R[i] = (float)((dryR * (1 - m) + wr * m * 0.85) * outG);
        }
    }

    // for the display
    int voiceNote(int i) const { return voices[(size_t)i].on ? voices[(size_t)i].note : -1; }
    float voiceEnergy(int i) const { return voices[(size_t)i].energy; }
    double voiceHz(int i) const { return voices[(size_t)i].hz; }
    int active() const { return count; }

private:
    struct Voice {
        bool on = false; int note = -1; double hz = 0, target = 0, amp = 0, pan = 0.5;
        std::vector<float> buf; int mask = 0; uint32_t w = 0; double lp = 0, dcx = 0, dcy = 0;
        double x1 = 0, x2 = 0, y1 = 0, y2 = 0, z1 = 0, z2 = 0;
        float energy = 0;
    };
    std::array<Voice, kMax> voices{};
    Settings st;
    double sr = 48000, hpX = 0, hpY = 0, wetEnv = 0, inNow = -1, outNow = 1; int count = 0;
};

// Notes for a chord's pitch classes: each pitch class from `base` up, repeated over `octaves` octaves.
inline int resonatorNotes(const std::vector<int>& pcs, int base, int octaves, int* out, int maxOut = ResonatorBank::kMax) {
    int n = 0;
    for (int o = 0; o < octaves; o++)
        for (int pc : pcs) {
            if (n >= maxOut) return n;
            int note = base + 12 * o; while (((note % 12) + 12) % 12 != ((pc % 12) + 12) % 12) note++;
            out[n++] = note;
        }
    return n;
}
} // namespace lgn
