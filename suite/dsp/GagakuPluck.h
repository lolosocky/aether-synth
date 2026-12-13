// LGN Gagaku: plucked strings (koto first; gakusō, wagon, biwa and shamisen share this engine), rebuilt from
// measurements of real plucks. No JUCE.
//
// Each pluck is the string's partials, each starting at its measured level and dying at its measured rate, a little
// sharp up high the way a stiff string is, plus the short click of the pick. For the koto: 479 plucks measured from a
// recorded Rokudan (E3 to C#6): the 2nd and 3rd partials start level with the fundamental, then -5 dB at the 4th,
// -14 at the 6th, -21 at the 8th; lows ring ~6.6 s, 0.3-1.2 kHz ~2 s, 2.4-4.8 kHz ~0.9 s, above 4.8 kHz ~0.4 s.
#pragma once
#include "Gagaku.h"

namespace gk {

struct PluckSpec {
    const char* name;
    int lo, hi;                                   // playable range; keys outside fold in by octaves
    std::array<float, 16> startDb;                // partial levels at the pluck, dB re the fundamental
    std::array<float, 16> stretchCents;           // how sharp each partial sits (string stiffness)
    std::array<float, 7> decayHz, decayDbPerS;    // decay rate by partial frequency (interpolated in log frequency)
    float clickDb;                                // pick click, 4-12 kHz, dB re the fundamental
    float clickMs;                                // click length
    float bright;                                 // dB per octave of partial number added per unit of (velocity - 0.7)
};

inline const PluckSpec& koto() {
    static const PluckSpec s{ "koto", 50, 88,
        { 0.0f, 1.6f, -0.8f, -4.4f, -6.9f, -13.1f, -15.7f, -19.4f, -18.2f, -22.2f, -25.3f, -27.0f, -24.7f, -25.8f, -24.2f, -22.9f },
        { -0.2f, -2.9f, 1.0f, -2.4f, 1.9f, 3.6f, 3.0f, 4.4f, 3.6f, 6.0f, 5.8f, 6.3f, 2.4f, 5.9f, 4.2f, 3.0f },
        { 180, 420, 850, 1700, 3400, 6600, 12000 }, { -9.1f, -26.3f, -29.0f, -49.7f, -70.2f, -133.7f, -220.0f },
        -53.5f, 15.0f, 9.0f };
    return s;
}

struct PluckSettings {
    float tune = 430.0f;
    float ring = 0.75f;          // 1 = strings ring on after the key is let go; 0 = the hand damps them at once
    float bright = 0.0f;         // extra dB per octave of partial number (tone control)
    float click = 1.0f;          // pick click amount, 1 = as measured
    float bend = 0.0f;           // semitones (pitch wheel / oshide: pressing the string behind the bridge)
};

// One plucked string: a bank of decaying partials (complex-rotation oscillators) and the pick's click.
class PluckVoice {
public:
    bool active = false; int note = -1; uint32_t age = 0; bool held = false;
    void start(const PluckSpec& sp, const PluckSettings& st, int midi, float vel, double rate, uint32_t stamp) {
        sr = rate; note = midi; age = stamp; active = true; held = true; damp = 0;
        const double f0 = st.tune * std::pow(2.0, (midi - 69) / 12.0);
        baseHz = f0; nP = 0;
        const float tilt = sp.bright * (vel - 0.7f) + st.bright;
        const float lvl = 0.16f * (0.25f + 0.75f * vel);
        for (int k = 0; k < 16; k++) {
            const double fk = f0 * (k + 1) * std::pow(2.0, sp.stretchCents[(size_t)k] / 1200.0);
            if (fk > sr * 0.45) break;
            const float db = sp.startDb[(size_t)k] + tilt * std::log2((float)(k + 1));
            amp[(size_t)k] = lvl * std::pow(10.0f, db / 20.0f);
            ratio[(size_t)k] = fk / f0;
            // per-sample decay from the measured rate at this frequency
            const float rate_ = decayAt(sp, (float)fk);
            dec[(size_t)k] = std::pow(10.0f, rate_ / 20.0f / (float)sr);
            re[(size_t)k] = amp[(size_t)k] * std::cos(0.37 * k); im[(size_t)k] = amp[(size_t)k] * std::sin(0.37 * k);
            nP = k + 1;
        }
        // pick click: a short burst of band-limited noise at the measured level
        clickLeft = (int)(sp.clickMs * 0.001 * sr); clickLen = clickLeft;
        clickAmp = lvl * std::pow(10.0f, (sp.clickDb + 20.0f) / 20.0f) * st.click * (0.5f + 0.7f * vel);
        chp.highpass(4000, 0.7f, sr); clp.lowpass(12000, 0.7f, sr);
        bendNow = st.bend;
    }
    void release() { held = false; }
    void kill() { active = false; note = -1; }
    void quickFade() { damp = 1; held = false; dampRate = std::pow(10.0f, -400.0f / 20.0f / (float)sr); }   // re-plucked: the old vibration stops

    void render(const PluckSettings& st, float* L, float* R, int n) {
        if (!active) return;
        // the hand damps a let-go string (Ring sets how much)
        if (!held && damp == 0) { damp = 1; dampRate = std::pow(10.0f, -(1.0f - st.ring) * 60.0f / 20.0f / (float)sr); }
        bendNow += (st.bend - bendNow) * 0.2f;
        const double bendMul = std::pow(2.0, bendNow / 12.0);
        double peak = 0;
        for (int k = 0; k < nP; k++) {
            // each partial is a decaying rotation: one complex multiply per sample, no sin()
            const double w = 2 * 3.141592653589793 * baseHz * ratio[(size_t)k] * bendMul / sr;
            const double d = (double)dec[(size_t)k] * (damp ? (double)dampRate : 1.0);
            const double rc = d * std::cos(w), rs = d * std::sin(w);
            double x = re[(size_t)k], y = im[(size_t)k];
            for (int i = 0; i < n; i++) { L[i] += (float)y; const double nx = x * rc - y * rs; y = x * rs + y * rc; x = nx; }
            re[(size_t)k] = x; im[(size_t)k] = y; peak = std::max(peak, std::sqrt(x * x + y * y));
        }
        if (clickLeft > 0) {
            std::uniform_real_distribution<float> u(-1, 1);
            for (int i = 0; i < n && clickLeft > 0; i++, clickLeft--) {
                const float e = (float)clickLeft / (float)clickLen;
                L[i] += clp.tick(chp.tick(u(rng))) * clickAmp * e * e;
            }
        }
        if (R) for (int i = 0; i < n; i++) R[i] = L[i];   // caller mixes per voice (see Pluck)
        if (peak < 1e-5 && clickLeft <= 0) kill();
    }
private:
    static float decayAt(const PluckSpec& sp, float hz) {
        const auto& f = sp.decayHz; const auto& r = sp.decayDbPerS;
        if (hz <= f[0]) return r[0];
        if (hz >= f[6]) return r[6];
        size_t k = 0; while (k < 5 && hz > f[k + 1]) k++;
        const float a = (std::log2(hz) - std::log2(f[k])) / (std::log2(f[k + 1]) - std::log2(f[k]));
        return r[k] + a * (r[k + 1] - r[k]);
    }
    double sr = 48000, baseHz = 440, bendNow = 0;
    int nP = 0, clickLeft = 0, clickLen = 1;
    std::array<float, 16> amp{}, dec{};
    std::array<double, 16> ratio{}, re{}, im{};
    float clickAmp = 0, damp = 0, dampRate = 1;
    Biquad chp, clp;
    std::minstd_rand rng{ 99 };
};

// A plucked instrument: 24 strings' worth of voices. Re-plucking a ringing note stops its old vibration first.
class Pluck {
public:
    PluckSettings set;
    std::atomic<uint32_t> ringingLo{ 0 }, ringingHi{ 0 };   // which notes ring (bits over the instrument's 64-note window)
    std::atomic<int> lastNote{ -1 };

    void prepare(double rate, const PluckSpec& spec) { sr = rate; sp = &spec; for (auto& v : voices) v.kill(); }
    const PluckSpec& spec() const { return *sp; }
    int fold(int m) const { while (m < sp->lo) m += 12; while (m > sp->hi) m -= 12; return m; }
    void noteOn(int key, float vel) {
        const int m = fold(key);
        for (auto& v : voices) if (v.active && v.note == m) v.quickFade();
        PluckVoice* best = nullptr;
        for (auto& v : voices) if (!v.active) { best = &v; break; }
        if (!best) { best = &voices[0]; for (auto& v : voices) if (v.age < best->age) best = &v; }
        best->start(*sp, set, m, vel, sr, ++stamp);
        keyNote[(size_t)(key & 127)] = m; lastNote.store(m);
    }
    void noteOff(int key) {
        const int m = keyNote[(size_t)(key & 127)];
        for (auto& v : voices) if (v.active && v.note == m && v.held) v.release();
    }
    void allOff() { for (auto& v : voices) v.release(); }
    bool busy() const { for (auto& v : voices) if (v.active) return true; return false; }
    void render(float* L, float* R, int n) {
        uint32_t lo = 0, hi = 0;
        for (auto& v : voices) {
            if (!v.active) continue;
            for (int done = 0; done < n; done += kBlock) {
                const int c = std::min(kBlock, n - done);
                std::fill(tmp.begin(), tmp.begin() + c, 0.0f);
                v.render(set, tmp.data(), nullptr, c);
                for (int i = 0; i < c; i++) { L[done + i] += tmp[(size_t)i]; R[done + i] += tmp[(size_t)i]; }
            }
            if (v.active) { const int b = v.note - 40; if (b >= 0 && b < 32) lo |= 1u << b; else if (b >= 32 && b < 64) hi |= 1u << (b - 32); }
        }
        ringingLo.store(lo); ringingHi.store(hi);
    }
private:
    static constexpr int kBlock = 256;
    const PluckSpec* sp = nullptr;
    double sr = 48000;
    std::array<PluckVoice, 24> voices;
    std::array<int, 128> keyNote{};
    std::array<float, kBlock> tmp{};
    uint32_t stamp = 0;
};

}  // namespace gk
