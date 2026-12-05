// Small preview instruments for LGN Progression (polyphonic keys, pad, pluck) and LGN Bassline (a gliding 808).
// They exist so the plugins can be heard while writing; the real sound comes from whatever the MIDI is dragged to.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace lgn {
constexpr double kTwoPi = 6.283185307179586;

class PreviewKeys {
public:
    enum Sound { Keys, Pad, Pluck, Off };
    void prepare(double sampleRate) { sr = sampleRate; for (auto& v : voices) v = {}; lpL = lpR = 0; }
    void setSound(int s) { sound = s; }
    void noteOn(int note, float vel) {
        if (sound == Off) return;
        Voice* pick = nullptr;
        for (auto& v : voices) if (!v.active) { pick = &v; break; }
        if (!pick) { pick = &voices[0]; for (auto& v : voices) if (v.age > pick->age) pick = &v; }
        *pick = {};
        pick->active = true; pick->note = note; pick->vel = vel; pick->held = true;
        pick->hz = 440.0 * std::pow(2.0, (note - 69) / 12.0);
        pick->pan = 0.5 + 0.35 * std::sin(note * 1.7);
        pick->seed = (uint32_t)(note * 7919 + 1);
    }
    void noteOff(int note) { for (auto& v : voices) if (v.active && v.note == note && v.held) v.held = false; }
    void allOff() { for (auto& v : voices) v.held = false; }
    void kill() { for (auto& v : voices) v.active = false; }
    void process(float* L, float* R, int n) {
        const double dt = 1.0 / sr;
        for (auto& v : voices) {
            if (!v.active) continue;
            for (int i = 0; i < n; i++) {
                double s = 0;
                const double t = v.t;
                if (sound == Keys) {
                    // two-operator electric piano: a tine that fades into a warm body
                    const double idx = 1.6 * std::exp(-t * 6.0) + 0.25;
                    const double mod = std::sin(kTwoPi * v.ph * 1.0) * idx + std::sin(kTwoPi * v.ph * 14.0) * 0.08 * std::exp(-t * 30.0);
                    s = std::sin(kTwoPi * v.ph + mod);
                    v.env = v.held ? (t < 0.004 ? t / 0.004 : 0.35 + 0.65 * std::exp(-(t - 0.004) * 1.4)) : v.env * std::exp(-dt / 0.18);
                } else if (sound == Pad) {
                    double a = 0;
                    for (int k = 0; k < 3; k++) { double p = v.ph * (1.0 + (k - 1) * 0.0045); p -= std::floor(p); a += 2 * p - 1; }
                    s = a / 3;
                    const double target = v.held ? 1.0 : 0.0, rate = v.held ? 0.35 : 0.6;
                    v.env += (target - v.env) * (1 - std::exp(-dt / rate));
                } else {
                    double p = v.ph - std::floor(v.ph);
                    s = (2 * p - 1) * 0.6 + std::sin(kTwoPi * v.ph) * 0.4;
                    v.env = (t < 0.002 ? t / 0.002 : std::exp(-(t - 0.002) * 5.0)) * (v.held ? 1.0 : std::exp(-v.rel * 25.0));
                }
                // per-voice one-pole low-pass that opens with velocity (pad and pluck)
                if (sound != Keys) {
                    const double cut = sound == Pad ? 1400 + 1400 * v.vel : 600 + 5200 * v.vel * std::exp(-t * 4.0);
                    const double a = 1 - std::exp(-kTwoPi * cut / sr);
                    v.lp += (s - v.lp) * a; s = v.lp;
                }
                const double out = s * v.env * (0.25 + 0.75 * v.vel) * 0.16;
                L[i] += (float)(out * (1 - v.pan) * 1.4); R[i] += (float)(out * v.pan * 1.4);
                v.ph += v.hz * dt; if (v.ph > 1e6) v.ph -= 1e6;
                v.t += dt; if (!v.held) v.rel += dt;
            }
            v.age++;
            if (!v.held && (v.env < 1e-4 || v.rel > 4)) v.active = false;
        }
        // gentle bus low-pass and soft clip
        for (int i = 0; i < n; i++) { L[i] = (float)std::tanh(L[i]); R[i] = (float)std::tanh(R[i]); }
    }
private:
    struct Voice { bool active = false, held = false; int note = 0; float vel = 0; double hz = 0, ph = 0, t = 0, env = 0, rel = 0, lp = 0, pan = 0.5; int age = 0; uint32_t seed = 1; };
    std::array<Voice, 32> voices{};
    double sr = 48000, lpL = 0, lpR = 0; int sound = Keys;
};

// Mono 808: sine with a short pitch drop, drive, and true glide when notes overlap.
class Preview808 {
public:
    void prepare(double sampleRate) { sr = sampleRate; active = false; env = 0; }
    void set(double decaySec, double drive01, double glideSec) { decay = std::max(0.05, decaySec); drive = drive01; glideTime = std::max(0.005, glideSec); }
    void noteOn(int note, float v) {
        const double hz = 440.0 * std::pow(2.0, (note - 69) / 12.0);
        if (active && held && heldNote >= 0) {   // legato: glide, no retrigger
            target = hz; heldNote = note; return;
        }
        target = cur = hz; heldNote = note; held = true; active = true; vel = v; t = 0; env = 1; ph = 0.25;
    }
    void noteOff(int note) { if (note == heldNote) { held = false; heldNote = -1; } }
    void allOff() { held = false; heldNote = -1; }
    void kill() { active = false; env = 0; }
    void process(float* L, float* R, int n) {
        if (!active) return;
        const double dt = 1.0 / sr;
        const double g = 1 - std::exp(-dt / (glideTime / 3));
        const double k = 1 + drive * 7;
        for (int i = 0; i < n; i++) {
            cur += (target - cur) * g;
            const double drop = 1 + 0.9 * std::exp(-t * 38.0);
            ph += cur * drop * dt; ph -= std::floor(ph);
            double s = std::sin(kTwoPi * ph);
            s = std::tanh(s * k) / std::tanh(k);
            const double click = std::exp(-t * 400.0) * 0.3;
            const double out = (s + click * s) * env * (0.35 + 0.65 * vel) * 0.55;
            L[i] += (float)out; R[i] += (float)out;
            env *= held ? std::exp(-dt / (decay * 1.2)) : std::exp(-dt / 0.06);
            t += dt;
        }
        if (env < 1e-4) active = false;
    }
private:
    double sr = 48000, ph = 0, cur = 55, target = 55, env = 0, t = 0, decay = 1.2, drive = 0.3, glideTime = 0.08; float vel = 1;
    bool active = false, held = false; int heldNote = -1;
};
} // namespace lgn
