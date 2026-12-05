// LGN Resonator: tunes any sound to your chords. Drums, hats, noise, a sample or a vocal ring through up to 24
// strings tuned to the chord, which glide to the next chord as it changes. The chord comes from LGN Progression
// (in time with FL's song position), from MIDI notes you play into it, or from a key and chord type you pick.
#include "../common/Harmony.h"
#include "../dsp/Resonator.h"

namespace {
#include "Presets.inc"
using namespace lgn;
namespace th = lgn::theory;
using station::ink; using station::dim; using station::faint;

const juce::Colour kAccent{ 0xff3ee6e0 };   // glass cyan
enum Source { fromProgression, fromMidi, fromKey };

// chord types for Key mode, as intervals over the key
const std::vector<int> kKeyChords[] = { { 0, 7 }, { 0, 4, 7 }, { 0, 3, 7 }, { 0, 4, 7, 11 }, { 0, 3, 7, 10 }, { 0, 3, 7, 10, 14 }, { 0, 2, 7 }, { 0, 2, 4, 7, 9 }, { 0, 3, 5, 7, 10 } };
const char* kKeyChordNames[] = { "Root + 5th", "Major", "Minor", "Major 7", "Minor 7", "Minor 9", "Sus 2", "Major pentatonic", "Minor pentatonic" };

// The progression as the audio thread needs it: chord lengths and pitch-class masks.
struct Track {
    static constexpr int kMax = 32;
    int count = 0; double loop = 0;
    std::array<double, kMax> start{}, beats{}; std::array<uint16_t, kMax> mask{};
};
uint16_t maskOf(const std::vector<int>& pcs) { uint16_t m = 0; for (int pc : pcs) m |= (uint16_t)(1u << th::pcOf(pc)); return m; }

class ResonatorProcessor : public Processor, private juce::Timer {
public:
    ResonatorProcessor() : Processor("LGNResonator", layout()) {
        setPresets(factoryPresets(), presetKeep());
        for (auto& e : uiEnergy) e = 0;
        for (auto& n : uiNote) n = -1;
        pollLink(true);
        startTimerHz(5);
    }
    ~ResonatorProcessor() override { stopTimer(); }
    static param::Layout layout() {
        using namespace param;
        Layout l;
        addChoice(l, "source", "Chords From", { "Progression", "MIDI", "Key" }, 0);
        addChoice(l, "key", "Key", { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 9);
        addChoice(l, "chord", "Chord", { kKeyChordNames[0], kKeyChordNames[1], kKeyChordNames[2], kKeyChordNames[3], kKeyChordNames[4], kKeyChordNames[5], kKeyChordNames[6], kKeyChordNames[7], kKeyChordNames[8] }, 4);
        addChoice(l, "mode", "Body", { "Strings", "Hollow", "Glass" }, 0);
        addChoice(l, "register", "Register", { "Low", "Mid", "High" }, 1);
        addChoice(l, "octaves", "Octaves", { "1", "2", "3", "4" }, 1);
        addMs(l, "decay", "Decay", 50, 10000, 1500, 1200);
        addPct(l, "tone", "Tone", 60);
        addMs(l, "glide", "Glide", 1, 1000, 60, 120);
        addPct(l, "width", "Width", 70);
        addDb(l, "input", "Input", -24, 24, 0);
        addPct(l, "mix", "Mix", 50);
        addDb(l, "output", "Output", -24, 12, 0);
        return l;
    }

    // ------------------------------------------------------------ display (read by the editor)
    std::array<std::atomic<float>, ResonatorBank::kMax> uiEnergy;
    std::array<std::atomic<int>, ResonatorBank::kMax> uiNote;
    std::atomic<int> uiMask{ 0 }, uiSlot{ -1 }, uiCount{ 0 };
    std::atomic<bool> uiFollowing{ false };
    // message thread: the linked progression, for names
    std::vector<th::Slot> slots; int linkKey = 0; th::Scale linkScale = th::Scale::Minor; bool haveLink = false;
    int uiVersion = 0;

    bool flats() const {
        const int src = juce::roundToInt(p("source"));
        if (src == fromProgression && haveLink) return th::useFlats(linkKey, linkScale);
        const int k = juce::roundToInt(p("key")); return k == 1 || k == 3 || k == 5 || k == 8 || k == 10;
    }
    juce::String chordName() const {
        const int src = juce::roundToInt(p("source"));
        const int slot = uiSlot.load();
        if (src == fromProgression && haveLink && slot >= 0 && slot < (int)slots.size()) return th::chordNameIn(slots[(size_t)slot].chord, linkKey, linkScale);
        const int mask = uiMask.load();
        if (src == fromKey) { const int k = juce::roundToInt(p("key")); return juce::String(th::noteName(k, flats())) + " " + kKeyChordNames[juce::jlimit(0, 8, juce::roundToInt(p("chord")))]; }
        std::vector<int> pcs; for (int i = 0; i < 12; i++) if (mask & (1 << i)) pcs.push_back(60 + i);
        if (pcs.empty()) return "-";
        if (pcs.size() > 4 && src == fromMidi) { /* fall through: name it as best we can */ }
        return th::chordName(th::detectChord(pcs), flats());
    }
    juce::String status() const {
        const int src = juce::roundToInt(p("source"));
        if (src == fromProgression) {
            if (!haveLink) return "Open LGN Progression to link its chords. Until then: the key below.";
            return uiFollowing.load() ? "Following LGN Progression in time with the song" : "Linked to LGN Progression. Play the song to follow the changes.";
        }
        if (src == fromMidi) return uiMask.load() ? "Playing the notes you send in (held after you let go)" : "Play notes into this channel. Until then: the key below.";
        return "Ringing the key and chord below";
    }

    // ------------------------------------------------------------ audio
    bool acceptsMidi() const override { return true; }
    void prepareToPlay(double sr, int) override { sampleRate = sr; bank.prepare(sr); held.fill(false); midiMask = 0; }
    void reset() override { bank.reset(); }
    void processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) override {
        juce::ScopedNoDenormals nd;
        const int n = buf.getNumSamples(), ch = juce::jmin(2, getTotalNumInputChannels());
        for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); c++) buf.clear(c, 0, n);
        meterInput(buf, n);
        // MIDI: the held notes, latched after release
        bool changed = false;
        for (const auto m : midi) {
            const auto msg = m.getMessage();
            if (msg.isNoteOn()) { if (!anyHeld()) midiMask = 0; held[(size_t)msg.getNoteNumber()] = true; changed = true; }
            else if (msg.isNoteOff()) held[(size_t)msg.getNoteNumber()] = false;
        }
        if (changed) { uint16_t m = 0; for (int i = 0; i < 128; i++) if (held[(size_t)i]) m |= (uint16_t)(1u << (i % 12)); midiMask = m; }
        {   const juce::SpinLock::ScopedTryLockType l(trackLock);
            if (l.isLocked() && trackVersion != trackSeen) { track = pending; trackSeen = trackVersion; } }

        const int src = juce::roundToInt(p("source"));
        const int key = juce::roundToInt(p("key"));
        uint16_t mask = 0; bool following = false;
        {   std::vector<int> pcs; for (int i : kKeyChords[juce::jlimit(0, 8, juce::roundToInt(p("chord")))]) pcs.push_back(key + i);
            mask = maskOf(pcs); }
        int root = key;
        if (src == fromProgression && track.count > 0) {
            if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition())
                if (pos->getIsPlaying()) if (auto q = pos->getPpqPosition()) {
                    const double b = std::fmod(std::fmod(*q, track.loop) + track.loop, track.loop);
                    for (int i = 0; i < track.count; i++) if (b >= track.start[(size_t)i] - 1e-9 && b < track.start[(size_t)i] + track.beats[(size_t)i]) { slot = i; break; }
                    following = true;
                }
            slot = juce::jlimit(0, track.count - 1, slot);
            mask = track.mask[(size_t)slot]; root = track.root[(size_t)slot];
        } else if (src == fromMidi && midiMask) {
            mask = midiMask;
            for (int i = 0; i < 128; i++) if (held[(size_t)i]) { root = i % 12; break; }
            if (!anyHeld()) root = lastMidiRoot; else lastMidiRoot = root;
        }
        // pitch classes from the root up, so the lowest string is the root
        std::vector<int>& pcs = pcsScratch; pcs.clear();
        for (int i = 0; i < 12; i++) { const int pc = (root + i) % 12; if (mask & (1 << pc)) pcs.push_back(pc); }
        static const int bases[] = { 36, 48, 60 };
        const int base = bases[juce::jlimit(0, 2, juce::roundToInt(p("register")))] + th::pcOf(root) - (th::pcOf(root) > 6 ? 12 : 0);
        int notes[ResonatorBank::kMax];
        const int count = resonatorNotes(pcs, base, 1 + juce::roundToInt(p("octaves")), notes);
        bank.setNotes(notes, count);

        ResonatorBank::Settings s;
        s.mode = juce::roundToInt(p("mode")); s.decaySec = p("decay") / 1000.0; s.tone = p("tone") / 100.0; s.glideSec = p("glide") / 1000.0;
        s.width = p("width") / 100.0; s.inputDb = p("input"); s.mix = p("mix") / 100.0; s.outputDb = p("output");
        bank.set(s);
        float* L = buf.getWritePointer(0); float* R = ch > 1 ? buf.getWritePointer(1) : L;
        if (ch > 1) bank.process(L, R, n);
        else { mono.resize((size_t)n); std::copy(L, L + n, mono.begin()); bank.process(L, mono.data(), n); }

        for (int i = 0; i < ResonatorBank::kMax; i++) { uiEnergy[(size_t)i] = bank.voiceEnergy(i); uiNote[(size_t)i] = bank.voiceNote(i); }
        uiMask = mask; uiSlot = src == fromProgression && track.count > 0 ? slot : -1; uiCount = count; uiFollowing = following;
        meterOutput(buf, n);
    }
    double getTailLengthSeconds() const override { return 10.0; }
    juce::AudioProcessorEditor* createEditor() override;

private:
    bool anyHeld() const { for (bool h : held) if (h) return true; return false; }
    void pollLink(bool force) {
        const auto f = harmony::Link::file();
        if (!f.existsAsFile()) return;
        const auto mod = f.getLastModificationTime().toMilliseconds();
        if (!force && mod == linkModified) return;
        linkModified = mod;
        if (auto l = harmony::Link::read()) {
            slots = l->slots; linkKey = l->key; linkScale = l->scale; haveLink = !slots.empty();
            TrackWithRoots t; double at = 0;
            t.count = std::min<int>((int)slots.size(), Track::kMax);
            for (int i = 0; i < t.count; i++) {
                const auto& sl = slots[(size_t)i];
                t.start[(size_t)i] = at; t.beats[(size_t)i] = sl.beats; at += sl.beats;
                t.mask[(size_t)i] = maskOf(th::pitchClasses(sl.chord)); t.root[(size_t)i] = sl.chord.root;
            }
            t.loop = at;
            const juce::SpinLock::ScopedLockType lk(trackLock);
            pending = t; trackVersion++;
            uiVersion++;
        }
    }
    void timerCallback() override { pollLink(false); }

    struct TrackWithRoots : Track { std::array<int, kMax> root{}; };
    TrackWithRoots track, pending; juce::SpinLock trackLock; uint64_t trackVersion = 1, trackSeen = 0;
    juce::int64 linkModified = 0;
    ResonatorBank bank; double sampleRate = 48000;
    std::array<bool, 128> held{}; uint16_t midiMask = 0; int lastMidiRoot = 0; int slot = 0;
    std::vector<int> pcsScratch = std::vector<int>(24); std::vector<float> mono;
};

// ---------------------------------------------------------------- the strings, vibrating with what they ring
class Harp : public juce::Component {
public:
    explicit Harp(ResonatorProcessor& p) : proc(p) { level.fill(0); }
    void tick() {
        phase += 0.55f;
        for (int i = 0; i < ResonatorBank::kMax; i++) {
            const float e = juce::jlimit(0.0f, 1.0f, std::sqrt(proc.uiEnergy[(size_t)i].load()) * 2.2f);
            level[(size_t)i] += (e - level[(size_t)i]) * (e > level[(size_t)i] ? 0.6f : 0.18f);
        }
        repaint();
    }
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        station::drawWell(g, r, 8);
        r = r.reduced(18, 14);
        std::vector<std::pair<int, int>> strings;   // (voice, note)
        for (int i = 0; i < ResonatorBank::kMax; i++) { const int n = proc.uiNote[(size_t)i].load(); if (n >= 0) strings.push_back({ i, n }); }
        if (strings.empty()) { g.setColour(faint); g.setFont(station::mono(12.0f)); g.drawText("no strings", r, juce::Justification::centred); return; }
        const int k = (int)strings.size();
        const float gap = r.getWidth() / (float)k;
        const float top = r.getY() + 14, bottom = r.getBottom() - 22;
        // the frame: a rail at the top and bottom
        g.setColour(ink.withAlpha(0.18f));
        g.fillRoundedRectangle(r.getX() - 6, top - 6, r.getWidth() + 12, 3, 1.5f);
        g.fillRoundedRectangle(r.getX() - 6, bottom + 3, r.getWidth() + 12, 3, 1.5f);
        for (int s = 0; s < k; s++) {
            const int v = strings[(size_t)s].first, note = strings[(size_t)s].second;
            const float x = r.getX() + gap * (s + 0.5f);
            const float lv = level[(size_t)v];
            const float thick = juce::jmap((float)juce::jlimit(30, 96, note), 30.0f, 96.0f, 3.2f, 1.0f);
            const float amp = std::min(gap * 0.42f, 3.0f + gap * 0.4f) * lv;
            // a standing wave: the string bows out between the rails, flickering at a rate that rises with pitch
            juce::Path pth;
            const float speed = 0.35f + (note - 30) * 0.02f;
            const int segs = 40;
            for (int j = 0; j <= segs; j++) {
                const float t = (float)j / segs, y = top + (bottom - top) * t;
                const float dx = amp * std::sin(juce::MathConstants<float>::pi * t) * std::sin(phase * speed + v * 1.3f)
                               + amp * 0.3f * std::sin(juce::MathConstants<float>::twoPi * t) * std::sin(phase * speed * 2.1f + v);
                if (j == 0) pth.startNewSubPath(x + dx, y); else pth.lineTo(x + dx, y);
            }
            if (lv > 0.05f) { g.setColour(kAccent.withAlpha(0.18f * lv)); g.strokePath(pth, juce::PathStrokeType(thick + 7.0f * lv, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
            g.setColour(kAccent.interpolatedWith(juce::Colours::white, 0.35f * lv).withAlpha(0.45f + 0.55f * std::min(1.0f, lv * 1.5f)));
            g.strokePath(pth, juce::PathStrokeType(thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            // pegs and names
            g.setColour(ink.withAlpha(0.55f)); g.fillEllipse(x - 3, top - 8, 6, 6);
            g.setColour(lv > 0.3f ? ink : dim); g.setFont(station::mono(gap < 34 ? 9.0f : 11.0f, lv > 0.3f));
            g.drawText(juce::String(th::noteName(note, proc.flats())) + juce::String(note / 12 - 1), juce::Rectangle<float>(x - gap / 2, bottom + 8, gap, 14), juce::Justification::centred);
        }
    }
private:
    ResonatorProcessor& proc;
    std::array<float, ResonatorBank::kMax> level{};
    float phase = 0;
};

// The twelve notes, lit for the chord that's ringing.
class NoteLights : public juce::Component {
public:
    explicit NoteLights(ResonatorProcessor& p) : proc(p) {}
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        const int mask = proc.uiMask.load();
        const float w = r.getWidth() / 12.0f;
        for (int i = 0; i < 12; i++) {
            auto c = juce::Rectangle<float>(r.getX() + w * i, r.getY(), w, r.getHeight()).reduced(2.5f, 0);
            const bool on = mask & (1 << i);
            const bool black = i == 1 || i == 3 || i == 6 || i == 8 || i == 10;
            station::drawPlate(g, c, 5, 1.0f);
            if (on) { g.setColour(kAccent.withAlpha(0.85f)); g.fillRoundedRectangle(c.reduced(2), 4); station::drawGlow(g, c.reduced(2), 4, kAccent, 0.6f); }
            else if (black) { g.setColour(ink.withAlpha(0.06f)); g.fillRoundedRectangle(c.reduced(2), 4); }
            g.setColour(on ? juce::Colours::black.withAlpha(0.8f) : dim); g.setFont(station::mono(11.0f, on));
            g.drawText(th::noteName(i, proc.flats()), c, juce::Justification::centred);
        }
    }
private:
    ResonatorProcessor& proc;
};

// ---------------------------------------------------------------- the editor
class ResonatorEditor : public Editor {
public:
    explicit ResonatorEditor(ResonatorProcessor& p)
        : Editor(p, "Resonator", "Tune anything to your chords", kAccent, 1100, 780), rp(p), harp(p), lights(p),
          source(p.apvts, "source"), key(p.apvts, "key", "Key"), chord(p.apvts, "chord", "Chord"),
          mode(p.apvts, "mode"), reg(p.apvts, "register"), octaves(p.apvts, "octaves"),
          decay(p.apvts, "decay", "Decay"), tone(p.apvts, "tone", "Tone"), glide(p.apvts, "glide", "Glide"), width(p.apvts, "width", "Width"),
          input(p.apvts, "input", "Input"), mix(p.apvts, "mix", "Mix"), output(p.apvts, "output", "Output") {
        for (juce::Component* c : std::initializer_list<juce::Component*>{ &harp, &lights, &source, &key, &chord, &mode, &reg, &octaves, &decay, &tone, &glide, &width, &input, &mix, &output })
            body.addAndMakeVisible(c);
        key.box.setTooltip("The key for Key mode, and the fallback before Progression is open or MIDI is played");
        chord.box.setTooltip("The chord to ring in Key mode. The pentatonics tune to a whole scale that never clashes.");
        decay.slider.setTooltip("How long the strings ring");
        tone.slider.setTooltip("Dark and woody, up to bright and metallic");
        glide.slider.setTooltip("How long the strings take to slide to the next chord");
        width.slider.setTooltip("Spreads the strings across the stereo field");
        input.slider.setTooltip("How hard the sound hits the strings");
        mix.slider.setTooltip("Dry sound versus the strings");
        setReady();
    }
protected:
    void layout(juce::Rectangle<int> r) override {
        chordArea = r.removeFromTop(170); r.removeFromTop(12);
        {   auto a = chordArea.reduced(14, 10).withTrimmedTop(station::kModuleTitle - 10);
            nameArea = a.removeFromRight(300);
            a.removeFromRight(14);
            auto row = a.removeFromTop(30);
            sourceLabel = row.removeFromLeft(96); source.setBounds(row.removeFromLeft(330));
            a.removeFromTop(8);
            auto row2 = a.removeFromTop(48);
            key.setBounds(row2.removeFromLeft(130)); row2.removeFromLeft(10);
            chord.setBounds(row2.removeFromLeft(200)); row2.removeFromLeft(14);
            statusArea = row2;
            a.removeFromTop(8);
            lights.setBounds(a.removeFromTop(30)); }
        harpArea = r.removeFromTop(300); r.removeFromTop(12);
        harp.setBounds(harpArea.reduced(12, 10).withTrimmedTop(station::kModuleTitle - 10));
        mixArea = r.removeFromRight(330); r.removeFromRight(12); bodyArea = r;
        {   auto a = bodyArea.reduced(14, 10).withTrimmedTop(station::kModuleTitle - 10);
            auto row = a.removeFromTop(28);
            mode.setBounds(row.removeFromLeft(270)); row.removeFromLeft(14);
            reg.setBounds(row.removeFromLeft(190)); row.removeFromLeft(14);
            octLabel = row.removeFromLeft(66); octaves.setBounds(row.removeFromLeft(150));
            a.removeFromTop(8);
            const int w = a.getWidth() / 4;
            for (Dial* d : { &decay, &tone, &glide, &width }) d->setBounds(a.removeFromLeft(w)); }
        {   auto a = mixArea.reduced(14, 10).withTrimmedTop(station::kModuleTitle - 10);
            a.removeFromTop(36);
            const int w = a.getWidth() / 3;
            for (Dial* d : { &input, &mix, &output }) d->setBounds(a.removeFromLeft(w)); }
    }
    void paintBody(juce::Graphics& g) override {
        module(g, chordArea, "Chord", "RS-01");
        module(g, harpArea, "Strings", "RS-02");
        module(g, bodyArea, "Resonator", "RS-03");
        module(g, mixArea, "Mix", "RS-04");
        station::drawCaps(g, "From", sourceLabel.toFloat(), juce::Justification::centredLeft, 10.0f, dim);
        station::drawCaps(g, "Octaves", octLabel.toFloat(), juce::Justification::centredLeft, 10.0f, dim);
        g.setColour(dim); g.setFont(station::mono(11.5f));
        g.drawFittedText(rp.status(), statusArea.withTrimmedTop(16), juce::Justification::centredLeft, 2);
        // the chord that's ringing, big
        auto n = nameArea.toFloat();
        station::drawWell(g, n, 8);
        station::drawCaps(g, "Ringing", n.removeFromTop(26).reduced(12, 0).withTrimmedTop(8), juce::Justification::centredLeft, 10.0f, dim);
        g.setColour(ink); g.setFont(station::sans(40.0f, station::bold));
        g.drawFittedText(shownName, n.reduced(12, 4).toNearestInt(), juce::Justification::centred, 1, 0.5f);
        g.setColour(dim); g.setFont(station::mono(11.0f));
        g.drawText(juce::String(rp.uiCount.load()) + " strings", n.removeFromBottom(20).reduced(12, 0), juce::Justification::centredRight);
    }
    void tick() override {
        harp.tick();
        const auto nm = rp.chordName(); const auto st = rp.status(); const int mask = rp.uiMask.load(), cnt = rp.uiCount.load();
        if (nm != shownName || st != shownStatus || mask != shownMask || cnt != shownCount) {
            shownName = nm; shownStatus = st; shownMask = mask; shownCount = cnt;
            lights.repaint(); body.repaint(chordArea);
        }
    }
private:
    ResonatorProcessor& rp;
    Harp harp; NoteLights lights;
    Segments source; Choice key, chord; Segments mode, reg, octaves;
    Dial decay, tone, glide, width, input, mix, output;
    juce::Rectangle<int> chordArea, harpArea, bodyArea, mixArea, nameArea, statusArea, sourceLabel, octLabel;
    juce::String shownName, shownStatus; int shownMask = -1, shownCount = -1;
};

juce::AudioProcessorEditor* ResonatorProcessor::createEditor() { return new ResonatorEditor(*this); }
} // namespace

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ResonatorProcessor(); }
