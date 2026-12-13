// LGN Gagaku: the bamboo flutes (ryūteki, komabue; later kagurabue and shakuhachi), modeled from measurements of
// real playing. No JUCE.
//
// Measured from solo flute passages of recorded bugaku (the ranjō of Ryōō for the ryūteki, of Nasori for the
// komabue), note by note: the overtone balance across the range, the breath noise against the tone, the slow pitch
// wander and the level wobble. What the measurements say:
//  - these flutes are close to pure tones up high: the 2nd harmonic sits 28-33 dB under the fundamental there;
//  - the ryūteki's low register is richer (2nd harmonic about -20 dB, 3rd about -28 dB);
//  - pitch wanders 5-6 cents at about 4 Hz, with no real vibrato; notes are joined by slides, not tongued;
//  - single notes swell in over 0.15-0.5 s.
#pragma once
#include "Gagaku.h"

namespace gk {

struct FluteSpec {
    const char* name;
    int lo, hi;                  // playable range (MIDI); keys outside fold in by octaves
    // harmonics 2..6: dB under the fundamental at MIDI 84, and dB change per semitone
    std::array<float, 5> at84, slope;
    float wanderCents, wanderHz; // slow pitch wander (std, cents) and its centre rate
    float amDb;                  // level wobble (std, dB)
    float noiseBroad, noiseBore; // breath noise: broadband and the part coloured by the bore at the fundamental
    float noiseTop;              // where the broadband breath rolls off (Hz)
    float attack, glide;         // default swell-in and slide times, seconds
    // double reeds (hichiriki): a full harmonic series shaped by the reed's resonances, measured in fixed
    // frequency bands (dB, band centres kEnvHz) instead of the flutes' per-harmonic tables
    int harmonics = 6;
    std::array<float, 9> env{};
    float scoopCents = 25, scoopTime = 0.08f;   // fresh notes start this flat and rise into pitch
};
// centres of the measured bands 300-500, 500-700, 700-1000, 1000-1400, 1400-2000, 2000-2800, 2800-4000, 4000-5600, 5600-8000 Hz
inline const std::array<float, 9>& kEnvHz() { static const std::array<float, 9> c{ 387, 592, 837, 1183, 1673, 2366, 3347, 4733, 6693 }; return c; }

inline const FluteSpec& ryuteki() {
    static const FluteSpec s{ "ryuteki", 74, 101,
        { -20.5f, -27.6f, -47.5f, -57.8f, -66.0f }, { -0.51f, -1.12f, -0.63f, -0.61f, -0.6f },
        5.6f, 4.2f, 1.1f, 0.035f, 0.054f, 7000.0f, 0.18f, 0.12f };
    return s;
}
// Hichiriki: measured from its solo in the prelude of a recorded Etenraku, skipping every overtone that lands on
// the shō's held lines. A weak fundamental, a strong resonance at 2.8-4 kHz (the nasal edge), a smaller one near
// 800 Hz, a dip at 1-2 kHz and a steep fall above 5.6 kHz. Notes swoop up into pitch (embai).
inline const FluteSpec& hichiriki() {
    static const FluteSpec s{ "hichiriki", 64, 81,
        {}, {}, 6.0f, 4.3f, 1.0f, 0.012f, 0.0f, 6000.0f, 0.06f, 0.15f,
        24, { -26.3f, -20.4f, -14.0f, -23.6f, -22.1f, -20.7f, -10.6f, -22.1f, -30.9f }, 110.0f, 0.16f };
    return s;
}
inline const FluteSpec& komabue() {
    static const FluteSpec s{ "komabue", 76, 101,
        { -33.3f, -36.2f, -59.4f, -60.8f, -68.0f }, { 0.18f, -0.78f, 0.49f, -0.15f, -0.2f },
        5.0f, 3.9f, 0.7f, 0.034f, 0.07f, 2600.0f, 0.16f, 0.10f };
    return s;
}

struct FluteSettings {
    float tune = 430.0f;
    float air = 0.5f;            // breath noise, 0.5 = as measured
    float attack = -1;           // seconds; -1 = the instrument's own
    float glide = -1;            // seconds; -1 = the instrument's own
    float wander = 1.0f;         // pitch wander, 1 = as measured
    float vibrato = 0.0f;        // mod wheel vibrato depth 0..1 (gagaku flutes don't use it; for other music)
    float pressure = 0.8f;       // breath controller (CC1 / velocity)
};

// One flute: monophonic like the real thing. Overlapping keys slide (legato); a fresh key swells in.
class Flute {
public:
    FluteSettings set;
    std::atomic<int> soundingNote{ -1 };

    void prepare(double rate, const FluteSpec& spec) {
        sr = rate; sp = &spec; stack.clear(); env = 0; nenv = 0; gate = false; cur = tgt = -1;
        bhp.highpass(500, 0.6f, sr); blp.lowpass(spec.noiseTop, 0.6f, sr);
        wobA.reset(11); wobF.reset(29); wobA.hz = wobF.hz = spec.wanderHz; calibrate();
    }
    const FluteSpec& spec() const { return *sp; }

    int fold(int m) const {   // keys beyond the flute's range play an octave in, like a player would
        while (m < sp->lo) m += 12;
        while (m > sp->hi) m -= 12;
        return m;
    }
    void noteOn(int midi, float velocity) {
        const int m = fold(midi);
        stack.erase(std::remove_if(stack.begin(), stack.end(), [&](auto& e) { return e.first == midi; }), stack.end());
        stack.push_back({ midi, m });
        vel = velocity;
        if (gate && env > 0.05f) startGlide(m);
        else { cur = tgt = m; glideT = 1; pitchNow = (float)m; scoop = sp->scoopCents / 100.0f; gate = true; }
        gate = true; soundingNote.store(m);
    }
    void noteOff(int midi) {
        const bool top = !stack.empty() && stack.back().first == midi;
        stack.erase(std::remove_if(stack.begin(), stack.end(), [&](auto& e) { return e.first == midi; }), stack.end());
        if (stack.empty()) { gate = false; soundingNote.store(-1); }
        else if (top) { startGlide(stack.back().second); soundingNote.store(stack.back().second); }
    }
    void allOff() { stack.clear(); gate = false; soundingNote.store(-1); }
    bool busy() const { return gate || env > 1e-4f; }

    void render(float* L, float* R, int n) {
        if (!busy()) return;
        const float atk = std::max(0.01f, set.attack >= 0 ? set.attack : sp->attack);
        const float aRate = 1.0f / (float)(atk * sr), rRate = 1.0f / (float)(0.09 * sr);
        const float glideS = std::max(0.005f, set.glide >= 0 ? set.glide : sp->glide);
        std::uniform_real_distribution<float> u(-1, 1);
        for (int i = 0; i < n; i++) {
            if ((ctl++ & 31) == 0) control(glideS);
            // swell in (eased), release ~90 ms
            if (gate) env = std::min(1.0f, env + aRate * (1.2f - env)); else env = std::max(0.0f, env - rRate * (env + 0.02f));
            nenv += ((gate ? 1.0f : 0.0f) - nenv) * (gate ? 0.004f : 0.0025f);
            if (!gate && env <= 0) { nenv = 0; return; }
            double s = 0;
            ph += step; if (ph >= 1) ph -= 1;
            for (int h = 0; h < nh; h++) s += amp[(size_t)h] * std::sin(2 * 3.14159265358979 * ph * (h + 1) + h * 0.9);
            const float w = u(rng);
            const float broad = blp.tick(bhp.tick(w));
            const float bore = boreBp.tick(w);
            // the breath leads the tone: a little extra air while the note is still opening
            const float chiff = 1 + 1.4f * std::max(0.0f, nenv - env);
            const float noise = (broad * nb + bore * nbo) * chiff * nenv;
            const float x = ((float)s * env * gNow + noise) * level;
            L[i] += x; R[i] += x;
        }
    }

    // level the breath noise is set to for the measured balance (see calibrate)
    float noiseBroadGain() const { return nbBase; }

private:
    void startGlide(int m) { from = pitchNow; tgt = m; glideT = 0; }
    void calibrate() {
        // levels in the spec were set by rendering held notes and measuring them the same way as the recordings,
        // against the breath measured there with the record's own hiss taken out
        nbBase = sp->noiseBroad; nboBase = sp->noiseBore;
    }
    void control(float glideS) {
        wobA.step(sr); wobF.step(sr);
        // pitch: slide toward the target with an S-curve, plus the measured wander
        if (glideT < 1) {
            glideT = std::min(1.0f, glideT + (float)(32.0 / sr) / glideS);
            const float e = glideT * glideT * (3 - 2 * glideT);
            pitchNow = from + (tgt - from) * e;
        } else pitchNow = (float)tgt;
        scoop *= std::exp(-(float)(32.0 / sr) / sp->scoopTime);   // fresh notes start flat and settle into pitch
        vibPh += 32.0 / sr * 5.2; if (vibPh > 1) vibPh -= 1;
        const float cents = wobF.fm * (sp->wanderCents / 4.0f) * set.wander + set.vibrato * 18.0f * (float)std::sin(2 * 3.14159265358979 * vibPh);
        const double hz = set.tune * std::pow(2.0, (pitchNow - scoop - 69 + cents / 100.0) / 12.0);
        step = hz / sr;
        // overtones from the measured tables, brighter with more breath
        const float m = pitchNow;
        nh = std::min((int)amp.size(), sp->harmonics);
        if (sp->harmonics > 6) {
            // reed: each harmonic takes the resonance level at its own frequency; more breath, brighter
            const auto& c = kEnvHz();
            for (int h = 0; h < nh; h++) {
                const double f = (h + 1) * hz;
                const float lf = (float)std::log2(std::max(f, 1.0));
                float db;
                if (f <= c[0]) db = sp->env[0] - 12.0f * (std::log2((float)c[0]) - lf);
                else if (f >= c[8]) db = sp->env[8] - 18.0f * (lf - std::log2((float)c[8]));
                else { size_t k = 0; while (k < 7 && f > c[k + 1]) k++; const float a = (lf - std::log2(c[k])) / (std::log2(c[k + 1]) - std::log2(c[k])); db = sp->env[k] + a * (sp->env[k + 1] - sp->env[k]); }
                db += (set.pressure - 0.8f) * 6.0f * std::log2((float)(h + 1));
                amp[(size_t)h] = f < sr * 0.45 ? std::pow(10.0f, (db + 13.5f) / 20.0f) * 0.45f : 0.0f;
            }
        } else {
            amp[0] = 1;
            for (int h = 1; h < 6; h++) {
                float db = sp->at84[(size_t)h - 1] + sp->slope[(size_t)h - 1] * std::clamp(m - 84.0f, -12.0f, 18.0f);
                db += (set.pressure - 0.8f) * 8.0f * h / 2.0f;
                amp[(size_t)h] = (h + 1) * hz < sr * 0.45 ? std::pow(10.0f, db / 20.0f) : 0.0f;
            }
        }
        gNow = std::pow(10.0f, wobA.am * (sp->amDb / 1.0f) / 20.0f);
        level = 0.22f * (0.35f + 0.65f * vel) * (0.4f + 0.6f * set.pressure);
        nb = nbBase * set.air * 2.0f; nbo = nboBase * set.air * 2.0f;
        if (std::abs(hz - boreHz) > 2) { boreBp.bandpass((float)hz, 6.0f, sr); boreHz = hz; }
    }

    const FluteSpec* sp = nullptr;
    double sr = 48000, ph = 0, step = 0, boreHz = 0, vibPh = 0;
    std::vector<std::pair<int, int>> stack;      // held keys: (key, folded pitch)
    bool gate = false; int cur = -1, tgt = -1;
    float vel = 0.8f, env = 0, nenv = 0, from = 0, glideT = 1, pitchNow = 69, scoop = 0, gNow = 1, level = 0.1f;
    float nb = 0, nbo = 0, nbBase = 0.03f, nboBase = 0.05f;
    std::array<float, 32> amp{};
    int nh = 6;
    uint32_t ctl = 0;
    Wobble wobA, wobF;
    Biquad bhp, blp, boreBp;
    std::minstd_rand rng{ 4242 };
};

}  // namespace gk
