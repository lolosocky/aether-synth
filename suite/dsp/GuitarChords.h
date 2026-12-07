// Guitar chords for LGN Progression: real six-string shapes for any chord, and strum / picking patterns.
//
// Shapes: every way of fretting the chord inside a four-fret hand position (open strings allowed) is scored the way
// a guitarist would choose: the right bass note lowest, every important chord tone present (the fifth can go),
// four fingers or a barre, as many strings ringing as possible, near the chosen neck position, and close to the
// previous chord's shape so the hand moves little. Muted strings sit on the bass side (or the top string).
// Patterns: strums go down across all strings or up across the top ones, spread in time like a real hand; picking
// patterns (arpeggio, Travis) pluck single strings. Each string rings until it is hit again.
// Plain C++ (no JUCE), testable on its own.
#pragma once
#include "Theory.h"
#include <array>
#include <functional>
#include <random>
#include <string>

namespace lgn::theory {

constexpr int kGuitarOpen[6] = { 40, 45, 50, 55, 59, 64 };   // standard tuning, low E to high E

struct GuitarShape {
    std::array<int, 6> fret{ { -1, -1, -1, -1, -1, -1 } };   // -1 = muted
    bool valid() const { int n = 0; for (int f : fret) n += f >= 0; return n >= 3; }
    std::vector<int> notes() const { std::vector<int> o; for (int s = 0; s < 6; s++) if (fret[(size_t)s] >= 0) o.push_back(kGuitarOpen[s] + fret[(size_t)s]); return o; }
    std::vector<int> strings() const { std::vector<int> o; for (int s = 0; s < 6; s++) if (fret[(size_t)s] >= 0) o.push_back(s); return o; }
    int lowestFret() const { int m = 99; for (int f : fret) if (f > 0) m = std::min(m, f); return m == 99 ? 0 : m; }
    int highestFret() const { int m = 0; for (int f : fret) m = std::max(m, f); return m; }
    // "x32010" style (frets above 9 in brackets)
    std::string text() const {
        std::string s;
        for (int f : fret) { if (f < 0) s += 'x'; else if (f < 10) s += char('0' + f); else s += "(" + std::to_string(f) + ")"; }
        return s;
    }
};

enum class GuitarPosition { Open, Middle, High, count };
inline const char* const* guitarPositionNames() { static const char* n[] = { "Open", "Middle", "High" }; return n; }

namespace detail {
inline double shapeScore(const GuitarShape& sh, const std::vector<int>& required, const std::vector<int>& chordPcs, int bassPc, int third, double target, const GuitarShape* prev) {
    int sounding = 0, lowest = -1, fretted = 0, minF = 99, maxF = 0, opens = 0;
    std::array<int, 12> count{};
    for (int s = 0; s < 6; s++) {
        const int f = sh.fret[(size_t)s];
        if (f < 0) continue;
        sounding++;
        const int pc = pcOf(kGuitarOpen[s] + f);
        if (lowest < 0) lowest = pc;
        count[(size_t)pc]++;
        if (f > 0) { fretted++; minF = std::min(minF, f); maxF = std::max(maxF, f); } else opens++;
    }
    if (sounding < 3 || lowest != bassPc) return -1e9;
    for (int pc : required) if (!count[(size_t)pc]) return -1e9;
    for (int pc = 0; pc < 12; pc++) if (count[(size_t)pc] && std::find(chordPcs.begin(), chordPcs.end(), pc) == chordPcs.end()) return -1e9;
    // fingers: up to four fretted notes; more needs a barre across the lowest fret, which has to lie flat
    int fingers = fretted;
    if (fretted > 4) {
        int atMin = 0, first = -1;
        for (int s = 0; s < 6; s++) if (sh.fret[(size_t)s] == minF) { atMin++; if (first < 0) first = s; }
        fingers = fretted - atMin + 1;
        if (atMin < 2 || fingers > 4) return -1e9;
        for (int s = first; s < 6; s++) if (sh.fret[(size_t)s] >= 0 && sh.fret[(size_t)s] < minF) return -1e9;
    }
    double sc = sounding * 1.6;
    if (fretted) { const int span = maxF - minF; sc -= span >= 3 ? 1.2 : span == 2 ? 0.25 : 0.0; }
    const double avg = fretted ? (minF + maxF) * 0.5 : 0.0;
    sc -= (target < 3 ? 0.55 : 1.0) * std::abs(avg - target);
    // open strings: lovely in open position, odd high up the neck (a low open bass note is fine)
    for (int s = 0; s < 6; s++) if (sh.fret[(size_t)s] == 0) sc += maxF <= 3 ? (target < 3 ? 0.5 : -0.3) : minF <= 4 ? (s <= 1 ? 0.0 : -0.35) : (s <= 1 ? -0.2 : -0.9);
    if (third >= 0 && count[(size_t)third] > 1) sc -= 0.4 * (count[(size_t)third] - 1);
    sc -= 0.2 * fingers;
    if (prev && prev->valid()) {
        double move = 0; int k = 0;
        for (int s = 0; s < 6; s++) if (sh.fret[(size_t)s] > 0 && prev->fret[(size_t)s] > 0) { move += std::abs(sh.fret[(size_t)s] - prev->fret[(size_t)s]); k++; }
        sc -= 0.12 * move;
        const double pa = (prev->lowestFret() + prev->highestFret()) * 0.5;
        sc -= 0.18 * std::abs(avg - pa);
    }
    return sc;
}
}

// The best shape for a chord near a neck position (following the previous shape when given).
inline GuitarShape guitarShape(const Chord& c, GuitarPosition pos, const GuitarShape* prev = nullptr) {
    const auto iv = intervals(c);
    const auto pcsAll = pitchClasses(c);
    const int bass = bassPc(c);
    const int third = [&] { for (int i : iv) if (i == 3 || i == 4) return pcOf(c.root + i); return -1; }();
    // what has to be there: everything but the fifth (when there is more than a triad); with many tones, the 9th
    // goes before anything else when a 13th is there
    std::vector<int> req;
    for (int i : iv) if (!(i == 7 && iv.size() >= 4)) req.push_back(pcOf(c.root + i));
    if (req.size() > 5) req.erase(std::remove(req.begin(), req.end(), pcOf(c.root + 14)), req.end());
    if (std::find(req.begin(), req.end(), bass) == req.end()) req.push_back(bass);
    const double target = pos == GuitarPosition::Open ? 1.5 : pos == GuitarPosition::Middle ? 5.5 : 9.5;
    auto search = [&](const std::vector<int>& need) {
        GuitarShape best; double bestS = -1e8;
        for (int w = 1; w <= 12; w++) {   // the hand covers frets w..w+3
            std::array<std::vector<int>, 6> opts;
            for (int s = 0; s < 6; s++) {
                opts[(size_t)s].push_back(-1);
                if (std::find(pcsAll.begin(), pcsAll.end(), pcOf(kGuitarOpen[s])) != pcsAll.end()) opts[(size_t)s].push_back(0);
                for (int f = w; f <= w + 3; f++) if (std::find(pcsAll.begin(), pcsAll.end(), pcOf(kGuitarOpen[s] + f)) != pcsAll.end()) opts[(size_t)s].push_back(f);
            }
            GuitarShape sh;
            std::function<void(int, bool)> rec = [&](int s, bool started) {
                if (s == 6) {
                    // muted strings: below the first sounding one, the top string, or the A string under a low-E bass
                    const double sc = detail::shapeScore(sh, need, pcsAll, bass, third, target, prev);
                    if (sc > bestS) { bestS = sc; best = sh; }
                    return;
                }
                for (int f : opts[(size_t)s]) {
                    if (f < 0 && started && s != 5 && s != 1) continue;   // jazz shapes skip the A string
                    sh.fret[(size_t)s] = f;
                    rec(s + 1, started || f >= 0);
                }
                sh.fret[(size_t)s] = -1;
            };
            rec(0, false);
        }
        return best;
    };
    auto best = search(req);
    if (!best.valid()) {   // too many tones for one hand: keep the bass, the third and the seventh
        std::vector<int> core{ bass };
        if (third >= 0) core.push_back(third);
        for (int i : iv) if (i == 10 || i == 11 || (i == 9 && (c.q == Q::Dim7 || c.q == Q::Maj6 || c.q == Q::Min6))) core.push_back(pcOf(c.root + i));
        best = search(core);
    }
    if (!best.valid()) best = search({ bass });
    return best;
}

inline std::vector<GuitarShape> guitarShapes(const std::vector<Slot>& slots, GuitarPosition pos) {
    std::vector<GuitarShape> out; const GuitarShape* prev = nullptr;
    for (auto& s : slots) { out.push_back(guitarShape(s.chord, pos, prev)); prev = &out.back(); }
    return out;
}

enum class GuitarPattern { Strum, Quarters, Folk, Soul, Pushed, Arpeggio, Travis, count };
inline const char* const* guitarPatternNames() { static const char* n[] = { "Strum", "Quarters", "Folk", "Soul", "Pushed", "Arpeggio", "Travis" }; return n; }

struct GuitarStyle {
    GuitarPattern pattern = GuitarPattern::Folk;
    double strumBeats = 0.06;   // time from the first string to the last on a down strum
    double humanize = 0.15;
    uint32_t seed = 1;
};

// The notes a guitarist plays for the progression.
inline std::vector<Note> guitarNotes(const std::vector<Slot>& slots, const std::vector<GuitarShape>& shapes, const GuitarStyle& st) {
    std::vector<Note> out;
    std::mt19937 rng(st.seed * 7919u + 11u);
    std::uniform_real_distribution<double> uni(-1, 1);
    struct Hit { int string; double t; int vel; };
    double t0 = 0;
    for (size_t si = 0; si < slots.size(); si++) {
        const auto& slot = slots[si];
        const auto& sh = shapes[si];
        const auto strs = sh.strings();
        const int n = (int)strs.size();
        if (n == 0) { t0 += slot.beats; continue; }
        std::vector<Hit> hits;
        const double hum = st.humanize;
        auto strum = [&](double at, bool down, int vel) {
            // down: every string, low to high; up: the top three or four, high to low, a little quicker and softer
            const int k = down ? n : std::min(n, 4);
            const double span = st.strumBeats * (down ? 1.0 : 0.7);
            const double jitter = hum * 0.015 * uni(rng);
            for (int j = 0; j < k; j++) {
                const int idx = down ? j : n - 1 - j;
                const double off = k > 1 ? span * j / (k - 1) : 0;
                hits.push_back({ strs[(size_t)idx], at + off + jitter, (int)std::lround(vel - (down ? 3.0 * j / std::max(1, k - 1) : 6.0 * j / std::max(1, k - 1)) + hum * 10 * uni(rng)) });
            }
        };
        auto pick = [&](double at, int idx, int vel) { idx = std::clamp(idx, 0, n - 1); hits.push_back({ strs[(size_t)idx], at + hum * 0.012 * uni(rng), (int)std::lround(vel + hum * 10 * uni(rng)) }); };
        const double L = slot.beats;
        const bool anticipate = st.pattern == GuitarPattern::Pushed && si > 0;
        for (double bar = 0; bar < L - 1e-9; bar += 4) {
            auto in = [&](double b) { return bar + b < L - 1e-9; };
            switch (st.pattern) {
                case GuitarPattern::Strum: if (bar == 0) strum(0, true, 100); break;
                case GuitarPattern::Pushed: if (bar == 0) strum(anticipate ? -0.5 : 0, true, 102); break;
                case GuitarPattern::Quarters: for (int b = 0; b < 4; b++) if (in(b)) strum(bar + b, true, b == 0 ? 100 : 88); break;
                case GuitarPattern::Folk: {   // D . D U . U D U
                    const double pos[] = { 0, 1, 1.5, 2.5, 3, 3.5 }; const bool dn[] = { true, true, false, false, true, false };
                    for (int k = 0; k < 6; k++) if (in(pos[k])) strum(bar + pos[k], dn[k], dn[k] ? (k == 0 ? 100 : 88) : 74);
                    break;
                }
                case GuitarPattern::Soul: {   // sixteenth-note pocket: D . . U | . . D . | D . . U | . U D .
                    const double pos[] = { 0, 0.75, 1.5, 2, 2.75, 3.25, 3.5 }; const bool dn[] = { true, false, true, true, false, false, true };
                    for (int k = 0; k < 7; k++) if (in(pos[k])) strum(bar + pos[k], dn[k], dn[k] ? (k == 0 ? 98 : 84) : 68);
                    break;
                }
                case GuitarPattern::Arpeggio: {   // bass, then up and down the top strings in eighths
                    const int order[] = { 0, n - 3, n - 2, n - 1, n - 2, n - 3, n - 2, n - 1 };
                    for (int k = 0; k < 8; k++) if (in(k * 0.5)) pick(bar + k * 0.5, order[k], k == 0 ? 96 : 80);
                    break;
                }
                case GuitarPattern::Travis: {     // thumb on the beats alternating bass strings, fingers in between
                    for (int b = 0; b < 4; b++) {
                        if (!in(b)) continue;
                        pick(bar + b, (b % 2) ? std::min(1, n - 1) : 0, 94);
                        if (b == 0) pick(bar + b, n - 1, 82);   // pinch on the one
                        if (in(b + 0.5)) pick(bar + b + 0.5, b % 2 ? n - 1 : n - 2, 76);
                    }
                    break;
                }
                default: break;
            }
        }
        // each string rings until it is hit again (or the chord ends)
        std::sort(hits.begin(), hits.end(), [](const Hit& a, const Hit& b) { return a.t < b.t; });
        const double end = L + (si + 1 < slots.size() && st.pattern == GuitarPattern::Pushed ? -0.5 : 0);
        for (size_t h = 0; h < hits.size(); h++) {
            double next = end;
            for (size_t k = h + 1; k < hits.size(); k++) if (hits[k].string == hits[h].string) { next = hits[k].t; break; }
            const double start = t0 + hits[h].t;
            const double len = std::max(0.06, next - hits[h].t - 0.02);
            out.push_back({ kGuitarOpen[hits[h].string] + sh.fret[(size_t)hits[h].string], std::max(0.0, start), len, std::clamp(hits[h].vel, 1, 127), false });
        }
        t0 += slot.beats;
    }
    std::sort(out.begin(), out.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
    return out;
}

} // namespace lgn::theory
