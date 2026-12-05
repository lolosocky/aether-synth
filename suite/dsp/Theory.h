// Music theory for LGN Progression and LGN Bassline: keys and scales, chords with extensions and inversions,
// mood-weighted next-chord suggestions, progression generation, voice leading, bassline generation in several
// hip-hop styles, chord detection from MIDI notes, and a Standard MIDI File writer. No JUCE, so it unit-tests alone.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

namespace lgn::theory {

inline int pcOf(int n) { return ((n % 12) + 12) % 12; }

// ---------------------------------------------------------------- scales
enum class Scale { Major, Minor, Dorian, Phrygian, Mixolydian, Lydian, HarmonicMinor, count };
inline const char* const* scaleNames() { static const char* n[] = { "Major", "Minor", "Dorian", "Phrygian", "Mixolydian", "Lydian", "Harmonic Minor" }; return n; }
inline const std::array<int, 7>& scaleSteps(Scale s) {
    static const std::array<int, 7> t[] = {
        { 0, 2, 4, 5, 7, 9, 11 }, { 0, 2, 3, 5, 7, 8, 10 }, { 0, 2, 3, 5, 7, 9, 10 }, { 0, 1, 3, 5, 7, 8, 10 },
        { 0, 2, 4, 5, 7, 9, 10 }, { 0, 2, 4, 6, 7, 9, 11 }, { 0, 2, 3, 5, 7, 8, 11 } };
    return t[(int)s];
}
inline bool minorish(Scale s) { return scaleSteps(s)[2] == 3; }
inline bool inScale(int tonic, Scale s, int pc) { for (int st : scaleSteps(s)) if (pcOf(tonic + st) == pcOf(pc)) return true; return false; }
// the major key that shares the key signature, for choosing sharps or flats
inline int parentMajor(int tonic, Scale s) {
    static const int off[] = { 0, 3, -2, -4, -7, -5, 3 };
    return pcOf(tonic + off[(int)s]);
}
inline bool useFlats(int tonic, Scale s) { const int p = parentMajor(tonic, s); return p == 5 || p == 10 || p == 3 || p == 8 || p == 1 || p == 6; }
inline const char* noteName(int pc, bool flats) {
    static const char* sh[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    static const char* fl[] = { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" };
    return flats ? fl[pcOf(pc)] : sh[pcOf(pc)];
}
inline const char* const* keyNames() { static const char* n[] = { "C", "C#/Db", "D", "D#/Eb", "E", "F", "F#/Gb", "G", "G#/Ab", "A", "A#/Bb", "B" }; return n; }

// ---------------------------------------------------------------- chords
enum class Q { Maj, Min, Dim, Aug, Sus2, Sus4, Dom7, Maj7, Min7, HalfDim, Dim7, MinMaj7, Maj6, Min6, Power, count };
enum class Ext { None, Nine, Eleven, Thirteen, FlatNine, count };
inline const char* const* qualityLabels() { static const char* n[] = { "maj", "min", "dim", "aug", "sus2", "sus4", "7", "maj7", "m7", "m7b5", "dim7", "m(maj7)", "6", "m6", "5" }; return n; }
inline const char* const* extLabels() { static const char* n[] = { "none", "9", "11", "13", "b9" }; return n; }

inline const std::vector<int>& qualityIntervals(Q q) {
    static const std::vector<int> t[] = { { 0, 4, 7 }, { 0, 3, 7 }, { 0, 3, 6 }, { 0, 4, 8 }, { 0, 2, 7 }, { 0, 5, 7 }, { 0, 4, 7, 10 }, { 0, 4, 7, 11 },
        { 0, 3, 7, 10 }, { 0, 3, 6, 10 }, { 0, 3, 6, 9 }, { 0, 3, 7, 11 }, { 0, 4, 7, 9 }, { 0, 3, 7, 9 }, { 0, 7 } };
    return t[(int)q];
}
inline bool hasSeventh(Q q) { return qualityIntervals(q).size() == 4 && q != Q::Maj6 && q != Q::Min6; }
inline bool minorThird(Q q) { const auto& v = qualityIntervals(q); return v.size() > 1 && v[1] == 3; }

struct Chord {
    int root = 0;           // pitch class
    Q q = Q::Maj;
    Ext ext = Ext::None;
    int inv = 0;            // which chord tone is in the bass: 0 root, 1 third, 2 fifth, 3 seventh
    bool operator==(const Chord& o) const { return root == o.root && q == o.q && ext == o.ext && inv == o.inv; }
    bool operator!=(const Chord& o) const { return !(*this == o); }
    bool sameHarmony(const Chord& o) const { return root == o.root && q == o.q; }
};

// semitones above the root, extensions included, ascending
inline std::vector<int> intervals(const Chord& c) {
    std::vector<int> v = qualityIntervals(c.q);
    const bool seventh = hasSeventh(c.q);
    const bool majorish = !minorThird(c.q) && c.q != Q::Power;
    switch (c.ext) {
        case Ext::None: break;
        case Ext::Nine: v.push_back(14); break;
        case Ext::Eleven:
            if (seventh) v.push_back(14);
            v.push_back(majorish && c.q != Q::Dom7 && c.q != Q::Sus4 ? 18 : 17);   // #11 over a major third
            break;
        case Ext::Thirteen:
            if (seventh) { v.push_back(14); v.push_back(21); }
            else { if (std::find(v.begin(), v.end(), 9) == v.end()) v.push_back(9); v.push_back(14); }   // 6/9
            break;
        case Ext::FlatNine: v.push_back(13); break;
        default: break;
    }
    std::sort(v.begin(), v.end());
    v.erase(std::unique(v.begin(), v.end()), v.end());
    return v;
}
inline std::vector<int> pitchClasses(const Chord& c) { std::vector<int> o; for (int i : intervals(c)) o.push_back(pcOf(c.root + i)); return o; }
inline int bassPc(const Chord& c) {
    const auto& b = qualityIntervals(c.q);
    const int i = std::min<int>(c.inv, (int)b.size() - 1);
    return pcOf(c.root + b[(size_t)std::max(0, i)]);
}

inline std::string suffix(const Chord& c) {
    const Q q = c.q; const Ext e = c.ext;
    const bool sev = hasSeventh(q);
    std::string base;
    switch (q) {
        case Q::Maj: base = ""; break; case Q::Min: base = "m"; break; case Q::Dim: base = "dim"; break; case Q::Aug: base = "aug"; break;
        case Q::Sus2: base = "sus2"; break; case Q::Sus4: base = "sus4"; break; case Q::Dom7: base = "7"; break; case Q::Maj7: base = "maj7"; break;
        case Q::Min7: base = "m7"; break; case Q::HalfDim: base = "m7b5"; break; case Q::Dim7: base = "dim7"; break; case Q::MinMaj7: base = "m(maj7)"; break;
        case Q::Maj6: base = "6"; break; case Q::Min6: base = "m6"; break; case Q::Power: base = "5"; break; default: break;
    }
    if (e == Ext::None) return base;
    if (e == Ext::FlatNine) return sev ? base + "b9" : base + "(addb9)";
    if (sev) {
        const char* num = e == Ext::Nine ? "9" : e == Ext::Eleven ? "11" : "13";
        if (q == Q::Dom7) return num;
        if (q == Q::Min7) return std::string("m") + num;
        if (q == Q::Maj7) return e == Ext::Eleven ? "maj9(#11)" : std::string("maj") + num;
        if (q == Q::HalfDim) return std::string("m") + num + "b5";
        return base + "(" + num + ")";
    }
    if (e == Ext::Nine) return q == Q::Maj ? "add9" : q == Q::Min ? "m(add9)" : base + "(add9)";
    if (e == Ext::Eleven) return q == Q::Maj ? "add#11" : q == Q::Min ? "m(add11)" : base + "(add11)";
    return q == Q::Maj || q == Q::Maj6 ? "6/9" : q == Q::Min || q == Q::Min6 ? "m6/9" : base + "(add13)";
}
inline std::string chordName(const Chord& c, bool flats) {
    std::string s = std::string(noteName(c.root, flats)) + suffix(c);
    if (c.inv > 0) s += std::string("/") + noteName(bassPc(c), flats);
    return s;
}
// spelled for the key: the key signature's sharps or flats, and flats for chords borrowed from outside it (bVII, bVI)
inline std::string chordNameIn(const Chord& c, int tonic, Scale s) {
    const bool flats = useFlats(tonic, s) || !inScale(tonic, s, c.root);
    std::string out = std::string(noteName(c.root, flats)) + suffix(c);
    if (c.inv > 0) out += std::string("/") + noteName(bassPc(c), useFlats(tonic, s) || !inScale(tonic, s, bassPc(c)));
    return out;
}
// roman numeral relative to the key's tonic ("bVImaj7", "ii°", "V7/V" is not attempted)
inline std::string numeral(const Chord& c, int tonic) {
    static const char* up[] = { "I", "bII", "II", "bIII", "III", "IV", "bV", "V", "bVI", "VI", "bVII", "VII" };
    std::string r = up[pcOf(c.root - tonic)];
    const bool lower = minorThird(c.q);
    if (lower) for (auto& ch : r) if (ch == 'I' || ch == 'V') ch = (char)(ch - 'A' + 'a');
    switch (c.q) {
        case Q::Dim: r += "°"; break; case Q::Dim7: r += "°7"; break; case Q::HalfDim: r += "ø7"; break; case Q::Aug: r += "+"; break;
        case Q::Sus2: r += "sus2"; break; case Q::Sus4: r += "sus4"; break; case Q::Power: r += "5"; break;
        case Q::Dom7: r += c.ext == Ext::Nine ? "9" : c.ext == Ext::Eleven ? "11" : c.ext == Ext::Thirteen ? "13" : c.ext == Ext::FlatNine ? "7b9" : "7"; return r;
        case Q::Maj7: r += c.ext == Ext::Nine ? "maj9" : c.ext == Ext::Thirteen ? "maj13" : "maj7"; return r;
        case Q::Min7: r += c.ext == Ext::Nine ? "9" : c.ext == Ext::Eleven ? "11" : c.ext == Ext::Thirteen ? "13" : "7"; return r;
        case Q::MinMaj7: r += "(maj7)"; break; case Q::Maj6: case Q::Min6: r += "6"; break;
        default: break;
    }
    if (c.ext == Ext::Nine) r += "add9"; else if (c.ext == Ext::Thirteen && !hasSeventh(c.q)) r += "6/9";
    return r;
}

// the quality a stack of scale thirds makes
inline Q qualityFrom(int third, int fifth, int seventh /* -1 for a triad */) {
    if (seventh < 0) {
        if (third == 4 && fifth == 7) return Q::Maj;
        if (third == 3 && fifth == 7) return Q::Min;
        if (third == 3 && fifth == 6) return Q::Dim;
        if (third == 4 && fifth == 8) return Q::Aug;
        return third == 4 ? Q::Maj : Q::Min;
    }
    if (third == 4 && fifth == 7) return seventh == 11 ? Q::Maj7 : Q::Dom7;
    if (third == 3 && fifth == 7) return seventh == 11 ? Q::MinMaj7 : Q::Min7;
    if (third == 3 && fifth == 6) return seventh == 9 ? Q::Dim7 : Q::HalfDim;
    if (third == 4 && fifth == 8) return Q::Maj7;
    return Q::Min7;
}
inline Chord diatonic(int tonic, Scale s, int degree, bool seventh) {
    const auto& st = scaleSteps(s);
    auto at = [&](int k) { return st[(size_t)(k % 7)] + 12 * (k / 7); };
    const int r = at(degree);
    Chord c; c.root = pcOf(tonic + r);
    c.q = qualityFrom(at(degree + 2) - r, at(degree + 4) - r, seventh ? at(degree + 6) - r : -1);
    return c;
}
inline bool isDiatonic(const Chord& c, int tonic, Scale s) {
    for (int pc : pitchClasses(Chord{ c.root, c.q })) if (!inScale(tonic, s, pc)) return false;
    return true;
}

// ---------------------------------------------------------------- moods
enum class Mood { Soulful, Dark, Dreamy, Tense, Uplifting, Jazzy, Trap, Drill, count };
inline const char* const* moodNames() { static const char* n[] = { "Soulful", "Dark", "Dreamy", "Tense", "Uplifting", "Jazzy", "Trap", "Drill" }; return n; }

// Turns a plain triad into the mood's colour. complexity 0..1: 0 keeps triads, then sevenths, then extensions.
inline Chord colourize(Chord c, Mood m, double complexity) {
    if (c.q == Q::Power || c.q == Q::Sus2 || c.q == Q::Sus4) return c;
    const bool sev = complexity >= 0.34, ext = complexity >= 0.67;
    const bool dom = c.q == Q::Dom7 || (c.q == Q::Maj && false);
    auto seventhOf = [&](Q q) {
        switch (q) { case Q::Maj: return Q::Maj7; case Q::Min: return Q::Min7; case Q::Dim: return Q::HalfDim; default: return q; }
    };
    switch (m) {
        case Mood::Trap:
            if (c.q == Q::Dom7 && !sev) c.q = Q::Maj;
            if (ext && c.q == Q::Min) c.q = Q::Min7;
            return c;
        case Mood::Drill:
            if (c.q == Q::Dom7 && !sev) c.q = Q::Maj;
            if (sev && c.q == Q::Dim) c.q = Q::Dim7;
            if (ext && c.q == Q::Min) c.ext = Ext::Nine;
            return c;
        case Mood::Tense:
            if (sev) { if (c.q == Q::Dim) c.q = Q::Dim7; else if (c.q == Q::Min && ext) c.q = Q::MinMaj7; else if (c.q != Q::Dom7) c.q = seventhOf(c.q); }
            if (ext && c.q == Q::Dom7) c.ext = Ext::FlatNine;
            return c;
        case Mood::Dark:
            if (sev && c.q != Q::Dom7) c.q = c.q == Q::Maj ? Q::Maj7 : c.q == Q::Min ? Q::Min7 : seventhOf(c.q);
            if (ext) { if (c.q == Q::Min7) c.ext = Ext::Eleven; else if (c.q == Q::Dom7) c.ext = Ext::FlatNine; else if (c.q == Q::Maj7) c.ext = Ext::Eleven; }
            return c;
        case Mood::Dreamy:
            if (!sev && complexity > 0.15 && c.q == Q::Maj) { c.ext = Ext::Nine; return c; }
            if (sev) c.q = seventhOf(c.q);
            if (ext && (c.q == Q::Maj7 || c.q == Q::Min7)) c.ext = Ext::Nine;
            return c;
        case Mood::Uplifting:
            if (sev && c.q == Q::Min) c.q = Q::Min7;
            if (sev && c.q == Q::Maj) c.ext = Ext::Nine;
            if (ext && c.q == Q::Maj) { c.q = Q::Maj7; c.ext = Ext::Nine; }
            return c;
        case Mood::Jazzy:
            if (sev || complexity > 0.2) c.q = seventhOf(c.q);
            if (ext) { if (c.q == Q::Dom7) c.ext = Ext::Thirteen; else if (c.q == Q::Min7) c.ext = Ext::Eleven; else if (c.q == Q::Maj7) c.ext = Ext::Nine; }
            else if (sev && (c.q == Q::Maj7 || c.q == Q::Min7 || c.q == Q::Dom7)) c.ext = Ext::Nine;
            return c;
        case Mood::Soulful: default:
            if (sev) c.q = seventhOf(c.q);
            if (ext) { if (c.q == Q::Min7 || c.q == Q::Maj7 || c.q == Q::Dom7) c.ext = Ext::Nine; }
            (void)dom;
            return c;
    }
}

struct Suggestion { Chord chord; double score = 0; std::string why; };

namespace detail {
struct Cand { Chord c; double weight; const char* why; };
// root motion in semitones up from the previous root
inline double motion(int up, Mood m) {
    static const double w[12] = { 0.10, 0.32, 0.70, 0.55, 0.50, 1.00, 0.18, 0.62, 0.78, 0.74, 0.66, 0.36 };
    double v = w[pcOf(up)];
    if ((m == Mood::Dark || m == Mood::Drill || m == Mood::Tense) && (pcOf(up) == 1 || pcOf(up) == 11)) v += 0.35;   // creeping half steps
    if ((m == Mood::Dreamy || m == Mood::Uplifting) && pcOf(up) == 10) v += 0.15;                                    // the bVII lift
    return v;
}
inline double qualityTaste(Q q, Mood m) {
    const bool mn = minorThird(q);
    switch (m) {
        case Mood::Dark: case Mood::Drill: return mn ? 1.0 : q == Q::Dim || q == Q::Dim7 ? 0.8 : 0.6;
        case Mood::Trap: return mn ? 1.0 : 0.7;
        case Mood::Tense: return q == Q::Dim || q == Q::Dim7 || q == Q::Aug || q == Q::Dom7 || q == Q::HalfDim ? 1.0 : mn ? 0.85 : 0.6;
        case Mood::Uplifting: return mn ? 0.75 : q == Q::Dim || q == Q::HalfDim ? 0.25 : 1.0;
        case Mood::Dreamy: return q == Q::Dim || q == Q::Dim7 ? 0.2 : 0.95;
        case Mood::Jazzy: return q == Q::Dom7 || q == Q::HalfDim ? 1.0 : 0.9;
        default: return q == Q::Dim ? 0.5 : 0.95;
    }
}
// chords from outside the key that the mood likes, as (semitones above tonic, triad quality, weight, why)
inline std::vector<Cand> borrowed(int tonic, Scale s, Mood m) {
    std::vector<Cand> out;
    auto add = [&](int off, Q q, double w, const char* why) { if (w > 0) out.push_back({ Chord{ pcOf(tonic + off), q }, w, why }); };
    const bool mn = minorish(s);
    const bool dark = m == Mood::Dark || m == Mood::Drill, warm = m == Mood::Soulful || m == Mood::Jazzy;
    if (!mn) {
        add(5, Q::Min, warm || m == Mood::Dreamy ? 0.8 : dark ? 0.7 : 0.45, "Minor iv borrowed from the parallel minor");
        add(8, Q::Maj, dark ? 0.8 : m == Mood::Uplifting || m == Mood::Dreamy ? 0.65 : 0.5, "bVI borrowed from the parallel minor");
        add(10, Q::Maj, m == Mood::Uplifting || m == Mood::Dreamy ? 0.75 : 0.45, "bVII, the borrowed lift");
        add(3, Q::Maj, dark ? 0.5 : 0.3, "bIII borrowed from the parallel minor");
        add(2, Q::Dim, m == Mood::Tense ? 0.5 : 0.15, "Diminished ii from the parallel minor");
    } else {
        add(7, Q::Dom7, m == Mood::Tense || m == Mood::Drill ? 0.9 : warm ? 0.75 : 0.55, "Major V pulls hard back to i");
        add(5, Q::Maj, warm || m == Mood::Dreamy ? 0.7 : 0.35, "Major IV, the Dorian colour");
        add(1, Q::Maj, dark || m == Mood::Tense ? 0.75 : 0.25, "bII, the dark Neapolitan");
        add(11, Q::Dim7, m == Mood::Tense ? 0.8 : dark ? 0.4 : 0.2, "Diminished 7th leading tone chord");
        add(2, Q::Min, warm ? 0.5 : 0.2, "Minor ii from Dorian");
        add(0, Q::Maj, m == Mood::Uplifting ? 0.45 : 0.1, "Major I, a bright surprise");
    }
    if (m == Mood::Jazzy) add(6, Q::Dom7, 0.35, "Tritone substitute");
    return out;
}
} // namespace detail

// Ranked chords to follow `prev` (nullptr: what to start with). `prev2` is the chord before that, to avoid ping-pong.
// `towards`: a chord the result should lead well into (the loop's first chord on the last slot), or nullptr.
inline std::vector<Suggestion> suggest(int tonic, Scale s, Mood m, double complexity, const Chord* prev, const Chord* prev2 = nullptr,
                                       const Chord* towards = nullptr, int count = 8) {
    using namespace detail;
    std::vector<Cand> pool;
    for (int d = 0; d < 7; d++) {
        Chord c = diatonic(tonic, s, d, false);
        const char* why = d == 0 ? "Home: the key's own chord" : d == 4 ? "The dominant, wants to go home" : d == 3 ? "Subdominant, opens things up" : "Diatonic, inside the key";
        double w = 1.0;
        if (c.q == Q::Dim) w = m == Mood::Tense ? 0.7 : 0.3;
        if (c.q == Q::Aug) w = 0.3;
        pool.push_back({ c, w, why });
    }
    for (auto& b : borrowed(tonic, s, m)) pool.push_back(b);
    // secondary dominants that resolve to a diatonic chord
    if (m == Mood::Soulful || m == Mood::Jazzy || m == Mood::Tense || m == Mood::Uplifting)
        for (int d : { 1, 3, 4, 5 }) {
            const Chord t = diatonic(tonic, s, d, false);
            if (t.q == Q::Dim) continue;
            Chord c{ pcOf(t.root + 7), Q::Dom7 };
            if (isDiatonic(c, tonic, s)) continue;
            pool.push_back({ c, m == Mood::Jazzy ? 0.55 : 0.4, "Secondary dominant, points at the next chord" });
        }
    std::vector<Suggestion> out;
    for (auto& cd : pool) {
        double sc = cd.weight * qualityTaste(cd.c.q, m);
        if (prev) {
            sc *= motion(cd.c.root - prev->root, m);
            if (cd.c.sameHarmony(*prev)) sc *= 0.05;
            if (prev2 && cd.c.sameHarmony(*prev2)) sc *= 0.55;
            // a dominant 7th wants to resolve down a fifth
            if (prev->q == Q::Dom7 && pcOf(prev->root + 5) == cd.c.root) sc *= 2.2;
            int common = 0; for (int a : pitchClasses(Chord{ cd.c.root, cd.c.q })) for (int b : pitchClasses(Chord{ prev->root, prev->q })) common += a == b;
            sc *= 0.85 + 0.12 * common;
        } else {
            sc *= cd.c.root == tonic ? 1.6 : cd.c.root == pcOf(tonic + 8) || cd.c.root == pcOf(tonic + 5) ? 0.9 : 0.5;
        }
        if (towards) sc *= 0.5 + motion(towards->root - cd.c.root, m) * (towards->sameHarmony(cd.c) ? 0.1 : 1.0);
        Suggestion sg; sg.chord = colourize(cd.c, m, complexity); sg.score = sc; sg.why = cd.why;
        bool dup = false;
        for (auto& o : out) if (o.chord.sameHarmony(sg.chord)) { dup = true; if (sc > o.score) o = sg; }
        if (!dup) out.push_back(sg);
    }
    std::stable_sort(out.begin(), out.end(), [](const Suggestion& a, const Suggestion& b) { return a.score > b.score; });
    if ((int)out.size() > count) out.resize((size_t)count);
    const double top = out.empty() ? 1 : out.front().score;
    for (auto& o : out) o.score = top > 0 ? o.score / top : 0;
    return out;
}

// Fills the unlocked slots of `chords` (size = progression length) with a new progression.
inline void generate(std::vector<Chord>& chords, const std::vector<bool>& locked, int tonic, Scale s, Mood m, double complexity, uint32_t seed) {
    std::mt19937 rng(seed * 2654435761u + 17u);
    const int n = (int)chords.size();
    auto pick = [&](const std::vector<Suggestion>& sg, int depth) -> Chord {
        double total = 0; const int k = std::min<int>((int)sg.size(), depth);
        for (int i = 0; i < k; i++) total += sg[(size_t)i].score * sg[(size_t)i].score;
        double r = std::uniform_real_distribution<double>(0, total)(rng);
        for (int i = 0; i < k; i++) { r -= sg[(size_t)i].score * sg[(size_t)i].score; if (r <= 0) return sg[(size_t)i].chord; }
        return sg.front().chord;
    };
    for (int i = 0; i < n; i++) {
        if (i < (int)locked.size() && locked[(size_t)i]) continue;
        const Chord* prev = i > 0 ? &chords[(size_t)i - 1] : nullptr;
        const Chord* prev2 = i > 1 ? &chords[(size_t)i - 2] : nullptr;
        const Chord* towards = nullptr;
        if (i == n - 1 && n > 1) towards = &chords[0];
        else if (i + 1 < n && i + 1 < (int)locked.size() && locked[(size_t)i + 1]) towards = &chords[(size_t)i + 1];
        auto sg = suggest(tonic, s, m, complexity, prev, prev2, towards, 8);
        chords[(size_t)i] = pick(sg, i == 0 ? 3 : 5);
    }
}

// ---------------------------------------------------------------- voicing
enum class Voicing { Close, Spread, Open, Drop2, count };
inline const char* const* voicingNames() { static const char* n[] = { "Close", "Spread", "Open", "Drop 2" }; return n; }

// MIDI notes for the keys (no separate bass note), led smoothly from `prev` and kept near `centre`.
inline std::vector<int> voice(const Chord& c, const std::vector<int>& prev, int centre, Voicing v) {
    std::vector<int> pcs = intervals(c);
    // five or more tones in a close voicing: drop the fifth, it adds the least colour
    if (pcs.size() >= 5 && v == Voicing::Close) pcs.erase(std::remove(pcs.begin(), pcs.end(), 7), pcs.end());
    if (pcs.size() >= 6) pcs.erase(std::remove(pcs.begin(), pcs.end(), 7), pcs.end());
    for (auto& x : pcs) x %= 12;
    std::sort(pcs.begin(), pcs.end()); pcs.erase(std::unique(pcs.begin(), pcs.end()), pcs.end());
    const int k = (int)pcs.size();
    std::vector<int> best; double bestCost = 1e18;
    for (int inv = 0; inv < k; inv++) for (int base = centre - 14; base <= centre + 2; base++) {
        // inversion `inv` starting at or above `base`
        std::vector<int> n;
        int last = -1000;
        for (int j = 0; j < k; j++) {
            const int pc = pcOf(c.root + pcs[(size_t)((inv + j) % k)]);
            int note = (j == 0 ? base : last + 1);
            while (pcOf(note) != pc) note++;
            n.push_back(note); last = note;
        }
        if (pcOf(n[0]) != pcOf(c.root + pcs[(size_t)inv]) || n[0] != base) continue;
        if (v == Voicing::Drop2 && k >= 4) { n[(size_t)k - 2] -= 12; std::sort(n.begin(), n.end()); }
        if (v == Voicing::Open && k >= 3) { n[1] += 12; std::sort(n.begin(), n.end()); }
        double mean = 0; for (int x : n) mean += x; mean /= k;
        double cost = std::abs(mean - centre) * (prev.empty() ? 1.0 : 0.35);
        if (!prev.empty()) {
            // sum of the distances from each new note to the nearest old one, and the reverse
            for (int x : n) { int d = 99; for (int y : prev) d = std::min(d, std::abs(x - y)); cost += d; }
            for (int y : prev) { int d = 99; for (int x : n) d = std::min(d, std::abs(x - y)); cost += 0.5 * d; }
        }
        if (n.back() - n.front() > 24) cost += 20;
        if (n.front() < 40) cost += (40 - n.front()) * 2.0;   // muddy low thirds
        if (cost < bestCost) { bestCost = cost; best = n; }
    }
    if (v == Voicing::Spread) {
        // root an octave or so under the close voicing
        int r = best.empty() ? centre - 12 : best.front() - 7;
        while (pcOf(r) != c.root) r--;
        best.insert(best.begin(), r);
    }
    return best;
}
// one bass note for the chord (its inversion's bass), between E1 and D#2 + octave shift
inline int bassNote(const Chord& c, int low = 28) { int n = low; while (pcOf(n) != bassPc(c)) n++; return n; }

// ---------------------------------------------------------------- notes, timing
struct Note { int pitch = 60; double start = 0, len = 1; int vel = 100; bool slide = false; };
struct Slot { Chord chord; double beats = 4; };

enum class Rhythm { Hold, Quarters, Eighths, Stabs, Pushed, ArpUp, count };
inline const char* const* rhythmNames() { static const char* n[] = { "Hold", "Quarters", "Eighths", "Stabs", "Pushed", "Arp" }; return n; }

struct ProgressionStyle {
    Voicing voicing = Voicing::Close; int centre = 62; Rhythm rhythm = Rhythm::Hold;
    bool bass = false; double strumBeats = 0; double humanize = 0; uint32_t seed = 1;
};
// The notes the progression plays (for preview and the MIDI file). Voicings are led from one chord to the next.
inline std::vector<Note> progressionNotes(const std::vector<Slot>& slots, const ProgressionStyle& st, std::vector<std::vector<int>>* voicingsOut = nullptr) {
    std::vector<Note> out; std::vector<int> prev;
    std::mt19937 rng(st.seed * 7919u + 3u);
    std::uniform_real_distribution<double> uni(-1, 1);
    double t = 0;
    if (voicingsOut) voicingsOut->clear();
    for (auto& s : slots) {
        auto v = voice(s.chord, prev, st.centre, st.voicing); prev = v;
        if (voicingsOut) voicingsOut->push_back(v);
        auto hits = [&]() -> std::vector<std::pair<double, double>> {   // (offset, length) in beats
            std::vector<std::pair<double, double>> h;
            switch (st.rhythm) {
                case Rhythm::Quarters: for (double b = 0; b < s.beats - 1e-9; b += 1) h.push_back({ b, 0.9 }); break;
                case Rhythm::Eighths: for (double b = 0; b < s.beats - 1e-9; b += 0.5) h.push_back({ b, 0.42 }); break;
                case Rhythm::Stabs: for (double bar = 0; bar < s.beats - 1e-9; bar += 4) { h.push_back({ bar, 0.45 }); if (bar + 1.5 < s.beats) h.push_back({ bar + 1.5, 0.45 }); if (bar + 3 < s.beats) h.push_back({ bar + 3, 0.3 }); } break;
                case Rhythm::Pushed: h.push_back({ 0, std::max(0.5, s.beats - 0.5) }); break;   // shifted earlier below
                default: h.push_back({ 0, s.beats }); break;
            }
            return h;
        }();
        if (st.rhythm == Rhythm::ArpUp) {
            const int k = (int)v.size(); int i = 0;
            for (double b = 0; b < s.beats - 1e-9; b += 0.5, i++) out.push_back({ v[(size_t)(i % k)] + 12 * ((i / k) % 2), t + b, 0.48, 92 - 6 * (i % 2), false });
        } else {
            for (auto& [off, len] : hits) {
                double start = t + off;
                if (st.rhythm == Rhythm::Pushed && t > 0) start -= 0.5;   // anticipate the change by an eighth
                const double l = st.rhythm == Rhythm::Pushed && t > 0 ? len + 0.5 : len;
                for (size_t j = 0; j < v.size(); j++) {
                    const double strum = st.strumBeats * (double)j;
                    const double hum = st.humanize * 0.02 * uni(rng);
                    out.push_back({ v[j], std::max(0.0, start + strum + hum), std::max(0.05, l - strum - 0.02), (int)std::lround(96 - 4.0 * j + st.humanize * 14 * uni(rng)), false });
                }
            }
        }
        if (st.bass) out.push_back({ bassNote(s.chord, 36), t, s.beats - 0.02, 100, false });
        t += s.beats;
    }
    for (auto& n : out) n.vel = std::clamp(n.vel, 1, 127);
    return out;
}
inline double totalBeats(const std::vector<Slot>& s) { double t = 0; for (auto& x : s) t += x.beats; return t; }

// ---------------------------------------------------------------- basslines
enum class BassStyle { BoomBap, Trap808, Drill, LoFi, RnB, Funk, Walking, count };
inline const char* const* bassStyleNames() { static const char* n[] = { "Boom Bap", "Trap 808", "Drill", "Lo-Fi", "R&B", "Funk", "Walking" }; return n; }

struct BassParams {
    BassStyle style = BassStyle::BoomBap;
    double density = 0.5, syncopation = 0.5, glide = 0.3, swing = 0;   // 0..1
    int low = 28;           // lowest root note (E1); roots sit in the octave above it
    uint32_t seed = 1;
    int tonic = 0; Scale scale = Scale::Minor;   // for scale-step approach notes
};

namespace detail {
struct Hit { int step; double importance; };   // step on a 16th grid within a bar
inline const std::vector<Hit>& pattern(BassStyle s) {
    static const std::vector<Hit> p[] = {
        // boom bap: root on one, push on the and of two, answer on three, pickup on four-and
        { { 0, 1 }, { 3, .35 }, { 6, .7 }, { 8, .45 }, { 10, .75 }, { 11, .3 }, { 14, .55 }, { 15, .4 } },
        // trap 808: long one, the 3-3-2 answers
        { { 0, 1 }, { 3, .45 }, { 6, .7 }, { 8, .35 }, { 10, .6 }, { 11, .3 }, { 13, .4 }, { 14, .5 } },
        // drill: syncopated sliding 808s
        { { 0, 1 }, { 3, .75 }, { 6, .55 }, { 8, .4 }, { 10, .7 }, { 11, .35 }, { 13, .5 }, { 14, .45 } },
        // lo-fi: halves, a lazy pickup
        { { 0, 1 }, { 6, .35 }, { 8, .7 }, { 12, .3 }, { 14, .45 } },
        // r&b: syncopated pocket
        { { 0, 1 }, { 3, .6 }, { 5, .3 }, { 7, .5 }, { 8, .45 }, { 10, .65 }, { 12, .3 }, { 13, .45 }, { 15, .35 } },
        // funk: busy sixteenths
        { { 0, 1 }, { 2, .35 }, { 3, .7 }, { 6, .5 }, { 7, .6 }, { 8, .45 }, { 10, .7 }, { 11, .35 }, { 13, .6 }, { 14, .5 }, { 15, .3 } },
        // walking: every quarter, eighth pickups at high density
        { { 0, 1 }, { 4, 1 }, { 8, 1 }, { 12, 1 }, { 6, .25 }, { 14, .3 } },
    };
    return p[(int)s];
}
inline int nearestPc(int around, int pc) { int best = around, d = 99; for (int n = around - 6; n <= around + 6; n++) if (pcOf(n) == pcOf(pc) && std::abs(n - around) < d) { d = std::abs(n - around); best = n; } return best; }
} // namespace detail

// A bassline over the chords. Deterministic for the same inputs and seed.
inline std::vector<Note> bassline(const std::vector<Slot>& slots, const BassParams& bp) {
    using namespace detail;
    std::vector<Note> out;
    if (slots.empty()) return out;
    std::mt19937 rng(bp.seed * 40503u + (uint32_t)bp.style * 977u + 11u);
    std::uniform_real_distribution<double> uni(0, 1);
    const auto& pat = pattern(bp.style);
    const bool eightOhEight = bp.style == BassStyle::Trap808 || bp.style == BassStyle::Drill;
    const int centre = bp.low + 6;
    auto rootNote = [&](const Chord& c) { int n = bp.low; while (pcOf(n) != bassPc(c)) n++; return n; };
    double t = 0;
    for (size_t si = 0; si < slots.size(); si++) {
        const auto& sl = slots[si];
        const Chord& next = slots[(si + 1) % slots.size()].chord;
        const int root = rootNote(sl.chord), nextRoot = rootNote(next);
        const auto ivs = qualityIntervals(sl.chord.q);
        const int third = ivs.size() > 2 ? ivs[1] : 7, fifth = ivs.size() > 2 ? ivs[2] : 7;
        const int seventh = ivs.size() > 3 ? ivs[3] : (minorThird(sl.chord.q) ? 10 : 12);
        // the hits in this chord's span
        std::vector<double> starts;
        const int steps = (int)std::lround(sl.beats * 4);
        for (int st = 0; st < steps; st++) {
            const int inBar = st % 16;
            double imp = -1;
            for (auto& h : pat) if (h.step == inBar) imp = h.importance;
            if (imp < 0) continue;
            if (st == 0) { starts.push_back(0); continue; }
            const bool off = inBar % 4 != 0;
            double e = imp * (off ? 0.55 + 0.9 * bp.syncopation : 1.45 - 0.9 * bp.syncopation);
            if (inBar == 0) e = std::max(e, 0.6 + 0.4 * bp.density);   // later bars of a long chord keep their downbeat more often
            e += (uni(rng) - 0.5) * 0.3;
            if (e >= 1.0 - bp.density) starts.push_back(st / 4.0);
        }
        // pitches
        std::vector<int> pitches;
        int prevPitch = out.empty() ? root : out.back().pitch;
        for (size_t h = 0; h < starts.size(); h++) {
            const bool first = h == 0, last = h + 1 == starts.size();
            const double gapToNext = (last ? sl.beats : starts[h + 1]) - starts[h];
            int p = root;
            if (!first) {
                const double r = uni(rng);
                switch (bp.style) {
                    case BassStyle::Walking: {
                        if (last && sl.beats - starts[h] <= 1.01) { p = uni(rng) < 0.6 ? nextRoot + (uni(rng) < 0.5 ? -1 : 1) : nextRoot + (nextRoot > prevPitch ? -2 : 2); if (!inScale(bp.tonic, bp.scale, p) && uni(rng) < 0.3) p = nextRoot - 1; }
                        else { const int choices[] = { third, fifth, seventh, 12, 2 }; p = root + choices[std::min<int>(4, (int)(r * 5))]; }
                        break;
                    }
                    case BassStyle::RnB:
                        p = r < 0.35 ? root : r < 0.55 ? root + fifth : r < 0.7 ? root + 12 : r < 0.85 ? root + seventh : root + third;
                        if (last && gapToNext <= 0.5) p = nextRoot + (uni(rng) < 0.5 ? -1 : 2);
                        break;
                    case BassStyle::Funk: p = r < 0.45 ? root : r < 0.75 ? root + 12 : r < 0.9 ? root + seventh : root + fifth; break;
                    case BassStyle::LoFi: p = r < 0.55 ? root : r < 0.8 ? root + fifth : root + 12; break;
                    case BassStyle::Trap808:
                        p = r < 0.62 + 0.3 * (1 - bp.glide) ? root : r < 0.9 ? root + 12 : root + fifth; break;
                    case BassStyle::Drill: {
                        const int ch[] = { 0, 0, 12, fifth, third, minorThird(sl.chord.q) ? 1 : 2, -2 };
                        p = root + ch[std::min<int>(6, (int)(r * 7))]; break;
                    }
                    case BassStyle::BoomBap: default:
                        p = r < 0.5 ? root : r < 0.7 ? root + 12 : r < 0.88 ? root + fifth : root + seventh;
                        if (last && sl.beats - starts[h] <= 0.5 && uni(rng) < 0.6) p = nextRoot + (nextRoot >= prevPitch ? -1 : 1);   // chromatic pickup
                        break;
                }
            }
            p = std::clamp(p, bp.low - 2, bp.low + 26);
            pitches.push_back(p); prevPitch = p;
        }
        // lengths, velocities, slides
        for (size_t h = 0; h < starts.size(); h++) {
            const double end = h + 1 < starts.size() ? starts[h + 1] : sl.beats;
            const double gap = end - starts[h];
            double len;
            switch (bp.style) {
                case BassStyle::Trap808: case BassStyle::Drill: len = gap - 0.02; break;
                case BassStyle::Funk: len = std::min(gap * 0.6, 0.3); break;
                case BassStyle::Walking: len = gap * 0.9; break;
                case BassStyle::LoFi: len = std::min(gap * 0.85, 2.5); break;
                case BassStyle::RnB: len = std::min(gap * 0.75, 1.5); break;
                default: len = std::min(gap * 0.72, 1.25); break;
            }
            int vel = h == 0 ? 112 : 88 + (int)(uni(rng) * 18);
            if ((bp.style == BassStyle::RnB || bp.style == BassStyle::Funk) && gap <= 0.25 && h != 0) vel = 64;   // ghosts
            out.push_back({ pitches[h], t + starts[h], std::max(0.06, len), vel, false });
        }
        t += sl.beats;
    }
    // slides: overlap into the next note so FL's slide / portamento glides there
    for (size_t i = 0; i + 1 < out.size(); i++) {
        auto& a = out[i]; const auto& b = out[i + 1];
        if (a.pitch == b.pitch) continue;
        const double gap = b.start - (a.start + a.len);
        double chance = bp.glide * (eightOhEight ? 1.0 : 0.35);
        if (gap > 0.3) chance *= 0.3;
        if (uni(rng) < chance) { a.len = b.start - a.start + 0.125; a.slide = true; }
    }
    // swing the off sixteenths and eighths
    if (bp.swing > 0)
        for (auto& n : out) {
            const double inBeat = n.start - std::floor(n.start + 1e-9);
            if (std::abs(inBeat - 0.25) < 1e-6 || std::abs(inBeat - 0.75) < 1e-6) { n.start += bp.swing * 0.0833; n.len = std::max(0.06, n.len - bp.swing * 0.0833); }
        }
    for (auto& n : out) n.pitch = std::clamp(n.pitch, 0, 127);
    (void)centre;
    return out;
}

// ---------------------------------------------------------------- melodies
// A motif is written once (a rhythm and a contour in scale steps), then repeated over the changes: each repeat
// lands its strong notes on the tones of the chord underneath, so the same idea follows the harmony. Phrases go
// call, call again, call, answer; the answer ends on a long chord tone.
enum class MelodyStyle { Hook, MelodicRap, TrapLead, BoomBap, RnB, Arp, Counter, count };
inline const char* const* melodyStyleNames() { static const char* n[] = { "Hook", "Melodic Rap", "Trap Lead", "Boom Bap Keys", "R&B", "Arp", "Counter" }; return n; }

struct MelodyParams {
    MelodyStyle style = MelodyStyle::Hook;
    double density = 0.5, repeat = 0.6, range = 0.5, swing = 0;   // 0..1
    int centre = 72;          // the middle of the melody's range (C5)
    uint32_t seed = 1;
    int tonic = 0; Scale scale = Scale::Minor;
};

namespace detail {
// how likely each sixteenth of a bar is to start a note, per style
inline const std::array<double, 16>& melodyGrid(MelodyStyle s) {
    static const std::array<double, 16> g[] = {
        // hook: singable, room at the end of the bar to breathe
        { .95, 0, .45, .55, .5, 0, .75, .2, .6, 0, .7, .35, .3, 0, .4, .1 },
        // melodic rap: starts after the one, runs of eighths, repeated notes
        { .3, 0, .75, .45, .85, .2, .8, .45, .7, .2, .85, .4, .65, .2, .55, .2 },
        // trap lead: tight repeating bell figure
        { 1, 0, .35, .8, .3, 0, .8, .25, .65, 0, .7, .3, .5, 0, .75, .45 },
        // boom bap keys: answers between the vocal
        { .85, 0, .25, .55, .2, 0, .65, .3, .35, 0, .55, .25, .2, 0, .45, .2 },
        // r&b: syncopated, sixteenth pickups
        { .65, .1, .6, .5, .3, .5, .65, .3, .55, .45, .65, .5, .3, .45, .55, .3 },
        // arp: steady sixteenths and eighths
        { 1, .45, .9, .45, 1, .45, .9, .45, 1, .45, .9, .45, 1, .45, .9, .45 },
        // counter: long tones
        { 1, 0, 0, 0, .3, 0, .15, 0, .65, 0, 0, 0, .3, 0, .15, 0 },
    };
    return g[(int)s];
}
// the notes a style may use
inline std::vector<int> melodyPcs(int tonic, Scale s, MelodyStyle st) {
    const auto& steps = scaleSteps(s);
    std::vector<int> keep;
    const bool penta = st == MelodyStyle::MelodicRap || st == MelodyStyle::TrapLead || st == MelodyStyle::Hook;
    for (int d = 0; d < 7; d++) {
        if (penta) {
            // minor keys: 1 b3 4 5 b7. major keys: 1 2 3 5 6. (the notes that never clash)
            if (minorish(s) ? (d == 1 || d == 5) : (d == 3 || d == 6)) continue;
        }
        keep.push_back(pcOf(tonic + steps[(size_t)d]));
    }
    std::sort(keep.begin(), keep.end());
    return keep;
}
inline bool hasPc(const std::vector<int>& v, int pc) { for (int x : v) if (x == pcOf(pc)) return true; return false; }
// `k` steps up or down the allowed notes from `pitch` (which is first moved onto the set)
inline int scaleStep(int pitch, int k, const std::vector<int>& pcs) {
    if (pcs.empty()) return pitch + k;
    int p = pitch;
    for (int d = 0; d < 12 && !hasPc(pcs, p); d++) p = pitch + ((d % 2) ? -(d / 2 + 1) : (d / 2 + 1));
    const int dir = k > 0 ? 1 : -1;
    for (int i = 0; i < std::abs(k); i++) { do p += dir; while (!hasPc(pcs, p)); }
    return p;
}
inline int nearestOf(int pitch, const std::vector<int>& pcs, int lo, int hi) {
    int best = pitch, d = 99;
    for (int n = pitch - 7; n <= pitch + 7; n++) {
        if (n < lo || n > hi || !hasPc(pcs, n)) continue;
        const int dd = std::abs(n - pitch);
        if (dd < d || (dd == d && n < best)) { d = dd; best = n; }
    }
    return best;
}
struct MotifNote { double at; int step; };   // beat within the bar, contour step from the previous note
} // namespace detail

inline std::vector<Note> melody(const std::vector<Slot>& slots, const MelodyParams& mp) {
    using namespace detail;
    std::vector<Note> out;
    if (slots.empty()) return out;
    const double total = totalBeats(slots);
    std::mt19937 rng(mp.seed * 2246822519u + (uint32_t)mp.style * 3266489917u + 7u);
    std::uniform_real_distribution<double> uni(0, 1);
    const auto st = mp.style;
    const auto pcs = melodyPcs(mp.tonic, mp.scale, st);
    const int span = (int)std::lround(5 + 9 * mp.range);
    const int lo = mp.centre - span, hi = mp.centre + span;
    auto chordAt = [&](double beat) -> const Chord& {
        double t = 0;
        for (auto& s : slots) { if (beat < t + s.beats - 1e-9) return s.chord; t += s.beats; }
        return slots.back().chord;
    };
    auto chordTones = [&](const Chord& c, bool colour) {
        std::vector<int> v;
        const auto& q = qualityIntervals(c.q);
        for (int i : (colour ? intervals(c) : q)) v.push_back(pcOf(c.root + i));
        return v;
    };

    // one bar of rhythm
    auto rhythm = [&](bool answer) {
        const auto& g = melodyGrid(st);
        std::vector<double> at;
        const double dens = mp.density;
        for (int s = 0; s < 16; s++) {
            double w = g[(size_t)s];
            if (w <= 0) continue;
            if (answer && s >= 10) w *= 0.45;                   // the answer leaves room before the next phrase
            const double e = w + (uni(rng) - 0.5) * 0.35;
            if (e >= 1.05 - dens * 0.85) at.push_back(s / 4.0);
        }
        const size_t minNotes = st == MelodyStyle::Counter ? 1 : 3;
        for (int tries = 0; at.size() < minNotes && tries < 64; tries++) {
            const int s = (int)(uni(rng) * 16);
            if (g[(size_t)s] > 0.2 && std::find(at.begin(), at.end(), s / 4.0) == at.end()) at.push_back(s / 4.0);
        }
        std::sort(at.begin(), at.end());
        // melodic rap: turn some eighth pairs into triplet runs
        if (st == MelodyStyle::MelodicRap) {
            std::vector<double> o;
            for (size_t i = 0; i < at.size(); i++) {
                const double b = at[i];
                if (std::abs(b - std::round(b)) < 1e-9 && i + 1 < at.size() && std::abs(at[i + 1] - b - 0.5) < 1e-9 && uni(rng) < 0.25 + 0.3 * dens) {
                    o.push_back(b); o.push_back(b + 1.0 / 3); o.push_back(b + 2.0 / 3); i++;
                } else o.push_back(b);
            }
            at = o;
        }
        return at;
    };
    // a contour: steps in scale degrees between consecutive notes
    auto contour = [&](size_t n, bool answer) {
        std::vector<int> c(n, 0);
        for (size_t i = 1; i < n; i++) {
            const double r = uni(rng);
            int s;
            switch (st) {
                case MelodyStyle::MelodicRap: s = r < 0.38 ? 0 : r < 0.62 ? -1 : r < 0.8 ? 1 : r < 0.9 ? -2 : 2; break;
                case MelodyStyle::TrapLead:   s = r < 0.3 ? 0 : r < 0.5 ? 1 : r < 0.7 ? -1 : r < 0.85 ? 2 : -3; break;
                case MelodyStyle::Arp:        s = r < 0.7 ? 1 : r < 0.85 ? 2 : -3; break;   // in chord tones, see below
                case MelodyStyle::Counter:    s = r < 0.4 ? -1 : r < 0.75 ? 1 : r < 0.9 ? 0 : -2; break;
                case MelodyStyle::BoomBap:    s = r < 0.25 ? -1 : r < 0.45 ? 1 : r < 0.6 ? -2 : r < 0.75 ? 2 : r < 0.88 ? 3 : -3; break;
                default:                      s = r < 0.18 ? 0 : r < 0.45 ? -1 : r < 0.68 ? 1 : r < 0.8 ? 2 : r < 0.9 ? -2 : 3; break;
            }
            c[i] = s;
        }
        if (st == MelodyStyle::Arp) {
            // arps follow a shape: up, up and back, or broken thirds
            static const std::vector<int> shapes[] = { { 1, 1, 1, -3 }, { 1, 1, 1, -1, -1, -1 }, { 2, -1, 2, -1, 2, -4 }, { 1, 1, -2 } };
            const auto& sh = shapes[(size_t)(uni(rng) * 4) % 4];
            for (size_t i = 1; i < n; i++) c[i] = sh[(i - 1) % sh.size()];
            return c;
        }
        if (answer && n > 1) {   // answers fall toward home
            for (size_t i = n / 2; i < n; i++) if (c[i] > 0 && uni(rng) < 0.7) c[i] = -c[i];
        }
        return c;
    };

    const int bars = std::max(1, (int)std::ceil(total / 4.0 - 1e-9));
    const int group = bars >= 4 ? 4 : bars;   // phrase length in bars
    std::vector<double> callR, ansR; std::vector<int> callC, ansC;
    int anchor = mp.centre;
    int prev = -1;
    for (int bar = 0; bar < bars; bar++) {
        const int inGroup = bar % group;
        const bool answer = group > 1 && inGroup == group - 1;
        const bool newPhrase = inGroup == 0;
        // call: new on each phrase unless repeat holds it; the answer is new more often than not
        if (callR.empty() || (newPhrase && uni(rng) > mp.repeat)) { callR = rhythm(false); callC = contour(callR.size(), false); }
        std::vector<double> r; std::vector<int> c;
        if (answer) {
            if (ansR.empty() || uni(rng) > mp.repeat * 0.7) { ansR = rhythm(true); ansC = contour(ansR.size(), true); }
            r = ansR; c = ansC;
        } else {
            r = callR; c = callC;
            // the second time round, change the tail a little
            if (inGroup == 1 && c.size() > 2 && uni(rng) > mp.repeat * 0.6) { c.back() += uni(rng) < 0.5 ? 1 : -1; if (uni(rng) < 0.5) c[c.size() - 2] = -c[c.size() - 2]; }
            if (uni(rng) > 0.35 + 0.6 * mp.repeat) { const size_t k = (size_t)(uni(rng) * (double)c.size()); if (k > 0) c[k] += uni(rng) < 0.5 ? 1 : -1; }
        }
        const double barStart = bar * 4.0;
        for (size_t i = 0; i < r.size(); i++) {
            const double t = barStart + r[i];
            if (t >= total - 1e-9) break;
            const Chord& ch = chordAt(t);
            const auto tones = chordTones(ch, st == MelodyStyle::RnB || st == MelodyStyle::Hook || st == MelodyStyle::BoomBap);
            const auto core = chordTones(ch, false);
            const double inBeat = r[i] - std::floor(r[i] + 1e-9);
            const bool strong = inBeat < 1e-9 && (std::fmod(r[i], 2.0) < 1e-9 || st == MelodyStyle::Counter);
            const bool lastOfAnswer = answer && i + 1 == r.size();
            const bool longNote = (i + 1 < r.size() ? r[i + 1] : 4.0) - r[i] >= 1.0 - 1e-9;
            int p;
            if (i == 0) {
                // first note of the bar: the chord tone nearest where the last phrase left off
                p = nearestOf(prev < 0 ? anchor : prev + (c.size() > 1 ? -c[1] : 0), tones, lo, hi);
                if (newPhrase && prev >= 0 && uni(rng) < 0.5) p = nearestOf(anchor + (uni(rng) < 0.5 ? 2 : -2), tones, lo, hi);
            } else if (st == MelodyStyle::Arp) {
                // walk the chord tones
                std::vector<int> up; for (int n = lo - 12; n <= hi + 12; n++) if (hasPc(core, n)) up.push_back(n);
                size_t k = 0; while (k + 1 < up.size() && up[k] < prev) k++;
                long idx = (long)k + c[i]; idx = std::clamp<long>(idx, 0, (long)up.size() - 1);
                p = up[(size_t)idx];
            } else {
                p = scaleStep(prev, c[i], pcs);
                if (strong || lastOfAnswer || longNote) p = nearestOf(p, lastOfAnswer ? core : tones, lo, hi);
                // keep the passing notes off clashes with the chord (a half step above a chord tone, on a long note)
                if (!hasPc(tones, p) && hasPc(tones, p - 1) && r.size() > i + 1 && r[i + 1] - r[i] >= 1.0) p = scaleStep(p, -1, pcs);
            }
            // stay in range: bounce back inside
            while (p > hi) p = scaleStep(p, -2, pcs);
            while (p < lo) p = scaleStep(p, 2, pcs);
            // counter melodies move by step to the nearest guide tone (3rd or 7th)
            if (st == MelodyStyle::Counter) {
                std::vector<int> guide; const auto& q = qualityIntervals(ch.q);
                if (q.size() > 1) guide.push_back(pcOf(ch.root + q[1]));
                if (q.size() > 3) guide.push_back(pcOf(ch.root + q[3])); else if (q.size() > 2) guide.push_back(pcOf(ch.root + q[2]));
                p = nearestOf(prev < 0 ? mp.centre : prev, guide, lo, hi);
            }
            int vel = strong ? 104 : inBeat < 1e-9 ? 94 : 82;
            vel += (int)((uni(rng) - 0.5) * 12);
            out.push_back({ p, t, 0.25, std::clamp(vel, 30, 127), false });
            prev = p;
        }
        if (answer && prev >= 0) anchor = prev;
    }
    // lengths: up to the next note, shaped by style; answers and phrase ends ring
    for (size_t i = 0; i < out.size(); i++) {
        const double next = i + 1 < out.size() ? out[i + 1].start : total;
        const double gap = std::max(0.05, next - out[i].start);
        double len;
        switch (st) {
            case MelodyStyle::TrapLead: len = std::min(gap * 0.8, 0.75); break;
            case MelodyStyle::Arp: len = std::min(gap * 0.85, 0.5); break;
            case MelodyStyle::BoomBap: len = std::min(gap * 0.7, 1.5); break;
            case MelodyStyle::Counter: len = gap - 0.03; break;
            case MelodyStyle::MelodicRap: len = gap < 0.4 ? gap * 0.92 : std::min(gap - 0.06, 2.0); break;
            default: len = gap < 0.6 ? gap * 0.9 : std::min(gap - 0.08, 2.5); break;
        }
        out[i].len = std::max(0.06, len);
    }
    if (mp.swing > 0)
        for (auto& n : out) {
            const double inBeat = n.start - std::floor(n.start + 1e-9);
            const bool off16 = std::abs(inBeat - 0.25) < 1e-6 || std::abs(inBeat - 0.75) < 1e-6;
            const bool off8 = std::abs(inBeat - 0.5) < 1e-6;
            const double d = off16 ? mp.swing * 0.0833 : off8 ? mp.swing * 0.06 : 0;
            if (d > 0) { n.start += d; n.len = std::max(0.06, n.len - d); }
        }
    for (auto& n : out) n.pitch = std::clamp(n.pitch, 0, 127);
    return out;
}

// ---------------------------------------------------------------- chord detection (for dropped MIDI files)
inline Chord detectChord(const std::vector<int>& notes) {
    Chord best; best.q = Q::Power;
    if (notes.empty()) return best;
    int low = 999; std::array<double, 12> w{};
    for (int n : notes) { w[(size_t)pcOf(n)] += 1; low = std::min(low, n); }
    int distinct = 0; for (double x : w) distinct += x > 0;
    if (distinct == 1) { best.root = pcOf(low); best.q = Q::Power; return best; }
    double bestScore = -1e9;
    const Q qs[] = { Q::Maj, Q::Min, Q::Dom7, Q::Maj7, Q::Min7, Q::HalfDim, Q::Dim7, Q::Dim, Q::Aug, Q::Sus2, Q::Sus4, Q::Maj6, Q::Min6, Q::MinMaj7, Q::Power };
    for (int r = 0; r < 12; r++) for (Q q : qs) {
        const auto& iv = qualityIntervals(q);
        double sc = 0; std::array<bool, 12> in{};
        for (int i : iv) { in[(size_t)pcOf(r + i)] = true; sc += w[(size_t)pcOf(r + i)] > 0 ? 1.0 : (i == 7 ? -0.3 : -1.2); }
        for (int pc = 0; pc < 12; pc++) if (w[(size_t)pc] > 0 && !in[(size_t)pc]) { const int d = pcOf(pc - r); sc -= (d == 2 || d == 5 || d == 9) ? 0.45 : 0.9; }
        if (pcOf(low) == r) sc += 0.6;
        sc -= 0.05 * (double)iv.size();   // the simpler name when tied
        if (q == Q::Maj6 || q == Q::Min6) sc -= 0.25;   // prefer the m7 / maj reading of the same notes
        if (sc > bestScore) { bestScore = sc; best = Chord{ r, q }; }
    }
    // extensions present
    const auto has = [&](int iv) { return w[(size_t)pcOf(best.root + iv)] > 0; };
    if (best.q != Q::Power) {
        if (has(1) && best.q == Q::Dom7) best.ext = Ext::FlatNine;
        else if (has(9) && hasSeventh(best.q) && best.q != Q::Dim7) best.ext = Ext::Thirteen;
        else if ((has(5) && minorThird(best.q)) && hasSeventh(best.q)) best.ext = Ext::Eleven;
        else if (has(2)) best.ext = Ext::Nine;
    }
    // inversion from the lowest note
    const auto& iv = qualityIntervals(best.q);
    for (size_t i = 1; i < iv.size(); i++) if (pcOf(best.root + iv[i]) == pcOf(low)) best.inv = (int)i;
    return best;
}
// Chord changes in a set of notes, at half-beat resolution. Gaps hold the previous chord.
inline std::vector<Slot> chordsFromNotes(const std::vector<Note>& notes) {
    std::vector<Slot> out;
    if (notes.empty()) return out;
    double end = 0; for (auto& n : notes) end = std::max(end, n.start + n.len);
    const double res = 0.5;
    const int cells = std::max(1, (int)std::ceil(end / res - 1e-6));
    std::vector<Chord> per((size_t)cells); std::vector<bool> any((size_t)cells, false);
    for (int c = 0; c < cells; c++) {
        const double a = c * res, b = a + res;
        std::vector<int> sounding;
        for (auto& n : notes) if (n.start < b - 0.05 && n.start + n.len > a + 0.05) sounding.push_back(n.pitch);
        if (sounding.empty()) continue;
        any[(size_t)c] = true; per[(size_t)c] = detectChord(sounding);
    }
    // a leading gap takes the first chord
    int firstAny = 0; while (firstAny < cells && !any[(size_t)firstAny]) firstAny++;
    if (firstAny == cells) return out;
    for (int c = 0; c < firstAny; c++) per[(size_t)c] = per[(size_t)firstAny];
    for (int c = firstAny + 1; c < cells; c++) if (!any[(size_t)c]) per[(size_t)c] = per[(size_t)c - 1];
    for (int c = 0; c < cells; c++) {
        if (!out.empty() && out.back().chord == per[(size_t)c]) out.back().beats += res;
        else out.push_back({ per[(size_t)c], res });
    }
    // fold half-beat blips into their neighbour
    for (size_t i = 0; i < out.size();) {
        if (out[i].beats < 1.0 - 1e-9 && out.size() > 1) {
            if (i > 0) out[i - 1].beats += out[i].beats; else out[i + 1].beats += out[i].beats;
            out.erase(out.begin() + (long)i);
            if (i > 0 && i < out.size() && out[i - 1].chord == out[i].chord) { out[i - 1].beats += out[i].beats; out.erase(out.begin() + (long)i); }
        } else i++;
    }
    // round the total up to a whole bar
    const double tot = totalBeats(out), bars = std::ceil(tot / 4 - 1e-9) * 4;
    if (!out.empty() && bars > tot) out.back().beats += bars - tot;
    return out;
}

// ---------------------------------------------------------------- MIDI files
namespace detail {
inline void vlq(std::vector<uint8_t>& o, uint32_t v) {
    uint8_t b[5]; int n = 0; b[n++] = (uint8_t)(v & 0x7f);
    while (v >>= 7) b[n++] = (uint8_t)((v & 0x7f) | 0x80);
    while (n) o.push_back(b[--n]);
}
}
// A type 0 Standard MIDI File (960 ticks per quarter). bpm <= 0 leaves the tempo to the host.
inline std::vector<uint8_t> writeMidi(const std::vector<Note>& notes, double bpm, const std::string& name) {
    const int ppq = 960;
    struct Ev { uint32_t t; int order; uint8_t a, b, c; };
    std::vector<Ev> ev;
    for (auto& n : notes) {
        const uint32_t on = (uint32_t)std::lround(std::max(0.0, n.start) * ppq);
        const uint32_t off = std::max(on + 1, (uint32_t)std::lround(std::max(0.0, n.start + n.len) * ppq));
        ev.push_back({ on, 1, 0x90, (uint8_t)std::clamp(n.pitch, 0, 127), (uint8_t)std::clamp(n.vel, 1, 127) });
        ev.push_back({ off, 0, 0x80, (uint8_t)std::clamp(n.pitch, 0, 127), 0 });
    }
    std::stable_sort(ev.begin(), ev.end(), [](const Ev& x, const Ev& y) { return x.t != y.t ? x.t < y.t : x.order < y.order; });
    std::vector<uint8_t> trk;
    auto meta = [&](uint8_t type, const std::vector<uint8_t>& data) { trk.push_back(0); trk.push_back(0xff); trk.push_back(type); detail::vlq(trk, (uint32_t)data.size()); trk.insert(trk.end(), data.begin(), data.end()); };
    meta(0x03, std::vector<uint8_t>(name.begin(), name.end()));
    meta(0x58, { 4, 2, 24, 8 });
    if (bpm > 0) { const uint32_t us = (uint32_t)std::lround(60000000.0 / bpm); meta(0x51, { (uint8_t)(us >> 16), (uint8_t)(us >> 8), (uint8_t)us }); }
    uint32_t last = 0;
    for (auto& e : ev) { detail::vlq(trk, e.t - last); last = e.t; trk.push_back(e.a); trk.push_back(e.b); trk.push_back(e.c); }
    trk.push_back(0); trk.push_back(0xff); trk.push_back(0x2f); trk.push_back(0);
    std::vector<uint8_t> f = { 'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, (uint8_t)(ppq >> 8), (uint8_t)(ppq & 0xff), 'M', 'T', 'r', 'k' };
    const uint32_t L = (uint32_t)trk.size();
    f.push_back((uint8_t)(L >> 24)); f.push_back((uint8_t)(L >> 16)); f.push_back((uint8_t)(L >> 8)); f.push_back((uint8_t)L);
    f.insert(f.end(), trk.begin(), trk.end());
    return f;
}

// Calls fn(index, offsetBeats) for each time in `times` (beats, within a loop of `loop` beats) that falls in [a, b).
template <class Fn> void eventsInRange(const std::vector<double>& times, double loop, double a, double b, Fn&& fn) {
    if (loop <= 0 || b <= a) return;
    const double k0 = std::floor(a / loop);
    for (double k = k0; k * loop < b; k += 1)
        for (size_t i = 0; i < times.size(); i++) { const double t = k * loop + times[i]; if (t >= a && t < b) fn(i, t - a); }
}
} // namespace lgn::theory
