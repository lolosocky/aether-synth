// LGN sampler engine: plays real recordings for LGN Strings, Woodwinds, Mallets, Bass and the pianos in LGN Keys.
// (LGN Brass has its own copy of this engine, which this one grew out of.)
//
// Each zone is one recording: an instrument, an articulation, its measured root pitch, a dynamic layer and a round
// robin. Three kinds:
//   Loop  sustains loop seamlessly while held (the crossfade is baked into the sample), then cross into the
//         recording's own ending on release, so the note stops the way the player stopped it
//   Hold  plays while held (a struck or plucked note rings out naturally) and is damped on release
//   Shot  plays through whatever the key does (stabs, spiccato)
//
// Played like a keyboard: every key sounds. With Fold on, a key outside an instrument's recorded range is moved by
// octaves into it, so the lowest and highest keys never stretch a recording into a sound the instrument can't make.
#pragma once
#include "Common.h"
#include <memory>
#include <random>
#include <string>
#include <vector>

namespace lgn {

namespace smp { enum Kind { Loop, Hold, Shot }; }

struct SamplerZone {
    int inst = 0, art = 0, note = 60, layer = 0, layers = 1, rr = 0, kind = smp::Loop;
    double root = 60;
    int loopStart = -1, loopEnd = -1, bodyLen = -1;
    double sr = 44100;
    std::shared_ptr<const std::vector<int16_t>> pcm;   // 16-bit stereo, interleaved
    int frames = 0;
    int length() const { return frames; }
    void setAudio(const float* l, const float* r, int n) {
        auto v = std::make_shared<std::vector<int16_t>>((size_t)n * 2);
        for (int i = 0; i < n; i++) {
            (*v)[(size_t)(2 * i)] = (int16_t)std::lrint(clampv((double)l[i], -1.0, 1.0) * 32767.0);
            (*v)[(size_t)(2 * i + 1)] = (int16_t)std::lrint(clampv((double)r[i], -1.0, 1.0) * 32767.0);
        }
        pcm = std::move(v); frames = n;
    }
};

// All the zones, looked up by instrument, articulation, note, velocity and round robin.
class SamplerLibrary {
public:
    int numInsts = 1, numArts = 1;
    std::vector<std::vector<int>> fallback;   // per articulation: what to play instead when an instrument lacks it
    std::vector<SamplerZone> zones;
    void index() {
        byArt.assign((size_t)(numInsts * numArts), {});
        for (int i = 0; i < (int)zones.size(); i++) {
            const auto& z = zones[(size_t)i];
            if (z.inst >= 0 && z.inst < numInsts && z.art >= 0 && z.art < numArts && z.length() > 8 && z.pcm)
                byArt[(size_t)(z.inst * numArts + z.art)].push_back(i);
        }
        // each instrument's recorded range, over every articulation
        lo.assign((size_t)numInsts, 127); hi.assign((size_t)numInsts, 0);
        for (const auto& z : zones) if (z.inst >= 0 && z.inst < numInsts && z.pcm) { lo[(size_t)z.inst] = std::min(lo[(size_t)z.inst], z.note); hi[(size_t)z.inst] = std::max(hi[(size_t)z.inst], z.note); }
    }
    bool has(int inst, int art) const { return inst >= 0 && inst < numInsts && art >= 0 && art < numArts && !byArt[(size_t)(inst * numArts + art)].empty(); }
    bool hasInst(int inst) const { for (int a = 0; a < numArts; a++) if (has(inst, a)) return true; return false; }
    // the articulation actually played: a missing one falls back through its list, then to anything recorded
    int resolve(int inst, int art) const {
        if (has(inst, art)) return art;
        if (art >= 0 && art < (int)fallback.size()) for (int f : fallback[(size_t)art]) if (has(inst, f)) return f;
        for (int a = 0; a < numArts; a++) if (has(inst, a)) return a;
        return art;
    }
    void range(int inst, int& l, int& h) const {
        if (inst < 0 || inst >= (int)lo.size() || lo[(size_t)inst] > hi[(size_t)inst]) { l = 36; h = 84; return; }
        l = lo[(size_t)inst]; h = hi[(size_t)inst];
    }
    // velocity 0..1 picks the dynamic layer; rr counts up per note
    const SamplerZone* find(int inst, int art, int note, double vel, unsigned rr) const {
        art = resolve(inst, art);
        if (!has(inst, art)) return nullptr;
        const auto& list = byArt[(size_t)(inst * numArts + art)];
        double bestD = 1e9; int bestNote = -1;
        for (int i : list) {
            const auto& z = zones[(size_t)i];
            const double d = std::abs(z.note - note) + (z.note > note ? 0.01 : 0.0);   // ties: the one below
            if (d < bestD) { bestD = d; bestNote = z.note; }
        }
        int layers = 1; for (int i : list) if (zones[(size_t)i].note == bestNote) layers = std::max(layers, zones[(size_t)i].layers);
        const int want = clampv((int)(vel * layers), 0, layers - 1);
        int bestLayer = -1, bl = 1 << 20;
        for (int i : list) { const auto& z = zones[(size_t)i]; if (z.note == bestNote && std::abs(z.layer - want) < bl) { bl = std::abs(z.layer - want); bestLayer = z.layer; } }
        const SamplerZone* pick[16]; int n = 0;
        for (int i : list) { const auto& z = zones[(size_t)i]; if (z.note == bestNote && z.layer == bestLayer && n < 16) pick[n++] = &z; }
        return n ? pick[rr % (unsigned)n] : nullptr;
    }
private:
    std::vector<std::vector<int>> byArt;
    std::vector<int> lo, hi;
};

// One member of what a key plays: an instrument, an octave shift, a level and a place in the stereo field.
// art >= 0 plays that articulation whatever the panel says (a section mixing bowed and plucked players).
struct SamplerMember { int inst = 0; int octave = 0; double gainDb = 0, pan = 0, delayMs = 0, detuneCents = 0; int art = -1; };

struct SamplerSettings {
    int art = 0;
    std::vector<SamplerMember> members{ SamplerMember{} };
    double attackMs = 1, releaseMs = 600;
    double velSens = 0.6;
    bool legato = false; double glideMs = 90;
    double scoop = 0, fall = 0, vibrato = 0;   // 0..1
    double humanize = 0.3;
    double tuneCents = 0;
    bool fold = true;                         // keys outside an instrument's range move by octaves into it
    double tremolo = 0, tremRate = 5.5;       // amplitude wobble (a vibraphone's motor), 0..1 and Hz
};

class SamplerEngine {
public:
    static constexpr int kVoices = 96;
    void setLibrary(std::shared_ptr<const SamplerLibrary> l) { lib = std::move(l); }
    std::shared_ptr<const SamplerLibrary> library() const { return lib; }
    void prepare(double sampleRate) { sr = sampleRate; tremBuf.reserve(16384); reset(); }
    void reset() { for (auto& v : voices) v.active = false; held.fill(false); heldCount = 0; sustainPedal = false; lastNote = -1; tremPh = 0; }
    void set(const SamplerSettings& s) { st = s; }
    void setBend(double semis) { bend = semis; }
    void setExpression(double e) { expr = clampv(e, 0.0, 1.0); }
    void setPedal(bool down) {
        sustainPedal = down;
        if (!down) for (auto& v : voices) if (v.active && v.pedalHeld) { v.pedalHeld = false; release(v); }
    }

    void noteOn(int note, double vel) {
        if (!lib) return;
        const bool legatoMove = st.legato && heldCount > 0 && lastNote >= 0;
        if (!held[(size_t)(note & 127)]) { held[(size_t)(note & 127)] = true; heldCount++; }
        if (legatoMove) {
            for (auto& v : voices) if (v.active && !v.releasing && v.note == lastNote) {
                v.glideFrom = v.glideOffset; v.glideTarget = v.glideOffset + (note - lastNote); v.glideT = 0; v.gliding = true;
                v.fadeOut = true; v.fadeRate = 1.0 / std::max(1.0, st.glideMs * 1.4 * 0.001 * sr); v.note = -1000;
            }
            startNote(note, lastVel, true);
        } else {
            // the same key again on a ringing struck note: damp the old one quickly, like a re-strike
            for (auto& v : voices) if (v.active && !v.releasing && v.keyNote == note && v.zone->kind != smp::Loop) { v.releasing = true; v.relMul = std::exp(std::log(1e-4) / (0.06 * sr)); }
            lastVel = vel;
            startNote(note, vel, false);
        }
        lastNote = note;
    }
    void noteOff(int note) {
        if (held[(size_t)(note & 127)]) { held[(size_t)(note & 127)] = false; heldCount--; }
        if (st.legato && note == lastNote && heldCount > 0) {
            int back = -1; for (int k = 127; k >= 0; k--) if (held[(size_t)k]) { back = k; break; }
            if (back >= 0) {
                for (auto& v : voices) if (v.active && !v.releasing && v.note == note) {
                    v.glideFrom = v.glideOffset; v.glideTarget = v.glideOffset + (back - note); v.glideT = 0; v.gliding = true;
                    v.fadeOut = true; v.fadeRate = 1.0 / std::max(1.0, st.glideMs * 1.4 * 0.001 * sr); v.note = -1000;
                }
                startNote(back, lastVel, true); lastNote = back; return;
            }
        }
        for (auto& v : voices) if (v.active && !v.releasing && v.note == note) {
            if (sustainPedal) v.pedalHeld = true; else release(v);
        }
        if (heldCount == 0) lastNote = -1;
    }
    void allOff() { for (auto& v : voices) if (v.active) release(v); held.fill(false); heldCount = 0; lastNote = -1; }

    void process(float* L, float* R, int n) {
        for (int i = 0; i < n; i++) { L[i] = 0; R[i] = 0; }
        if (!lib) return;
        // at least half a millisecond: recordings are trimmed to the strike and can start mid-wave, which would click
        const double atk = 1.0 / std::max(1.0, std::max(st.attackMs, 0.5) * 0.001 * sr);
        const double xr = 1.0 / std::max(1.0, 0.05 * sr);
        const double glideDur = std::max(1.0, st.glideMs * 0.001 * sr);
        const double exprGain = 0.18 + 0.82 * expr;
        // tremolo: one shared motor, like a vibraphone's fans (all notes pulse together)
        std::vector<double>& trem = tremBuf; if (trem.size() < (size_t)n) trem.resize((size_t)n);
        const double tdep = clampv(st.tremolo, 0.0, 1.0) * 0.85;
        for (int i = 0; i < n; i++) {
            tremPh += st.tremRate / sr; if (tremPh >= 1) tremPh -= 1;
            trem[(size_t)i] = 1.0 - tdep * (0.5 - 0.5 * std::cos(2 * kPi * tremPh));
        }
        for (auto& v : voices) {
            if (!v.active) continue;
            const SamplerZone& z = *v.zone;
            const int len = z.length();
            const double baseStep = z.sr / sr;
            for (int i = 0; i < n; i++) {
                if (v.delay > 0) { v.delay--; continue; }
                double semis = v.pitchOffset() + bend;
                if (v.gliding) {
                    v.glideT += 1.0 / glideDur;
                    const double t = std::min(1.0, v.glideT), s = t * t * (3 - 2 * t);
                    v.glideOffset = v.glideFrom + (v.glideTarget - v.glideFrom) * s;
                    if (t >= 1) v.gliding = false;
                }
                if (v.scoopAmt > 0) { v.scoopT += 1.0 / (0.09 * sr); const double t = std::min(1.0, v.scoopT); semis -= v.scoopAmt * (1 - t) * (1 - t); if (t >= 1) v.scoopAmt = 0; }
                if (v.falling) { v.fallT = std::min(1.6, v.fallT + 1.0 / (0.42 * sr)); semis -= 12 * v.fallDepth * v.fallT * v.fallT; }
                if (v.vibDepth > 0) {
                    v.age += 1.0 / sr;
                    const double onset = clampv((v.age - 0.3) / 0.6, 0.0, 1.0);
                    v.vibPh += 2 * kPi * 5.4 / sr; if (v.vibPh > 2 * kPi) v.vibPh -= 2 * kPi;
                    semis += v.vibDepth * 0.3 * onset * std::sin(v.vibPh);
                }
                const double step = baseStep * std::exp2(semis / 12.0);
                if (v.env < 1 && !v.releasing && !v.fadeOut) v.env = std::min(1.0, v.env + (v.legatoIn ? v.legatoRate : atk));
                if (v.fadeOut) { v.env -= v.fadeRate; if (v.env <= 0) { v.active = false; break; } }
                if (v.releasing) { v.relEnv *= v.relMul; if (v.relEnv < 1e-4) { v.active = false; break; } }
                double sL, sR;
                read(z, v.pos, sL, sR);
                if (v.inTail >= 0) {
                    double tL, tR; read(z, v.tailPos, tL, tR);
                    const double a = std::min(1.0, v.inTail);
                    sL = sL * (1 - a) + tL * a; sR = sR * (1 - a) + tR * a;
                    v.inTail += xr; v.tailPos += step;
                    if (v.tailPos >= len - 2) { v.active = false; break; }
                }
                const double g = v.gain * v.env * v.relEnv * exprGain * trem[(size_t)i];
                L[i] += (float)(sL * g * v.panL); R[i] += (float)(sR * g * v.panR);
                if (v.inTail < 1) {
                    v.pos += step;
                    if (z.kind == smp::Loop && z.loopEnd > z.loopStart && z.loopStart > 0) {
                        if (v.pos >= z.loopEnd) v.pos -= (z.loopEnd - z.loopStart);
                    } else if (v.pos >= len - 2) { v.active = false; break; }
                }
                if (v.falling && v.fallT > 0.7) v.relEnv *= 1.0 - 30.0 / sr;
            }
        }
        double pk = 0; for (int i = 0; i < n; i++) pk = std::max(pk, (double)std::max(std::abs(L[i]), std::abs(R[i])));
        level = pk;
    }

    int activeVoices() const { int c = 0; for (auto& v : voices) c += v.active; return c; }
    void sounding(std::array<float, 128>& out) const {
        out.fill(0);
        for (auto& v : voices) if (v.active && v.keyNote >= 0 && v.keyNote < 128) out[(size_t)v.keyNote] = std::max(out[(size_t)v.keyNote], (float)(v.env * v.relEnv));
    }
    // the note an instrument actually plays for a key (after the octave shift and folding)
    int playedNote(int inst, int n) const {
        if (!st.fold || !lib) return n;
        int lo, hi; lib->range(inst, lo, hi);
        if (hi - lo < 11) return n;   // less than an octave recorded: nothing sensible to fold into
        while (n < lo - 1) n += 12;
        while (n > hi + 2) n -= 12;
        return n;
    }
    double level = 0;

private:
    struct Voice {
        bool active = false, releasing = false, pedalHeld = false, fadeOut = false, gliding = false, falling = false, legatoIn = false;
        int note = -1, keyNote = -1; const SamplerZone* zone = nullptr;
        double pos = 0, tailPos = 0, inTail = -1;
        double semis = 0, gain = 1, panL = 1, panR = 1, env = 0, relEnv = 1, relMul = 1, fadeRate = 0, legatoRate = 0;
        double glideOffset = 0, glideFrom = 0, glideTarget = 0, glideT = 0;
        double scoopAmt = 0, scoopT = 0, fallT = 0, fallDepth = 0, vibDepth = 0, vibPh = 0, age = 0;
        int delay = 0; uint64_t order = 0;
        double pitchOffset() const { return semis + glideOffset; }
    };
    std::array<Voice, kVoices> voices{};
    std::shared_ptr<const SamplerLibrary> lib;
    SamplerSettings st; double sr = 44100, bend = 0, expr = 1, tremPh = 0; uint64_t counter = 0;
    std::array<bool, 128> held{}; int heldCount = 0; bool sustainPedal = false; int lastNote = -1; double lastVel = 0.8;
    std::array<unsigned, 128> rrCount{};
    std::vector<double> tremBuf;
    std::mt19937 rng{ 1234 }; std::uniform_real_distribution<double> uni{ -1.0, 1.0 };

    static void read(const SamplerZone& z, double pos, double& l, double& r) {
        const int len = z.length();
        const int i1 = (int)pos; const double t = pos - i1;
        const int16_t* d = z.pcm->data();
        auto herm = [&](int c) {
            auto at = [&](int k) { return (double)d[(size_t)(2 * clampv(k, 0, len - 1) + c)]; };
            const double y0 = at(i1 - 1), y1 = at(i1), y2 = at(i1 + 1), y3 = at(i1 + 2);
            const double c1 = 0.5 * (y2 - y0), c2 = y0 - 2.5 * y1 + 2 * y2 - 0.5 * y3, c3 = 0.5 * (y3 - y0) + 1.5 * (y1 - y2);
            return (((c3 * t + c2) * t + c1) * t + y1) * (1.0 / 32768.0);
        };
        l = herm(0); r = herm(1);
    }

    Voice& freeVoice() {
        for (auto& v : voices) if (!v.active) return v;
        Voice* best = nullptr;
        for (auto& v : voices) if (v.releasing && (!best || v.relEnv < best->relEnv)) best = &v;
        if (!best) for (auto& v : voices) if (!best || v.order < best->order) best = &v;
        return *best;
    }

    void release(Voice& v) {
        if (v.releasing) return;
        const SamplerZone& z = *v.zone;
        if (z.kind == smp::Shot && !v.legatoIn) return;
        v.releasing = true;
        const double relS = std::max(0.02, st.releaseMs * 0.001);
        v.relMul = std::exp(std::log(1e-4) / (relS * sr * (z.kind == smp::Loop ? 1.6 : 1.0)));
        if (z.kind == smp::Loop && z.bodyLen > 0 && z.bodyLen < z.length() - 16) { v.inTail = 0; v.tailPos = z.bodyLen; }
        if (st.fall > 0.01 && z.kind == smp::Loop) { v.falling = true; v.fallT = 0; v.fallDepth = st.fall; }
    }

    void startNote(int note, double vel, bool legato) {
        int i = 0;
        for (const auto& m : st.members) {
            int n = note + 12 * m.octave;
            n = playedNote(m.inst, n);
            if (n < 0 || n > 127) continue;
            const int art = m.art >= 0 ? m.art : st.art;
            const SamplerZone* z = lib->find(m.inst, art, n, vel, rrCount[(size_t)(n & 127)] + (unsigned)i);
            if (!z) continue;
            Voice& v = freeVoice();
            v = Voice{};
            v.active = true; v.zone = z; v.note = note; v.keyNote = note; v.order = ++counter;
            const double hum = st.humanize;
            const double detune = m.detuneCents + (st.members.size() > 1 ? hum * 6 * uni(rng) : hum * 2 * uni(rng));
            v.semis = n - z->root + (st.tuneCents + detune) / 100.0;
            const double velGain = dbToGain(-st.velSens * 14 * (1 - clampv(vel, 0.0, 1.0)));
            v.gain = dbToGain(m.gainDb) * velGain;
            const double p = clampv(m.pan, -1.0, 1.0);
            v.panL = std::cos((p + 1) * kPi / 4) * std::sqrt(2.0); v.panR = std::sin((p + 1) * kPi / 4) * std::sqrt(2.0);
            v.delay = (int)((m.delayMs + (st.members.size() > 1 ? hum * 12 * (0.5 + 0.5 * uni(rng)) : 0)) * 0.001 * sr);
            if (legato) {
                v.pos = std::min((double)z->length() * 0.5, 0.1 * z->sr);
                if (z->kind == smp::Loop && z->loopEnd > 0) v.pos = std::min(v.pos, (double)z->loopStart);
                if (z->kind != smp::Loop) v.pos = 0;   // a plucked or struck note has no sustain to skip into
                v.legatoIn = true; v.legatoRate = 1.0 / std::max(1.0, st.glideMs * 0.001 * sr); v.env = 0;
                v.glideFrom = (double)(lastNote - note); v.glideOffset = v.glideFrom; v.glideTarget = 0; v.gliding = true; v.delay = 0;
            } else {
                v.env = 0.0;
                if (st.scoop > 0.01 && z->kind == smp::Loop) { v.scoopAmt = st.scoop * 2.5; v.scoopT = 0; }
            }
            v.vibDepth = z->kind == smp::Loop ? clampv(st.vibrato, 0.0, 1.0) : 0.0;
            i++;
        }
        rrCount[(size_t)(note & 127)]++;
    }
};

} // namespace lgn
