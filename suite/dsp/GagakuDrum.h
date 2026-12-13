// LGN Gagaku: struck instruments (the court drums first: tsuridaiko, kakko, shōko, san-no-tsuzumi, shakubyōshi),
// rebuilt from measurements of real strokes. No JUCE.
//
// A stroke is the instrument's modes, each starting at its measured level, dying at its measured rate and, on a drum
// head, sliding down from a little sharp as the head's tension relaxes after a hard hit, plus resonant bursts of noise
// for the beater, the wood or the shell. Every stroke varies a little (a few cents, a dB), as a real one does.
#pragma once
#include "Gagaku.h"

namespace gk {

struct DrumMode { float hz, db, decay, glide; };          // Hz, dB re the piece's 0 dB, dB/s, cents sharp at a full hit
struct DrumNoise { float hz, q, db, decay; };              // resonant noise band: centre, Q, dB, dB/s

struct DrumPiece {
    const char* name;
    int nModes; std::array<DrumMode, 24> modes;
    int nNoise; std::array<DrumNoise, 12> noise;
    float glideTau;      // seconds for the slide to fall by 1/e
    float attackMs;      // rise of the stroke (a padded beater is slower than a stick)
    float bright;        // dB per octave above the lowest mode, per unit of (velocity - 0.8)
    float level;         // overall gain
    float vary;          // random cents per mode per stroke
};

// Tsuridaiko (the hanging court drum), from the clean strokes that open a recorded Ryōō and the drum in a Nasori:
// a long ~70 Hz body tone, the head's 157 Hz mode ringing ~1.5 s, and higher head modes (200-1000 Hz) that start
// sharp after a hard stroke and slide down by up to a third of a semitone, gone within half a second.
inline const DrumPiece& tsuridaiko() {
    static const DrumPiece p{ "tsuridaiko", 15, { {
        { 51, -32, -6, 0 }, { 70, -14.4, -7.5, 15 }, { 100, -18.7, -34, 100 }, { 128, 0, -48.3, 150 }, { 157, -4.3, -19.7, 45 },
        { 183, -10.5, -31.6, 140 }, { 212, -10.5, -31.6, 110 }, { 263, -2.7, -66.1, 95 }, { 318, -15.8, -32.5, 200 }, { 390, -11.6, -87.9, 250 },
        { 440, -12.6, -97.9, 250 }, { 505, -27.9, -254.8, 250 }, { 590, -25.2, -110, 220 }, { 790, -26.6, -130, 200 }, { 1000, -26.6, -160, 150 } } },
        4, { { { 140, 2.0f, -14.9, -120 }, { 420, 2.0f, -16.9, -160 }, { 1300, 1.2f, 5.1, -300 }, { 2500, 1.0f, -13.3, -400 } } },
        0.14f, 6.0f, 6.0f, 0.21f, 6.0f };
    return p;
}

// Kakko (the small barrel drum the leader plays with two thin sticks), from a clean stroke in Ryōō: a dry, pitched
// "tok" whose modes (221, 351, 558, 962, 1109 Hz) fall 25-30 dB in the first 12 ms.
inline const DrumPiece& kakko() {
    static const DrumPiece p{ "kakko", 12, { {
        { 221, 0.2, -1800, 30 }, { 221, -44.1, -300, 30 }, { 351, 5.7, -2400, 40 }, { 351, -33.2, -450, 40 }, { 558, 4.9, -2600, 40 },
        { 558, -38.2, -500, 40 }, { 962, -0.6, -2600, 40 }, { 962, -44.4, -500, 40 }, { 1109, 0.6, -2600, 40 }, { 1109, -45.2, -600, 40 },
        { 1767, -22.5, -1800, 30 }, { 1767, -47.8, -600, 30 } } },
        2, { { { 2800, 0.6f, -30, -900 }, { 6000, 0.7f, -40, -1200 } } },
        0.02f, 0.3f, 5.0f, 0.048f, 12.0f };
    return p;
}

// Shōko (the bronze dish struck with two horn-tipped sticks), from its strokes in a recorded Nasori: inharmonic
// partials from 2.5 kHz up (32 strokes found, 20 used), the 2.5, 3.2 and 3.9 kHz ones strongest; the highs are gone in
// about 0.2 s, the 2.5 kHz one rings ~0.3 s.
inline const DrumPiece& shoko() {
    static const DrumPiece p{ "shoko", 23, { {
        { 2499, 0, -70, 0 }, { 2614, -18, -80, 0 }, { 3078, -25, -80, 0 }, { 3196, -6, -90, 0 }, { 3316, -22, -90, 0 },
        { 3428, -26, -80, 0 }, { 3925, -8.5, -95, 0 }, { 4023, -21.5, -95, 0 }, { 4400, -22.5, -95, 0 }, { 4652, -18.9, -95, 0 },
        { 4775, -28.9, -95, 0 }, { 5107, -32.9, -95, 0 }, { 5230, -22.9, -95, 0 }, { 5690, -19.1, -101, 0 }, { 5809, -22.1, -95, 0 },
        { 5882, -24.1, -95, 0 }, { 6197, -25.1, -101, 0 }, { 6730, -22.1, -95, 0 }, { 6831, -27.1, -95, 0 }, { 9170, -21.9, -95, 0 },
        { 1880, -22, -60, 0 }, { 7900, -25, -95, 0 }, { 11500, -33, -95, 0 } } },
        2, { { { 2000, 1.0f, -10, -600 }, { 12000, 0.8f, -7.7, -1100 } } },
        0.05f, 0.2f, 4.0f, 0.157f, 3.0f };
    return p;
}

// San-no-tsuzumi (the hourglass drum of komagaku, one head struck with a stick): no clean solo stroke was found to
// measure, so it is built like the kakko's stroke, a fifth lower and ringing longer, as the larger laced head does.
inline const DrumPiece& sanNoTsuzumi() {
    static const DrumPiece p{ "san-no-tsuzumi", 7, { {
        { 148, -3, -260, 60 }, { 236, 0, -380, 70 }, { 372, -4, -520, 70 }, { 480, -12, -500, 60 }, { 641, -9, -650, 60 },
        { 740, -10, -700, 60 }, { 1178, -24, -700, 40 } } },
        2, { { { 1800, 0.6f, -24, -700 }, { 4500, 0.7f, -34, -1000 } } },
        0.05f, 0.4f, 5.0f, 0.136f, 10.0f };
    return p;
}

// Shakubyōshi (the singer's wooden clappers in kagura and saibara), from claps in a recorded Kiriake: a noisy wooden
// crack with resonances from 0.9 to 6.6 kHz, gone in about 70 ms.
inline const DrumPiece& shakubyoshi() {
    static const DrumPiece p{ "shakubyoshi", 13, { {
        { 912, -7.9, -200, 0 }, { 1432, -12.8, -220, 0 }, { 1700, -14, -1500, 0 }, { 1700, -1.2, -230, 0 }, { 2169, -12.6, -230, 0 },
        { 2780, -8.8, -1500, 0 }, { 2780, -12, -260, 0 }, { 3376, -10.4, -250, 0 }, { 3966, -14.1, -250, 0 }, { 4864, -8.6, -280, 0 },
        { 5356, -0.3, -1500, 0 }, { 5356, -8.8, -290, 0 }, { 6646, -16.5, -290, 0 } } },
        2, { { { 3000, 0.5f, -20, -400 }, { 9000, 0.7f, -26, -500 } } },
        0.02f, 0.15f, 4.0f, 0.132f, 15.0f };
    return p;
}

// Ōdaiko (the great festival drum), from clean strokes opening "O-Daiko" in a CC0 live recording by Tampa Taiko:
// a broad 76 Hz boom with head modes to 520 Hz sliding down after a hard stroke (band envelopes within 4.7 dB rms).
inline const DrumPiece& odaiko() {
    static const DrumPiece p{ "odaiko", 9, { {
        { 48, -28, -8, 40 }, { 76, 0, -42.7, 80 }, { 118, -11.1, -35.4, 100 }, { 183, -11, -39.2, 120 }, { 240, -8.9, -42.2, 140 },
        { 300, -3.4, -42.6, 160 }, { 360, -12.6, -40.7, 160 }, { 420, -14.6, -50.7, 140 }, { 520, -10.6, -70.4, 120 } } },
        3, { { { 90, 1.5f, 32.6, -42.7 }, { 400, 1.0f, -17.4, -150 }, { 1500, 1.0f, -10.3, -152.7 } } },
        0.12f, 5.0f, 6.0f, 0.107f, 6.0f };
    return p;
}

// Nagadō-daiko (the barrel drum of festival taiko): no clean solo stroke was found, so it is the ōdaiko's measured
// stroke on a smaller drum (modes 1.45x higher, dying 1.3x faster).
inline const DrumPiece& nagado() {
    static const DrumPiece p{ "nagado", 9, { {
        { 70, -28, -10.4, 40 }, { 110, 0, -55.5, 80 }, { 171, -11.1, -46, 100 }, { 265, -11, -51, 120 }, { 348, -8.9, -54.9, 140 },
        { 435, -3.4, -55.4, 160 }, { 522, -12.6, -52.9, 160 }, { 609, -14.6, -65.9, 140 }, { 754, -10.6, -91.5, 120 } } },
        3, { { { 130, 1.5f, 32.6, -55.5 }, { 580, 1.0f, -17.4, -195 }, { 2175, 1.0f, -10.3, -198.5 } } },
        0.1f, 4.0f, 6.0f, 0.071f, 6.0f };
    return p;
}

// Shime-daiko (the small rope-tensioned drum): its resonances read from the shime roll opening the Tampa Taiko
// recording (226 and 274 Hz strongest), each stroke dying at the measured ~300 dB/s, plus the stick's crack.
inline const DrumPiece& shime() {
    static const DrumPiece p{ "shime", 9, { {
        { 167, -15, -200, 30 }, { 226, -1, -280, 40 }, { 248, -12, -300, 30 }, { 274, 0, -300, 40 }, { 500, -20, -380, 20 },
        { 540, -21, -380, 20 }, { 598, -12, -350, 30 }, { 760, -22, -420, 20 }, { 880, -22, -450, 20 } } },
        2, { { { 2500, 0.8f, -24, -500 }, { 6000, 0.8f, -32, -700 } } },
        0.03f, 0.3f, 5.0f, 0.156f, 8.0f };
    return p;
}

// "Ka": the stick on the wooden rim of a nagadō. Not measured: a short wooden click.
inline const DrumPiece& kaRim() {
    static const DrumPiece p{ "ka", 4, { {
        { 1150, 0, -900, 0 }, { 1850, -4, -1100, 0 }, { 2600, -8, -1300, 0 }, { 3400, -12, -1500, 0 } } },
        1, { { { 3000, 0.7f, -10, -1200 } } },
        0.02f, 0.2f, 4.0f, 0.16f, 15.0f };
    return p;
}

// Bonshō: the great bell of Tōdai-ji (Nara Tarō), from 7 strokes in a recording of Japan's temple bells: a 48 Hz hum
// under a 128 Hz strike tone, partials to 760 Hz, the highs gone in seconds, the low ones ringing on; the main partials
// are doublets, so they beat (the bell's uneri) at the measured 0.15-1 Hz.
inline const DrumPiece& bonshoTodaiji() {
    static const DrumPiece p{ "bonsho-todaiji", 21, { {
        { 48, -6, -0.8, 0 }, { 128, 0, -2, 0 }, { 128.15, -10, -2, 0 }, { 164, -17, -3.7, 0 }, { 186, -9, -2.4, 0 },
        { 187, -21, -2.4, 0 }, { 224, -3, -3, 0 }, { 224.48, -20, -3, 0 }, { 264, -4, -3.7, 0 }, { 264.37, -10, -3.7, 0 },
        { 306, -19, -7.3, 0 }, { 314, -15, -8, 0 }, { 322, -19, -8, 0 }, { 352, -19, -6.7, 0 }, { 382, -28, -8.7, 0 },
        { 416, -26, -10.7, 0 }, { 440, -28, -11, 0 }, { 470, -28, -11.3, 0 }, { 504, -25, -10.7, 0 }, { 542, -26, -9.3, 0 },
        { 762, -28, -10.7, 0 } } },
        2, { { { 180, 1.2f, -22, -60 }, { 600, 1.0f, -30, -120 } } },
        0.05f, 10.0f, 3.0f, 0.13f, 1.0f };
    return p;
}

// Bonshō of Kenchō-ji, Kamakura, from 7 strokes: a 106 Hz hum, the strike tone near 270 Hz, brighter and shorter.
inline const DrumPiece& bonshoKenchoji() {
    static const DrumPiece p{ "bonsho-kenchoji", 18, { {
        { 106, -5.5, -2.2, 0 }, { 250, -3, -6.1, 0 }, { 250.4, -14, -6.1, 0 }, { 270, 0, -6.7, 0 }, { 270.5, -10, -6.7, 0 },
        { 326, -10, -6.5, 0 }, { 334, -6, -9, 0 }, { 404, -22, -6.2, 0 }, { 438, -26, -5.9, 0 }, { 488, -16, -12.6, 0 },
        { 508, -20, -11.8, 0 }, { 544, -15, -16, 0 }, { 586, -22, -16, 0 }, { 678, -31, -7, 0 }, { 698, -32, -5, 0 },
        { 774, -33, -4, 0 }, { 842, -32, -6, 0 }, { 944, -32, -4, 0 } } },
        2, { { { 180, 1.2f, -22, -60 }, { 600, 1.0f, -30, -120 } } },
        0.05f, 8.0f, 3.0f, 0.164f, 1.0f };
    return p;
}

// The time bell of Sensō-ji, Tokyo, from 6 strokes: a 116 Hz hum and a 284 Hz strike tone with strong 408/442 Hz partials.
inline const DrumPiece& bonshoSensoji() {
    static const DrumPiece p{ "bonsho-sensoji", 15, { {
        { 116, -6, -1.5, 0 }, { 208, -25, -4, 0 }, { 284, 0, -6, 0 }, { 284.4, -10, -6, 0 }, { 328, -20, -6.5, 0 },
        { 408, -3, -7, 0 }, { 408.6, -12, -7, 0 }, { 442, -6, -8, 0 }, { 480, -11, -6, 0 }, { 606, -24, -8, 0 },
        { 708, -19, -10, 0 }, { 742, -22, -10, 0 }, { 808, -29, -11, 0 }, { 892, -31, -9, 0 }, { 1070, -24, -12, 0 } } },
        2, { { { 180, 1.2f, -22, -60 }, { 600, 1.0f, -30, -120 } } },
        0.05f, 8.0f, 3.0f, 0.143f, 1.0f };
    return p;
}

// Rin (the bowl bell struck in temples and at home altars), from a struck meditation bowl: 703 Hz strongest over a
// 229 Hz partial, both beating, the highs dying faster.
inline const DrumPiece& rin() {
    static const DrumPiece p{ "rin", 9, { {
        { 229, -10, -4, 0 }, { 230.2, -16, -4, 0 }, { 703, 0, -11, 0 }, { 705, -10, -11, 0 }, { 934, -34, -12, 0 },
        { 1357, -30, -16, 0 }, { 1408, -26, -20, 0 }, { 1948, -32, -27, 0 }, { 2700, -38, -35, 0 } } },
        1, { { { 3200, 0.8f, -26, -900 } } },
        0.05f, 0.5f, 3.0f, 0.166f, 1.0f };
    return p;
}

// One stroke: decaying (and on heads, sliding) modes as complex rotations, and decaying resonant noise bands.
class DrumVoice {
public:
    bool active = false; int tag = -1; uint32_t age = 0;
    void start(const DrumPiece& p, float vel, double rate, uint32_t stamp, uint32_t seed, int tag_, float bright, float pan_) {
        sr = rate; active = true; age = stamp; tag = tag_; pc = &p; t = 0; pan = pan_;
        rng.seed(seed * 2654435761u + 17);
        std::normal_distribution<float> nd(0, 1);
        const float amp0 = p.level * std::pow(std::max(0.02f, vel), 1.25f);
        const float tilt = p.bright * (vel - 0.8f) + bright;
        const float base = p.modes[0].hz;
        glideAmt = vel * vel; nM = 0;
        for (int k = 0; k < p.nModes; k++) {
            const auto& m = p.modes[(size_t)k];
            const float hz = m.hz * std::pow(2.0f, nd(rng) * p.vary / 1200.0f);
            if (hz > sr * 0.45) continue;
            const float db = m.db + tilt * std::log2(std::max(1.0f, hz / base)) + nd(rng) * 0.8f;
            const size_t i = (size_t)nM++;
            hzK[i] = hz; glideK[i] = m.glide;
            a[i] = amp0 * std::pow(10.0f, db / 20.0f);
            dec[i] = std::pow(10.0, m.decay / 20.0 / sr);
            const double ph = std::uniform_real_distribution<double>(0, 6.283)(rng) * 0.15;   // heads start nearly in phase
            re[i] = a[i] * std::cos(ph); im[i] = a[i] * std::sin(ph);
        }
        nN = 0;
        for (int k = 0; k < p.nNoise; k++) {
            const auto& z = p.noise[(size_t)k];
            if (z.hz > sr * 0.45) continue;
            const size_t i = (size_t)nN++;
            bp[i].bandpass(z.hz, z.q, sr);
            na[i] = amp0 * std::pow(10.0f, (z.db + tilt * std::log2(std::max(1.0f, z.hz / base))) / 20.0f);
            nd_[i] = (float)std::pow(10.0, z.decay / 20.0 / sr);
        }
        attack = std::max(1, (int)(p.attackMs * 0.001 * sr));
        // the Tone knob tilts the spectrum without changing the stroke's loudness: rescale to the energy the stroke
        // has with the knob at 0 (noise bands weighted by their bandwidth)
        if (bright != 0) {
            const float tilt0 = p.bright * (vel - 0.8f);
            double e0 = 0, e1 = 0;
            for (int k = 0; k < p.nModes; k++) {
                const auto& m = p.modes[(size_t)k]; const double oct = std::log2(std::max(1.0f, m.hz / base));
                e0 += std::pow(10.0, (m.db + tilt0 * oct) / 10.0); e1 += std::pow(10.0, (m.db + (tilt0 + bright) * oct) / 10.0);
            }
            for (int k = 0; k < p.nNoise; k++) {
                const auto& z = p.noise[(size_t)k]; const double oct = std::log2(std::max(1.0f, z.hz / base)), bw = z.hz / z.q / sr;
                e0 += bw * std::pow(10.0, (z.db + tilt0 * oct) / 10.0); e1 += bw * std::pow(10.0, (z.db + (tilt0 + bright) * oct) / 10.0);
            }
            const float g = e1 > 0 ? (float)std::sqrt(e0 / e1) : 1.0f;
            for (int k = 0; k < nM; k++) { re[(size_t)k] *= g; im[(size_t)k] *= g; a[(size_t)k] *= g; }
            for (int k = 0; k < nN; k++) na[(size_t)k] *= g;
        }
    }
    void kill() { active = false; tag = -1; }
    void choke() { chokeRate = (float)std::pow(10.0, -300.0 / 20.0 / sr); }   // a re-struck dish or a hand on the head

    void render(float* L, float* R, int n) {
        if (!active) return;
        std::fill(buf.begin(), buf.begin() + n, 0.0f);
        double peak = 0;
        // modes: the slide is updated every 16 samples
        for (int k = 0; k < nM; k++) {
            double x = re[(size_t)k], y = im[(size_t)k];
            const double d = dec[(size_t)k] * chokeRate;
            for (int s = 0; s < n; s += 16) {
                const int c = std::min(16, n - s);
                const double tt = (t + s) / sr;
                const double cents = glideK[(size_t)k] * glideAmt * std::exp(-tt / pc->glideTau);
                const double w = 2 * 3.141592653589793 * hzK[(size_t)k] * std::pow(2.0, cents / 1200.0) / sr;
                const double rc = d * std::cos(w), rs = d * std::sin(w);
                for (int i = 0; i < c; i++) { buf[(size_t)(s + i)] += (float)y; const double nx = x * rc - y * rs; y = x * rs + y * rc; x = nx; }
            }
            re[(size_t)k] = x; im[(size_t)k] = y; peak = std::max(peak, std::sqrt(x * x + y * y));
        }
        std::uniform_real_distribution<float> u(-1, 1);
        for (int k = 0; k < nN; k++) {
            float g = na[(size_t)k]; const float d = nd_[(size_t)k] * chokeRate;
            for (int i = 0; i < n; i++) { buf[(size_t)i] += bp[(size_t)k].tick(u(rng)) * g; g *= d; }
            na[(size_t)k] = g; peak = std::max(peak, (double)g);
        }
        const float gl = std::sqrt(0.5f * (1 - pan)), gr = std::sqrt(0.5f * (1 + pan));
        for (int i = 0; i < n; i++) {
            const float env = t + i < attack ? (float)(t + i) / (float)attack : 1.0f;
            const float v = buf[(size_t)i] * env;
            L[i] += v * gl * 1.41421f; R[i] += v * gr * 1.41421f;
        }
        t += n;
        if (peak < 2e-6 && t > attack) kill();
    }
private:
    const DrumPiece* pc = nullptr;
    double sr = 48000; long t = 0; int attack = 1; float pan = 0, glideAmt = 1, chokeRate = 1;
    int nM = 0, nN = 0;
    std::array<float, 24> hzK{}, glideK{}, a{};
    std::array<double, 24> dec{}, re{}, im{};
    std::array<Biquad, 12> bp; std::array<float, 12> na{}, nd_{};
    std::array<float, 256> buf{};
    std::minstd_rand rng{ 1 };
};

// What a key does: which piece, how hard relative to the key's velocity, and whether it rolls.
enum class Roll { None, Double, Katarai, Mororai };
struct DrumKey { const DrumPiece* piece; float velScale; Roll roll; const char* label; float pan; };

struct DrumSettings {
    float bright = 0.0f;   // dB/oct (tone)
    float rollSpeed = 1.0f;
};

// A kit of struck instruments, one key per stroke or roll (keys repeat every octave). Rolls run while the key is held:
// katarai, one stick accelerating from slow strokes to a fast roll; mororai, both sticks alternating, accelerating;
// a double stroke is the shōko's two quick strokes (the sticks ~55 ms apart, as measured).
class Drums {
public:
    DrumSettings set;
    std::atomic<int> lastKey{ -1 };
    std::atomic<uint32_t> soundingMask{ 0 };   // which of the 12 keys sound right now

    void prepare(double rate, const std::array<DrumKey, 12>& keyMap) { sr = rate; map = &keyMap; for (auto& v : voices) v.kill(); for (auto& r : rolls) r.on = false; }
    void noteOn(int key, float vel) {
        const int k = ((key % 12) + 12) % 12; const auto& dk = (*map)[(size_t)k];
        if (!dk.piece) return;
        lastKey.store(k);
        strike(k, vel);
        auto& r = rolls[(size_t)k];
        r.on = dk.roll != Roll::None; r.held = true; r.vel = vel; r.count = 1; r.side = 1;
        r.next = dk.roll == Roll::Double ? 0.055 : dk.roll == Roll::Katarai ? 0.30 : 0.16;
        r.wait = (long)(r.next * sr / set.rollSpeed);
    }
    void noteOff(int key) { const int k = ((key % 12) + 12) % 12; rolls[(size_t)k].held = false; }
    void allOff() { for (auto& r : rolls) { r.held = false; r.on = false; } }
    bool busy() const { for (auto& v : voices) if (v.active) return true; return false; }

    void render(float* L, float* R, int n) {
        int done = 0;
        while (done < n) {
            // run up to the next roll stroke
            int c = std::min(256, n - done);
            for (auto& r : rolls) if (r.on && r.wait < c) c = std::max(1, (int)r.wait);
            uint32_t mask = 0;
            for (auto& v : voices) if (v.active) { v.render(L + done, R + done, c); if (v.active) mask |= 1u << v.tag; }
            soundingMask.store(mask);
            for (int k = 0; k < 12; k++) {
                auto& r = rolls[(size_t)k]; if (!r.on) continue;
                r.wait -= c;
                if (r.wait > 0) continue;
                const auto& dk = (*map)[(size_t)k];
                if (dk.roll == Roll::Double) { if (r.count < 2) { r.side = -r.side; strike(k, r.vel * 0.85f); r.count++; } r.on = false; continue; }
                if (!r.held) { r.on = false; continue; }
                // accelerate: each gap shorter than the last, down to the fastest roll
                const double fastest = dk.roll == Roll::Katarai ? 0.065 : 0.055;
                r.next = std::max(fastest, r.next * (dk.roll == Roll::Katarai ? 0.86 : 0.88));
                r.side = dk.roll == Roll::Mororai ? -r.side : r.side;
                const float accent = dk.roll == Roll::Mororai ? (r.side > 0 ? 1.0f : 0.82f) : 1.0f;
                strike(k, r.vel * accent * (0.92f + 0.08f * (float)std::min(1.0, 0.2 / r.next)), r.side);
                r.count++;
                r.wait = (long)(r.next * sr / set.rollSpeed);
            }
            done += c;
        }
    }
private:
    void strike(int k, float vel, int side = 1) {
        const auto& dk = (*map)[(size_t)k];
        DrumVoice* best = nullptr;
        for (auto& v : voices) if (!v.active) { best = &v; break; }
        if (!best) { best = &voices[0]; for (auto& v : voices) if (v.age < best->age) best = &v; }
        // a dish or clapper struck again stops ringing; drum heads ring on under the next stroke
        if (dk.piece == &shoko() || dk.piece == &shakubyoshi()) for (auto& v : voices) if (v.active && v.tag == k) v.choke();
        const float pan = dk.pan + (side < 0 ? -0.06f : 0.0f);
        best->start(*dk.piece, std::clamp(vel * dk.velScale, 0.0f, 1.0f), sr, ++stamp, stamp * 7919u + (uint32_t)k, k, set.bright, pan);
    }
    struct RollState { bool on = false, held = false; float vel = 1; int count = 0, side = 1; double next = 0.2; long wait = 0; };
    const std::array<DrumKey, 12>* map = nullptr;
    double sr = 48000;
    std::array<DrumVoice, 32> voices;
    std::array<RollState, 12> rolls;
    uint32_t stamp = 0;
};

// The court drum kit. MPK mini pads 1-8 (C1-G1) are the first eight; keys repeat every octave.
inline const std::array<DrumKey, 12>& courtKit() {
    static const std::array<DrumKey, 12> k{ {
        { &tsuridaiko(), 1.0f, Roll::None, "Tsuridaiko, right stick (strong)", 0.0f },
        { &tsuridaiko(), 0.45f, Roll::None, "Tsuridaiko, left stick (soft)", 0.0f },
        { &kakko(), 1.0f, Roll::None, "Kakko, sei (single stroke)", -0.25f },
        { &kakko(), 0.8f, Roll::Katarai, "Kakko, katarai (one-stick roll, hold)", -0.25f },
        { &kakko(), 0.85f, Roll::Mororai, "Kakko, mororai (two-stick roll, hold)", -0.25f },
        { &shoko(), 1.0f, Roll::None, "Shoko, single stroke", 0.3f },
        { &shoko(), 0.9f, Roll::Double, "Shoko, double stroke", 0.3f },
        { &sanNoTsuzumi(), 1.0f, Roll::None, "San-no-tsuzumi", -0.15f },
        { &shakubyoshi(), 1.0f, Roll::None, "Shakubyoshi (clappers)", 0.1f },
        { &sanNoTsuzumi(), 0.85f, Roll::Mororai, "San-no-tsuzumi, roll (hold)", -0.15f },
        { &kakko(), 0.5f, Roll::None, "Kakko, soft stroke", -0.25f },
        { &shoko(), 0.5f, Roll::None, "Shoko, soft stroke", 0.3f } } };
    return k;
}

// The festival taiko kit.
inline const std::array<DrumKey, 12>& taikoKit() {
    static const std::array<DrumKey, 12> k{ {
        { &odaiko(), 1.0f, Roll::None, "Odaiko, don (strong)", 0.0f },
        { &odaiko(), 0.45f, Roll::None, "Odaiko, soft", 0.0f },
        { &nagado(), 1.0f, Roll::None, "Nagado, don (centre)", -0.2f },
        { &kaRim(), 1.0f, Roll::None, "Nagado, ka (rim)", -0.2f },
        { &shime(), 1.0f, Roll::None, "Shime, ten", 0.25f },
        { &shime(), 0.5f, Roll::None, "Shime, tsu (soft)", 0.25f },
        { &shime(), 0.8f, Roll::Mororai, "Shime, roll (hold)", 0.25f },
        { &odaiko(), 0.7f, Roll::Mororai, "Odaiko, roll (hold)", 0.0f },
        { &nagado(), 0.9f, Roll::Double, "Nagado, flam", -0.2f },
        { &nagado(), 0.5f, Roll::None, "Nagado, soft", -0.2f },
        { &kaRim(), 0.6f, Roll::None, "Ka, soft", -0.2f },
        { &shime(), 0.75f, Roll::Double, "Shime, double", 0.25f } } };
    return k;
}

// The temple kit: three great bells and the rin.
inline const std::array<DrumKey, 12>& templeKit() {
    static const std::array<DrumKey, 12> k{ {
        { &bonshoTodaiji(), 1.0f, Roll::None, "Bonsho, Todai-ji", 0.0f },
        { &bonshoTodaiji(), 0.5f, Roll::None, "Bonsho, Todai-ji (soft)", 0.0f },
        { &bonshoKenchoji(), 1.0f, Roll::None, "Bonsho, Kencho-ji", -0.15f },
        { &bonshoKenchoji(), 0.5f, Roll::None, "Bonsho, Kencho-ji (soft)", -0.15f },
        { &bonshoSensoji(), 1.0f, Roll::None, "Bonsho, Senso-ji", 0.15f },
        { &bonshoSensoji(), 0.5f, Roll::None, "Bonsho, Senso-ji (soft)", 0.15f },
        { &rin(), 1.0f, Roll::None, "Rin", 0.25f },
        { &rin(), 0.5f, Roll::None, "Rin (soft)", 0.25f },
        { &rin(), 0.8f, Roll::Double, "Rin, double", 0.25f },
        { &bonshoTodaiji(), 0.75f, Roll::None, "Bonsho, Todai-ji (medium)", 0.0f },
        { &bonshoKenchoji(), 0.75f, Roll::None, "Bonsho, Kencho-ji (medium)", -0.15f },
        { &rin(), 0.75f, Roll::None, "Rin (medium)", 0.25f } } };
    return k;
}

} // namespace gk
