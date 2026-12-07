// LGN Progression: a chord progression writer. Pick a key and a mood, generate or build eight chords from ranked
// suggestions, colour them with sevenths and extensions, choose a voicing and a rhythm, hear them on a preview
// keys sound (in time with the song or on its own), and drag the result into FL Studio's piano roll as MIDI.
// LGN Bassline follows whatever is written here.
// Guitar mode turns the chords into real six-string shapes (open, middle or high on the neck, each moving the
// least from the last), strums or picks them in a pattern, shows the fingering, and plays them on a modelled guitar.
#include "../common/Harmony.h"
#include "../dsp/Preview.h"
#include "../dsp/GuitarChords.h"
#include "../dsp/Guitar.h"

namespace {
#include "Presets.inc"
using namespace lgn;
namespace th = lgn::theory;
using station::ink; using station::dim; using station::faint;

const juce::Colour kAccent{ 0xffd66fd6 };   // orchid
constexpr int kSlots = 8;

juce::StringArray fromC(const char* const* n, int count) { juce::StringArray a; for (int i = 0; i < count; i++) a.add(n[i]); return a; }
const juce::StringArray kLengths{ "2 beats", "1 bar", "2 bars" };
const double kLengthBeats[] = { 2, 4, 8 };

class ProgressionProcessor : public Processor, private juce::Timer {
public:
    ProgressionProcessor() : Processor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true), "LGNProgression", layout()) {
        setPresets(factoryPresets(), presetKeep());
        locked.fill(false);
        std::vector<th::Chord> c(kSlots); std::vector<bool> l(kSlots, false);
        th::generate(c, l, 0, th::Scale::Minor, th::Mood::Soulful, 0.55, 1);
        for (int i = 0; i < kSlots; i++) chords[(size_t)i] = c[(size_t)i];
        rebuild();
        startTimerHz(20);
    }
    ~ProgressionProcessor() override { stopTimer(); }
    static param::Layout layout() {
        using namespace param;
        Layout l;
        addChoice(l, "key", "Key", fromC(th::keyNames(), 12), 0);
        addChoice(l, "scale", "Scale", fromC(th::scaleNames(), (int)th::Scale::count), 1);
        addChoice(l, "mood", "Mood", fromC(th::moodNames(), (int)th::Mood::count), 0);
        addPct(l, "complexity", "Colour", 55);
        addChoice(l, "chords", "Chords", { "2", "3", "4", "5", "6", "7", "8" }, 2);
        addChoice(l, "length", "Chord Length", kLengths, 1);
        addChoice(l, "voicing", "Voicing", fromC(th::voicingNames(), (int)th::Voicing::count), 0);
        addChoice(l, "octave", "Register", { "Low", "Mid", "High" }, 1);
        addChoice(l, "rhythm", "Rhythm", fromC(th::rhythmNames(), (int)th::Rhythm::count), 0);
        addMs(l, "strum", "Strum", 0, 120, 0, 30);
        addPct(l, "humanize", "Humanize", 15);
        addBool(l, "bass", "Bass Note", false);
        addChoice(l, "sound", "Preview Sound", { "Keys", "Pad", "Pluck", "Off" }, 0);
        addDb(l, "volume", "Volume", -30, 6, -6);
        addBool(l, "follow", "Play With Song", true);
        addChoice(l, "instrument", "Instrument", { "Keys", "Guitar" }, 0);
        addChoice(l, "gpattern", "Guitar Pattern", fromC(th::guitarPatternNames(), (int)th::GuitarPattern::count), 2);
        addChoice(l, "gposition", "Neck Position", fromC(th::guitarPositionNames(), (int)th::GuitarPosition::count), 0);
        addChoice(l, "gtone", "Guitar", { "Acoustic", "Nylon", "Electric" }, 0);
        return l;
    }

    // ------------------------------------------------------------ the progression (message thread)
    int count() const { return juce::roundToInt(p("chords")) + 2; }
    int key() const { return juce::roundToInt(p("key")); }
    th::Scale scale() const { return (th::Scale)juce::roundToInt(p("scale")); }
    th::Mood mood() const { return (th::Mood)juce::roundToInt(p("mood")); }
    double complexity() const { return p("complexity") / 100.0; }
    double beatsPerChord() const { return kLengthBeats[juce::jlimit(0, 2, juce::roundToInt(p("length")))]; }
    std::vector<th::Slot> slots() const {
        std::vector<th::Slot> s;
        for (int i = 0; i < count(); i++) s.push_back({ chords[(size_t)i], beatsPerChord() });
        return s;
    }
    juce::String name(const th::Chord& c) const { return th::chordNameIn(c, key(), scale()); }
    juce::String numeral(const th::Chord& c) const { return juce::String::fromUTF8(th::numeral(c, key()).c_str()); }

    void setChord(int i, th::Chord c) { if (!juce::isPositiveAndBelow(i, kSlots)) return; chords[(size_t)i] = c; changed(); }
    void toggleLock(int i) { if (juce::isPositiveAndBelow(i, kSlots)) { locked[(size_t)i] = !locked[(size_t)i]; changed(); } }
    void generate() {
        seed = (uint32_t)juce::Random::getSystemRandom().nextInt(1 << 30) + 1;
        std::vector<th::Chord> c(chords.begin(), chords.begin() + count());
        std::vector<bool> l(locked.begin(), locked.begin() + count());
        th::generate(c, l, key(), scale(), mood(), complexity(), seed);
        for (int i = 0; i < count(); i++) chords[(size_t)i] = c[(size_t)i];
        changed();
    }
    // re-colour every unlocked chord for the current mood and colour amount (keeps the roots)
    void recolour() {
        for (int i = 0; i < kSlots; i++) {
            if (locked[(size_t)i]) continue;
            auto& c = chords[(size_t)i];
            th::Chord plain{ c.root, c.q, th::Ext::None, c.inv };
            switch (c.q) {   // back to the triad underneath
                case th::Q::Maj7: case th::Q::Maj6: plain.q = th::Q::Maj; break;
                case th::Q::Min7: case th::Q::Min6: case th::Q::MinMaj7: plain.q = th::Q::Min; break;
                case th::Q::HalfDim: case th::Q::Dim7: plain.q = th::Q::Dim; break;
                default: break;
            }
            const int inv = std::min(c.inv, 2);
            c = th::colourize(plain, mood(), complexity()); c.inv = inv;
        }
        changed();
    }
    std::vector<th::Suggestion> suggestionsFor(int i) const {
        const int n = count();
        const th::Chord* prev = i > 0 ? &chords[(size_t)i - 1] : nullptr;
        const th::Chord* prev2 = i > 1 ? &chords[(size_t)i - 2] : nullptr;
        const th::Chord* towards = i + 1 < n ? &chords[(size_t)i + 1] : (n > 1 && i != 0 ? &chords[0] : nullptr);
        return th::suggest(key(), scale(), mood(), complexity(), prev, prev2, towards, 8);
    }
    void audition(int slot) { auditionReq = slot; }
    std::vector<th::Note> exportNotes() const {
        if (guitarMode()) { const auto sl = slots(); return th::guitarNotes(sl, th::guitarShapes(sl, position()), guitarStyle()); }
        return th::progressionNotes(slots(), style());
    }
    juce::File exportFile() const {
        juce::StringArray names; for (auto& s : slots()) names.add(name(s.chord));
        return harmony::writeTempMidi(exportNotes(), lastBpm.load(), juce::String(guitarMode() ? "LGN Progression Guitar - " : "LGN Progression - ") + names.joinIntoString(" "));
    }

    std::array<th::Chord, kSlots> chords{};
    std::array<bool, kSlots> locked{};
    int selected = 0;
    std::atomic<bool> ownPlay{ false };
    std::atomic<int> uiSlot{ -1 }; std::atomic<float> uiBeat{ -1 };
    std::atomic<double> lastBpm{ 90 };
    std::vector<std::vector<int>> uiVoicings;   // per slot, message thread
    std::vector<th::GuitarShape> uiShapes;      // per slot, guitar mode
    bool guitarMode() const { return p("instrument") > 0.5f; }
    int uiVersion = 0;                          // bumps whenever the progression or its playback changes

    // ------------------------------------------------------------ audio
    bool isBusesLayoutSupported(const BusesLayout& b) const override {
        const auto out = b.getMainOutputChannelSet();
        return b.inputBuses.isEmpty() && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
    }
    bool acceptsMidi() const override { return true; }
    void prepareToPlay(double sr, int) override { sampleRate = sr; keys.prepare(sr); guitar.set(guitarParams()); guitar.prepare(sr); heldSlot.fill(-1); auditionLeft = 0; auditionCount = 0; rebuild(); }
    void reset() override { keys.kill(); guitar.allNotesOff(); }
    void processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) override {
        juce::ScopedNoDenormals nd;
        const int n = buf.getNumSamples();
        buf.clear();
        shared.fetch(play, seen);
        keys.setSound(juce::roundToInt(p("sound")));
        const bool gtr = guitarMode();
        if (gtr != wasGuitar) { keys.allOff(); guitar.allNotesOff(); wasGuitar = gtr; }
        const int tone = juce::roundToInt(p("gtone"));
        if (tone != lastTone) { lastTone = tone; guitar.set(guitarParams()); }
        const bool silent = !gtr && juce::roundToInt(p("sound")) == 3;   // keys "Off"
        auto on = [&](int pitch, float vel, int offset) { if (silent) return; if (gtr) guitar.noteOn(pitch, vel, offset); else keys.noteOn(pitch, vel); };
        auto off = [&](int pitch) { if (gtr) guitar.noteOff(pitch, 0); else keys.noteOff(pitch); };
        // white keys from C3 up play slots 1-8 (and wrap)
        for (const auto m : midi) {
            const auto msg = m.getMessage();
            if (msg.isNoteOn()) {
                const int s = slotForKey(msg.getNoteNumber());
                if (s >= 0 && s < play.slots) { releaseHeld(msg.getNoteNumber()); heldSlot[(size_t)msg.getNoteNumber()] = s; playVoicing(s, msg.getFloatVelocity(), true); uiSlot = s; }
            } else if (msg.isNoteOff()) releaseHeld(msg.getNoteNumber());
            else if (msg.isAllNotesOff() || msg.isAllSoundOff()) { keys.allOff(); guitar.allNotesOff(); heldSlot.fill(-1); }
        }
        // clicks in the editor
        const int a = auditionReq.exchange(-1);
        if (a >= 0 && a < play.slots) { stopAudition(); playVoicing(a, 0.85f, false); auditionLeft = (int)(sampleRate * std::min(2.5, 0.4 + play.slotBeats[(size_t)a] * 60.0 / lastBpm.load())); uiSlot = a; }
        if (auditionLeft > 0) { auditionLeft -= n; if (auditionLeft <= 0) stopAudition(); }

        double from = 0, to = 0; bool restarted = false;
        const bool running = clock.advance(getPlayHead(), p("follow") > 0.5f, ownPlay.load(), n, sampleRate, from, to, restarted);
        lastBpm = clock.bpm;
        float* L = buf.getWritePointer(0); float* R = buf.getNumChannels() > 1 ? buf.getWritePointer(1) : nullptr;
        scratch.resize((size_t)n);
        float* RR = R ? R : scratch.data();
        if (running) {
            if (restarted) { keys.allOff(); guitar.allNotesOff(); }
            harmony::playLoop(play, from, to, restarted, n,
                [&](int pitch, int vel) { on(pitch, vel / 127.0f, 0); },
                [&](int pitch) { off(pitch); },
                [&](int o, int m) { keys.process(L + o, RR + o, m); guitar.process(L + o, RR + o, m); });
            const double pos = std::fmod(std::fmod(to, play.loop) + play.loop, play.loop);
            uiBeat = (float)pos;
            int s = 0; for (int i = 0; i < play.slots; i++) if (pos >= play.slotStart[(size_t)i]) s = i;
            uiSlot = s;
        } else {
            if (wasRunning) { keys.allOff(); guitar.allNotesOff(); }
            keys.process(L, RR, n); guitar.process(L, RR, n);
            uiBeat = -1;
            if (auditionLeft <= 0 && heldCount() == 0) uiSlot = -1;
        }
        wasRunning = running;
        const float g = juce::Decibels::decibelsToGain(p("volume"));
        buf.applyGain(0, 0, n, g);
        if (R) buf.applyGain(1, 0, n, g); else for (int i = 0; i < n; i++) L[i] = 0.5f * (L[i] + RR[i] * g);
        meterOutput(buf, n);
    }
    double getTailLengthSeconds() const override { return 3.0; }
    juce::AudioProcessorEditor* createEditor() override;

    // ------------------------------------------------------------ state
    void getStateInformation(juce::MemoryBlock& dest) override {
        auto st = apvts.copyState();
        st.setProperty("preset", currentPreset(), nullptr); st.setProperty("presetModified", presetModified(), nullptr);
        st.removeChild(st.getChildWithName("progression"), nullptr);
        std::vector<th::Slot> all; for (auto& c : chords) all.push_back({ c, 4 });
        auto t = harmony::slotsToTree(all, "progression");
        juce::StringArray lk; for (bool b : locked) lk.add(b ? "1" : "0");
        t.setProperty("locked", lk.joinIntoString(""), nullptr); t.setProperty("seed", (int)seed, nullptr); t.setProperty("selected", selected, nullptr);
        st.appendChild(t, nullptr);
        if (auto xml = st.createXml()) copyXmlToBinary(*xml, dest);
    }
    void setStateInformation(const void* data, int size) override {
        Processor::setStateInformation(data, size);
        auto t = apvts.state.getChildWithName("progression");
        if (t.isValid()) {
            auto s = harmony::slotsFromTree(t);
            for (int i = 0; i < kSlots && i < (int)s.size(); i++) chords[(size_t)i] = s[(size_t)i].chord;
            const auto lk = t.getProperty("locked").toString();
            for (int i = 0; i < kSlots; i++) locked[(size_t)i] = lk[i] == '1';
            seed = (uint32_t)(int)t.getProperty("seed", 1); selected = juce::jlimit(0, kSlots - 1, (int)t.getProperty("selected", 0));
        }
        changed();
    }

private:
    th::ProgressionStyle style() const {
        th::ProgressionStyle st;
        st.voicing = (th::Voicing)juce::roundToInt(p("voicing"));
        st.centre = 55 + 7 * juce::roundToInt(p("octave"));
        st.rhythm = (th::Rhythm)juce::roundToInt(p("rhythm"));
        st.bass = p("bass") > 0.5f;
        st.strumBeats = p("strum") / 1000.0 * lastBpm.load() / 60.0 / 3.0;   // the strum spans the voicing
        st.humanize = p("humanize") / 100.0;
        st.seed = seed;
        return st;
    }
    th::GuitarPosition position() const { return (th::GuitarPosition)juce::roundToInt(p("gposition")); }
    th::GuitarStyle guitarStyle() const {
        th::GuitarStyle g;
        g.pattern = (th::GuitarPattern)juce::roundToInt(p("gpattern"));
        const double ms = p("strum") > 0.5f ? p("strum") : 28.0;   // a hand always takes a moment to cross six strings
        g.strumBeats = ms / 1000.0 * lastBpm.load() / 60.0;
        g.humanize = p("humanize") / 100.0;
        g.seed = seed;
        return g;
    }
    GuitarParams guitarParams() const {
        GuitarParams g;
        g.mode = 1; g.strumMs = 0; g.humanize = 0; g.verbMix = 0.12; g.width = 0.6; g.volumeDb = 5;
        switch (juce::roundToInt(p("gtone"))) {
            case 1: g.body = 3; g.pick = 1; g.pickHard = 0.45; g.bright = 0.42; g.decayS = 3.0; g.pickPos = 0.2; g.verbMix = 0.15; break;      // nylon
            case 2: g.body = 0; g.pickup = 1; g.pickupPos = 0.3; g.amp = 1; g.driveDb = 4; g.cab = 1; g.chorus = 0.3; g.bright = 0.6; g.decayS = 3.5; g.verbMix = 0.16; g.volumeDb = 2; break;   // clean electric
            default: g.body = 1; g.pick = 0; g.pickHard = 0.55; g.bright = 0.55; g.decayS = 3.5; break;   // steel-string acoustic
        }
        return g;
    }
    void changed() { dirty = true; rebuild(); }
    void rebuild() {
        std::vector<std::vector<int>> v;
        const auto sl = slots();
        std::vector<th::Note> notes;
        std::vector<th::GuitarShape> shapes;
        if (guitarMode()) {
            shapes = th::guitarShapes(sl, position());
            notes = th::guitarNotes(sl, shapes, guitarStyle());
            for (auto& sh : shapes) v.push_back(sh.notes());
            if (style().bass) for (size_t i = 0; i < sl.size(); i++) notes.push_back({ th::bassNote(sl[i].chord, 36), th::totalBeats({ sl.begin(), sl.begin() + (long)i }), sl[i].beats - 0.02, 100, false });
        } else notes = th::progressionNotes(sl, style(), &v);
        std::sort(notes.begin(), notes.end(), [](const th::Note& a, const th::Note& b) { return a.start < b.start; });
        harmony::PlayData d;
        d.count = std::min<int>((int)notes.size(), harmony::PlayData::kMaxNotes);
        for (int i = 0; i < d.count; i++) d.notes[(size_t)i] = notes[(size_t)i];
        d.loop = th::totalBeats(sl);
        d.slots = (int)sl.size(); double t = 0;
        for (int i = 0; i < d.slots; i++) {
            d.slotStart[(size_t)i] = t; d.slotBeats[(size_t)i] = sl[(size_t)i].beats; t += sl[(size_t)i].beats;
            auto vv = v[(size_t)i];
            if (style().bass) vv.insert(vv.begin(), th::bassNote(sl[(size_t)i].chord, 36));
            d.voicingSize[(size_t)i] = std::min<int>((int)vv.size(), harmony::PlayData::kMaxVoice);
            for (int k = 0; k < d.voicingSize[(size_t)i]; k++) d.voicing[(size_t)i][(size_t)k] = vv[(size_t)k];
        }
        shared.publish(d);
        uiVoicings = v; uiShapes = shapes; uiVersion++;
        linkDue = juce::Time::getMillisecondCounter() + 250;
    }
    // parameters that change what plays: rebuild when they move (automation included)
    void timerCallback() override {
        double h = 0;
        for (auto* id : { "key", "scale", "chords", "length", "voicing", "octave", "rhythm", "strum", "humanize", "bass", "instrument", "gpattern", "gposition" }) h = h * 31.0 + p(id);
        h += lastBpm.load() * 0.001 * p("strum");
        if (h != paramHash) { paramHash = h; rebuild(); }
        if (linkDue && juce::Time::getMillisecondCounter() >= linkDue) {
            linkDue = 0;
            if (dirty || !linkedOnce) harmony::Link::write(key(), scale(), slots());
            linkedOnce = true; dirty = false;
        }
    }
    static int slotForKey(int note) {
        static const int white[12] = { 0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6 };
        if (white[note % 12] < 0) return -1;
        const int wi = (note / 12 - 4) * 7 + white[note % 12];   // C3 = 0
        return ((wi % kSlots) + kSlots) % kSlots;
    }
    void playVoicing(int s, float vel, bool fromKey) {
        // guitar: a down strum across the strings
        const int strumSamples = guitarMode() ? (int)(sampleRate * std::max(12.0, (double)p("strum")) * 0.001 / std::max(1, play.voicingSize[(size_t)s] - 1)) : 0;
        if (guitarMode() || juce::roundToInt(p("sound")) != 3)
            for (int k = 0; k < play.voicingSize[(size_t)s]; k++) {
                if (guitarMode()) guitar.noteOn(play.voicing[(size_t)s][(size_t)k], vel, k * strumSamples);
                else keys.noteOn(play.voicing[(size_t)s][(size_t)k], vel);
            }
        if (!fromKey) { auditionCount = play.voicingSize[(size_t)s]; for (int k = 0; k < auditionCount; k++) auditionNotes[(size_t)k] = play.voicing[(size_t)s][(size_t)k]; }
    }
    void stopAudition() { for (int k = 0; k < auditionCount; k++) { keys.noteOff(auditionNotes[(size_t)k]); guitar.noteOff(auditionNotes[(size_t)k], 0); } auditionCount = 0; auditionLeft = 0; }
    void releaseHeld(int note) {
        const int s = heldSlot[(size_t)note]; if (s < 0) return;
        heldSlot[(size_t)note] = -1;
        for (int k = 0; k < play.voicingSize[(size_t)s]; k++) { keys.noteOff(play.voicing[(size_t)s][(size_t)k]); guitar.noteOff(play.voicing[(size_t)s][(size_t)k], 0); }
    }
    int heldCount() const { int c = 0; for (int s : heldSlot) c += s >= 0; return c; }

    uint32_t seed = 1;
    bool dirty = false, linkedOnce = false; juce::uint32 linkDue = 0; double paramHash = -1;
    harmony::Shared shared; harmony::PlayData play; uint64_t seen = 0;
    harmony::Clock clock; bool wasRunning = false;
    PreviewKeys keys; GuitarDsp guitar; bool wasGuitar = false; int lastTone = -1; double sampleRate = 48000; std::vector<float> scratch;
    std::array<int, 128> heldSlot{};
    std::atomic<int> auditionReq{ -1 }; int auditionLeft = 0, auditionCount = 0; std::array<int, harmony::PlayData::kMaxVoice> auditionNotes{};
};

// ---------------------------------------------------------------- the chord timeline
class SlotStrip : public juce::Component {
public:
    explicit SlotStrip(ProgressionProcessor& p) : proc(p) {}
    std::function<void()> onSelect;
    void paint(juce::Graphics& g) override {
        const int n = proc.count();
        const int playing = proc.uiSlot.load();
        for (int i = 0; i < kSlots; i++) {
            auto r = cell(i);
            if (i >= n) {   // unused slots: an empty socket
                g.setColour(station::well.withAlpha(0.55f)); g.fillRoundedRectangle(r, 10);
                g.setColour(station::hairline); g.drawRoundedRectangle(r.reduced(0.5f), 10, 1.0f);
                station::drawCaps(g, juce::String(i + 1), r, juce::Justification::centred, 11.0f, faint);
                continue;
            }
            const auto& c = proc.chords[(size_t)i];
            const bool sel = i == proc.selected, live = i == playing, lock = proc.locked[(size_t)i];
            station::drawPlate(g, r, 10, 1.0f);
            if (live) { g.setColour(kAccent.withAlpha(0.13f)); g.fillRoundedRectangle(r, 10); g.setColour(kAccent.withAlpha(0.7f)); g.drawRoundedRectangle(r.reduced(3.0f), 8, 1.2f); }
            if (sel) { g.setColour(kAccent); g.drawRoundedRectangle(r.reduced(1.0f), 10, 2.0f); }
            auto t = r.reduced(10, 8);
            auto top = t.removeFromTop(16);
            station::drawCaps(g, juce::String(i + 1), top, juce::Justification::left, 10.0f, faint);
            g.setColour(sel ? kAccent : dim); g.setFont(station::mono(11.0f, true));
            g.drawText(proc.numeral(c), top, juce::Justification::right);
            auto bottom = t.removeFromBottom(14);
            if (lock) { drawLock(g, bottom.removeFromLeft(12).withSizeKeepingCentre(10, 12), kAccent); bottom.removeFromLeft(4); }
            g.setColour(faint); g.setFont(station::mono(9.5f));
            g.drawText(kLengths[juce::jlimit(0, 2, juce::roundToInt(proc.p("length")))].toUpperCase(), bottom, juce::Justification::right);
            if (proc.guitarMode() && i < (int)proc.uiShapes.size()) {   // the fingering, low E to high E
                g.setColour(sel ? kAccent : dim); g.setFont(station::mono(10.5f, true));
                g.drawText(juce::String(proc.uiShapes[(size_t)i].text()), bottom.withTrimmedRight(46), juce::Justification::left);
            }
            const auto nm = proc.name(c);
            g.setColour(ink);
            g.setFont(station::sans(nm.length() > 7 ? 20.0f : nm.length() > 5 ? 25.0f : 30.0f, station::bold));
            g.drawFittedText(nm, t.toNearestInt(), juce::Justification::centred, 1, 0.7f);
        }
    }
    static void drawLock(juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c) {
        g.setColour(c);
        auto body = r.removeFromBottom(r.getHeight() * 0.58f);
        g.fillRoundedRectangle(body, 1.5f);
        juce::Path sh; sh.addCentredArc(body.getCentreX(), body.getY(), body.getWidth() * 0.32f, r.getHeight() * 0.7f, 0, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, true);
        g.strokePath(sh, juce::PathStrokeType(1.6f));
    }
    void mouseDown(const juce::MouseEvent& e) override {
        for (int i = 0; i < proc.count(); i++) if (cell(i).contains(e.position)) {
            proc.selected = i;
            if (e.mods.isPopupMenu()) { menu(i); }
            else proc.audition(i);
            if (onSelect) onSelect();
            repaint(); return;
        }
    }
    void menu(int i) {
        juce::PopupMenu m;
        m.addItem(1, proc.locked[(size_t)i] ? "Unlock" : "Lock (keep when generating)");
        m.addItem(2, "Copy chord"); m.addItem(3, "Paste chord", clip.has_value());
        m.addItem(4, "Play");
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [this, i](int r) {
            if (r == 1) proc.toggleLock(i);
            else if (r == 2) clip = proc.chords[(size_t)i];
            else if (r == 3 && clip) proc.setChord(i, *clip);
            else if (r == 4) proc.audition(i);
            if (onSelect) onSelect();
            repaint();
        });
    }
private:
    juce::Rectangle<float> cell(int i) const {
        const float w = getWidth() / (float)kSlots;
        return { i * w + 5, 4, w - 10, (float)getHeight() - 8 };
    }
    ProgressionProcessor& proc;
    std::optional<th::Chord> clip;
};

// ---------------------------------------------------------------- suggestions
class SuggestionGrid : public juce::Component, public juce::TooltipClient {
public:
    explicit SuggestionGrid(ProgressionProcessor& p) : proc(p) {}
    std::function<void()> onPick;
    void refresh() { list = proc.suggestionsFor(proc.selected); repaint(); }
    void paint(juce::Graphics& g) override {
        for (int i = 0; i < 8; i++) {
            auto r = cell(i);
            if (i >= (int)list.size()) continue;
            const auto& s = list[(size_t)i];
            const bool cur = s.chord.sameHarmony(proc.chords[(size_t)proc.selected]);
            station::drawPlate(g, r, 8, 1.0f);
            if (i == hover) { g.setColour(station::hairlineHi); g.drawRoundedRectangle(r.reduced(0.5f), 8, 1.2f); }
            if (cur) { g.setColour(kAccent); g.drawRoundedRectangle(r.reduced(1.0f), 8, 1.8f); }
            auto t = r.reduced(10, 7);
            auto bar = t.removeFromBottom(4);
            g.setColour(station::well); g.fillRoundedRectangle(bar, 2);
            g.setColour(kAccent.withAlpha(0.4f + 0.6f * (float)s.score)); g.fillRoundedRectangle(bar.withWidth(bar.getWidth() * (float)s.score), 2);
            t.removeFromBottom(3);
            g.setColour(dim); g.setFont(station::mono(10.0f, true));
            g.drawText(proc.numeral(s.chord), t.removeFromTop(13), juce::Justification::left);
            g.setColour(ink); g.setFont(station::sans(19.0f, station::bold));
            g.drawFittedText(proc.name(s.chord), t.toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
        }
    }
    juce::String getTooltip() override { return juce::isPositiveAndBelow(hover, (int)list.size()) ? juce::String(list[(size_t)hover].why) + ". Click to use it." : juce::String(); }
    void mouseMove(const juce::MouseEvent& e) override { const int h = at(e.position); if (h != hover) { hover = h; repaint(); } }
    void mouseExit(const juce::MouseEvent&) override { hover = -1; repaint(); }
    void mouseDown(const juce::MouseEvent& e) override {
        const int i = at(e.position);
        if (!juce::isPositiveAndBelow(i, (int)list.size())) return;
        auto c = list[(size_t)i].chord; c.inv = 0;
        proc.setChord(proc.selected, c); proc.audition(proc.selected);
        if (onPick) onPick();
    }
private:
    int at(juce::Point<float> p) const { for (int i = 0; i < 8; i++) if (cell(i).contains(p)) return i; return -1; }
    juce::Rectangle<float> cell(int i) const {
        const float w = getWidth() / 4.0f, h = getHeight() / 2.0f;
        return { (i % 4) * w + 4, (i / 4) * h + 4, w - 8, h - 8 };
    }
    ProgressionProcessor& proc; std::vector<th::Suggestion> list; int hover = -1;
};

// ---------------------------------------------------------------- chord editor
class ChordPanel : public juce::Component {
public:
    explicit ChordPanel(ProgressionProcessor& p) : proc(p) {
        for (auto* b : { &down, &up }) { addAndMakeVisible(b); }
        down.setTooltip("Root down a semitone"); up.setTooltip("Root up a semitone");
        down.onClick = [this] { auto c = chord(); c.root = th::pcOf(c.root - 1); apply(c); };
        up.onClick = [this] { auto c = chord(); c.root = th::pcOf(c.root + 1); apply(c); };
        static const th::Q order[] = { th::Q::Maj, th::Q::Min, th::Q::Dom7, th::Q::Maj7, th::Q::Min7, th::Q::Sus2, th::Q::Sus4, th::Q::Maj6, th::Q::Min6, th::Q::MinMaj7,
                                       th::Q::Dim, th::Q::HalfDim, th::Q::Dim7, th::Q::Aug, th::Q::Power };
        for (auto q : order) {
            auto* b = quality.add(new juce::TextButton(th::qualityLabels()[(int)q]));
            b->getProperties().set("led", true); b->setClickingTogglesState(false);
            b->onClick = [this, q] { auto c = chord(); c.q = q; if (!th::hasSeventh(q) && c.inv == 3) c.inv = 0; if (q == th::Q::Power) { c.ext = th::Ext::None; c.inv = 0; } apply(c); };
            qOrder.push_back(q); addAndMakeVisible(b);
        }
        for (int e = 0; e < (int)th::Ext::count; e++) {
            auto* b = ext.add(new juce::TextButton(e == 0 ? "-" : th::extLabels()[e]));
            b->getProperties().set("led", true);
            b->setTooltip(e == 0 ? "No extension" : e == 4 ? "Flat nine: dark tension on a dominant" : juce::String("Add the ") + th::extLabels()[e]);
            b->onClick = [this, e] { auto c = chord(); c.ext = (th::Ext)e; apply(c); };
            addAndMakeVisible(b);
        }
        const char* invs[] = { "Root", "3rd", "5th", "7th" };
        for (int i = 0; i < 4; i++) {
            auto* b = inv.add(new juce::TextButton(invs[i]));
            b->getProperties().set("led", true);
            b->setTooltip(i == 0 ? "Root in the bass" : juce::String("The ") + invs[i] + " in the bass (a slash chord)");
            b->onClick = [this, i] { auto c = chord(); c.inv = i; apply(c); };
            addAndMakeVisible(b);
        }
        lock.getProperties().set("led", true); lock.setTooltip("Keep this chord when generating");
        lock.onClick = [this] { proc.toggleLock(proc.selected); if (onChange) onChange(); };
        addAndMakeVisible(lock);
        refresh();
    }
    std::function<void()> onChange;
    th::Chord chord() const { return proc.chords[(size_t)proc.selected]; }
    void apply(th::Chord c) { proc.setChord(proc.selected, c); proc.audition(proc.selected); if (onChange) onChange(); }
    void refresh() {
        const auto c = chord();
        for (int i = 0; i < quality.size(); i++) quality[i]->setToggleState(qOrder[(size_t)i] == c.q, juce::dontSendNotification);
        for (int i = 0; i < ext.size(); i++) { ext[i]->setToggleState(i == (int)c.ext, juce::dontSendNotification); ext[i]->setEnabled(c.q != th::Q::Power); }
        const int tones = (int)th::qualityIntervals(c.q).size();
        for (int i = 0; i < inv.size(); i++) { inv[i]->setToggleState(i == c.inv, juce::dontSendNotification); inv[i]->setEnabled(i < tones); }
        lock.setToggleState(proc.locked[(size_t)proc.selected], juce::dontSendNotification);
        repaint();
    }
    void resized() override {
        auto r = getLocalBounds();
        auto top = r.removeFromTop(44);
        nameArea = top.withTrimmedLeft(36).withTrimmedRight(120);
        down.setBounds(top.removeFromLeft(30).withSizeKeepingCentre(30, 30));
        lock.setBounds(top.removeFromRight(84).withSizeKeepingCentre(84, 28));
        top.removeFromRight(6);
        up.setBounds(top.removeFromRight(30).withSizeKeepingCentre(30, 30));
        r.removeFromTop(6);
        auto qa = r.removeFromTop(96);
        const int cols = 5, rows = 3, w = qa.getWidth() / cols, h = qa.getHeight() / rows;
        for (int i = 0; i < quality.size(); i++) quality[i]->setBounds(qa.getX() + (i % cols) * w + 2, qa.getY() + (i / cols) * h + 2, w - 4, h - 4);
        r.removeFromTop(8);
        auto ea = r.removeFromTop(28); extLabel = ea.removeFromLeft(44);
        for (int i = 0; i < ext.size(); i++) ext[i]->setBounds(ea.getX() + i * ea.getWidth() / ext.size() + 2, ea.getY(), ea.getWidth() / ext.size() - 4, ea.getHeight());
        r.removeFromTop(6);
        auto ia = r.removeFromTop(28); invLabel = ia.removeFromLeft(44);
        for (int i = 0; i < inv.size(); i++) inv[i]->setBounds(ia.getX() + i * ia.getWidth() / inv.size() + 2, ia.getY(), ia.getWidth() / inv.size() - 4, ia.getHeight());
    }
    void paint(juce::Graphics& g) override {
        const auto c = chord();
        g.setColour(ink); g.setFont(station::sans(28.0f, station::bold));
        g.drawFittedText(proc.name(c), nameArea.withTrimmedRight(70), juce::Justification::centredLeft, 1, 0.7f);
        g.setColour(kAccent); g.setFont(station::mono(13.0f, true));
        g.drawText(proc.numeral(c), nameArea.removeFromRight(70), juce::Justification::centredRight);
        station::drawCaps(g, "Ext", extLabel.toFloat(), juce::Justification::centredLeft, 10.0f, dim);
        station::drawCaps(g, "Bass", invLabel.toFloat(), juce::Justification::centredLeft, 10.0f, dim);
    }
private:
    ProgressionProcessor& proc;
    juce::TextButton down{ "<" }, up{ ">" }, lock{ "Lock" };
    juce::OwnedArray<juce::TextButton> quality, ext, inv; std::vector<th::Q> qOrder;
    juce::Rectangle<int> nameArea, extLabel, invLabel;
};

// ---------------------------------------------------------------- guitar: the fingering of the selected chord
class Fretboard : public juce::Component {
public:
    th::GuitarShape shape; juce::String name;
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        station::drawWell(g, r, 8);
        r = r.reduced(10, 8);
        auto label = r.removeFromLeft(112);
        g.setColour(ink); g.setFont(station::sans(20.0f, station::bold));
        g.drawFittedText(name, label.removeFromTop(label.getHeight() * 0.6f).toNearestInt(), juce::Justification::bottomLeft, 1, 0.7f);
        g.setColour(kAccent); g.setFont(station::mono(12.0f, true));
        g.drawText(juce::String(shape.text()), label, juce::Justification::topLeft);
        // the neck: strings run left to right (low E at the bottom, as you look down at a guitar), frets across
        const int lo = shape.lowestFret(), hi = shape.highestFret();
        const int first = hi <= 4 ? 1 : lo, frets = std::max(5, hi - first + 1);
        auto nut = r.removeFromLeft(26);
        const float fw = r.getWidth() / frets, sh = r.getHeight() / 5.6f;
        auto y = [&](int s) { return r.getY() + sh * 0.3f + (5 - s) * sh; };
        g.setFont(station::mono(9.5f));
        for (int f = 0; f <= frets; f++) {
            const float x = r.getX() + f * fw;
            g.setColour(f == 0 && first == 1 ? ink : station::hairlineHi); g.fillRect(x - (f == 0 && first == 1 ? 1.5f : 0.5f), y(5), f == 0 && first == 1 ? 3.0f : 1.0f, y(0) - y(5));
        }
        if (first > 1) { g.setColour(dim); g.drawText(juce::String(first) + "fr", juce::Rectangle<float>(r.getX(), r.getBottom() - 11, 40, 11), juce::Justification::left); }
        for (int s = 0; s < 6; s++) { g.setColour(station::faint.withAlpha(0.8f)); g.fillRect(r.getX(), y(s) - (s < 3 ? 0.9f : 0.5f), r.getWidth(), s < 3 ? 1.8f : 1.0f); }
        for (int s = 0; s < 6; s++) {
            const int f = shape.fret[(size_t)s];
            const float cy = y(s);
            if (f < 0) { g.setColour(faint); g.drawText("x", juce::Rectangle<float>(nut.getX(), cy - 6, 20, 12), juce::Justification::centred); continue; }
            if (f == 0) { g.setColour(kAccent); g.drawEllipse(nut.getX() + 5, cy - 5, 10, 10, 1.6f); continue; }
            const float cx = r.getX() + (f - first + 0.5f) * fw;
            g.setColour(kAccent); g.fillEllipse(cx - 7, cy - 7, 14, 14);
            g.setColour(station::onAccent(kAccent)); g.setFont(station::mono(9.0f, true));
            g.drawText(juce::String(f), juce::Rectangle<float>(cx - 7, cy - 7, 14, 14), juce::Justification::centred);
        }
    }
};

// ---------------------------------------------------------------- the editor
class ProgressionEditor : public Editor, private juce::AudioProcessorValueTreeState::Listener {
public:
    explicit ProgressionEditor(ProgressionProcessor& p)
        : Editor(p, "Progression", "Chord writer", kAccent, 1180, 880), pp(p), strip(p), sugg(p), panel(p), keysView(kAccent), drag(kAccent),
          keyC(p.apvts, "key", "Key"), scaleC(p.apvts, "scale", "Scale"), mood(p.apvts, "mood"), complexity(p.apvts, "complexity", "Colour", true),
          countS(p.apvts, "chords"), lengthS(p.apvts, "length", { "2 beats", "1 bar", "2 bars" }),
          voicing(p.apvts, "voicing", "Voicing"), octave(p.apvts, "octave"), rhythm(p.apvts, "rhythm", "Rhythm"),
          strum(p.apvts, "strum", "Strum"), humanize(p.apvts, "humanize", "Humanize"),
          sound(p.apvts, "sound"), volume(p.apvts, "volume", "Volume"), bass(p.apvts, "bass", "Bass note"), follow(p.apvts, "follow", "Play with song"),
          instrument(p.apvts, "instrument"), gpattern(p.apvts, "gpattern", "Pattern"), gposition(p.apvts, "gposition"), gtone(p.apvts, "gtone") {
        for (juce::Component* c : std::initializer_list<juce::Component*>{ &strip, &sugg, &panel, &keysView, &drag, &keyC, &scaleC, &mood, &complexity, &countS, &lengthS,
                                                                         &voicing, &octave, &rhythm, &strum, &humanize, &sound, &volume, &bass, &follow, &generateB, &recolourB, &playB,
                                                                         &instrument, &gpattern, &gposition, &gtone, &fretboard })
            body.addAndMakeVisible(c);
        gpattern.box.setTooltip("Strum: one down strum per chord. Quarters, Folk and Soul: strum patterns with down and up strokes. Pushed: lands each change an eighth early. Arpeggio and Travis: fingerpicked");
        generateB.getProperties().set("tone", "accent");
        generateB.setTooltip("Write a new progression in this key and mood (locked chords stay)");
        generateB.onClick = [this] { pp.generate(); refreshAll(); };
        recolourB.setTooltip("Re-colour the chords for the current mood and Colour amount, keeping their roots");
        recolourB.onClick = [this] { pp.recolour(); refreshAll(); };
        playB.setClickingTogglesState(true);
        playB.setTooltip("Loop the progression on the preview sound. With Play with song on, it also plays whenever FL plays.");
        playB.onClick = [this] { pp.ownPlay = playB.getToggleState(); };
        playB.setToggleState(pp.ownPlay.load(), juce::dontSendNotification);
        complexity.slider.setTooltip("How rich the chords are: triads, then sevenths, then ninths and beyond in the mood's colour");
        strum.slider.setTooltip("Roll the notes of each chord like a hand on keys");
        bass.button.setTooltip("Add a bass note under each chord (in the preview and the MIDI)");
        follow.button.setTooltip("Play the progression in time whenever FL Studio plays");
        strip.onSelect = [this] { sugg.refresh(); panel.refresh(); updateKeys(); };
        sugg.onPick = [this] { refreshAll(); };
        panel.onChange = [this] { refreshAll(); };
        drag.makeFile = [this] { return pp.exportFile(); };
        drag.caption = [this] {
            const int n = pp.count(); const double beats = n * pp.beatsPerChord();
            return juce::String(n) + " chords, " + juce::String(beats / 4.0, beats < 4 ? 1 : 0) + (beats == 4 ? " bar" : " bars") + (pp.p("bass") > 0.5f ? " + bass" : "");
        };
        for (auto* id : { "key", "scale", "mood", "complexity", "chords", "instrument" }) p.apvts.addParameterListener(id, this);
        setReady();
        refreshAll();
    }
    ~ProgressionEditor() override { for (auto* id : { "key", "scale", "mood", "complexity", "chords", "instrument" }) pp.apvts.removeParameterListener(id, this); }
protected:
    void parameterChanged(const juce::String& id, float) override {
        if (id == "chords") juce::MessageManager::callAsync([sp = juce::Component::SafePointer<ProgressionEditor>(this)] { if (sp) { sp->pp.selected = juce::jmin(sp->pp.selected, sp->pp.count() - 1); sp->refreshAll(); } });
        else juce::MessageManager::callAsync([sp = juce::Component::SafePointer<ProgressionEditor>(this)] { if (sp) sp->refreshAll(); });
    }
    void refreshAll() { pp.selected = juce::jmin(pp.selected, pp.count() - 1); showMode(); strip.repaint(); sugg.refresh(); panel.refresh(); updateKeys(); drag.repaint(); body.repaint(); }
    // keys controls or guitar controls in the voicing and preview panels
    void showMode() {
        const bool gtr = pp.guitarMode();
        for (juce::Component* c : std::initializer_list<juce::Component*>{ &keysView, &voicing, &rhythm, &octave, &sound }) c->setVisible(!gtr);
        for (juce::Component* c : std::initializer_list<juce::Component*>{ &fretboard, &gpattern, &gposition, &gtone }) c->setVisible(gtr);
        strum.slider.setTooltip(gtr ? "How long the hand takes to cross the strings (0 = a natural 28 ms)" : "Roll the notes of each chord like a hand on keys");
    }
    void updateKeys() {
        const int s = pp.selected;
        if (s < (int)pp.uiShapes.size()) { fretboard.shape = pp.uiShapes[(size_t)s]; fretboard.name = pp.name(pp.chords[(size_t)s]); }
        fretboard.repaint();
        keysView.lit = s < (int)pp.uiVoicings.size() ? pp.uiVoicings[(size_t)s] : std::vector<int>{};
        keysView.bass.clear();
        if (pp.p("bass") > 0.5f) keysView.bass.push_back(th::bassNote(pp.chords[(size_t)s], 36));
        keysView.repaint();
    }
    void layout(juce::Rectangle<int> r) override {
        // row 1: key, mood, generate
        topArea = r.removeFromTop(104); r.removeFromTop(12);
        {   auto a = topArea.reduced(14, 10).withTrimmedTop(station::kModuleTitle - 10);
            keyC.setBounds(a.removeFromLeft(110)); a.removeFromLeft(10);
            scaleC.setBounds(a.removeFromLeft(170)); a.removeFromLeft(16);
            generateB.setBounds(a.removeFromRight(150).withSizeKeepingCentre(150, 40)); a.removeFromRight(8);
            recolourB.setBounds(a.removeFromRight(100).withSizeKeepingCentre(100, 32)); a.removeFromRight(8);
            complexity.setBounds(a.removeFromRight(84)); a.removeFromRight(10);
            mood.setBounds(a.withSizeKeepingCentre(a.getWidth(), 32).translated(0, 8)); }
        // row 2: the timeline
        stripArea = r.removeFromTop(180); r.removeFromTop(12);
        {   auto a = stripArea.reduced(10, 8);
            auto head = a.removeFromTop(station::kModuleTitle - 8);
            lengthS.setBounds(head.removeFromRight(230).withSizeKeepingCentre(230, 22)); head.removeFromRight(14);
            countS.setBounds(head.removeFromRight(250).withSizeKeepingCentre(250, 22));
            countLabel = countS.getBounds().translated(-64, 0).withWidth(60);
            strip.setBounds(a.withTrimmedTop(4)); }
        // row 3: suggestions and the chord editor
        auto mid = r.removeFromTop(250); r.removeFromTop(12);
        suggArea = mid.removeFromLeft(640); mid.removeFromLeft(12); chordArea = mid;
        sugg.setBounds(suggArea.reduced(10, 8).withTrimmedTop(station::kModuleTitle - 8));
        panel.setBounds(chordArea.reduced(16, 10).withTrimmedTop(station::kModuleTitle - 12));
        // row 4: voicing + sound + drag
        soundArea = r.removeFromRight(360); r.removeFromRight(12); voiceArea = r;
        instrument.setBounds(voiceArea.getRight() - 14 - 180, voiceArea.getY() + 6, 180, 22);
        {   auto a = voiceArea.reduced(14, 10).withTrimmedTop(station::kModuleTitle - 10);
            fretboard.setBounds(a.getX(), a.getY(), a.getWidth(), 88);
            keysView.setBounds(a.removeFromTop(70)); a.removeFromTop(10);
            {   auto g = a.withTrimmedTop(16);   // guitar mode: pattern and neck position where voicing, rhythm and register sit
                gpattern.setBounds(g.removeFromLeft(150).withSizeKeepingCentre(150, 60)); g.removeFromLeft(10);
                auto np = g.removeFromLeft(250).withSizeKeepingCentre(250, 54); positionLabel = np.removeFromTop(18); gposition.setBounds(np.removeFromTop(30)); }
            voicing.setBounds(a.removeFromLeft(130).withSizeKeepingCentre(130, 60)); a.removeFromLeft(10);
            rhythm.setBounds(a.removeFromLeft(130).withSizeKeepingCentre(130, 60)); a.removeFromLeft(10);
            auto oc = a.removeFromLeft(170).withSizeKeepingCentre(170, 54); octaveLabel = oc.removeFromTop(18); octave.setBounds(oc.removeFromTop(30));
            a.removeFromLeft(6);
            strum.setBounds(a.removeFromLeft(a.getWidth() / 2)); humanize.setBounds(a); }
        {   auto a = soundArea.reduced(14, 10).withTrimmedTop(station::kModuleTitle - 10);
            drag.setBounds(a.removeFromBottom(62)); a.removeFromBottom(10);
            auto left = a.removeFromLeft(a.getWidth() - 92);
            volume.setBounds(a);
            sound.setBounds(left.getX(), left.getY(), left.getWidth(), 28); gtone.setBounds(sound.getBounds());
            left.removeFromTop(36);
            auto row = left.removeFromTop(30);
            playB.setBounds(row.removeFromLeft(84)); row.removeFromLeft(10); follow.setBounds(row);
            left.removeFromTop(8); bass.setBounds(left.removeFromTop(28).withWidth(160)); }
    }
    void paintBody(juce::Graphics& g) override {
        module(g, topArea, "Key  /  mood", "PG-01");
        module(g, stripArea, "Progression", "PG-02");
        module(g, suggArea, "What comes next", "PG-03");
        module(g, chordArea, "Chord", "PG-04");
        module(g, voiceArea, pp.guitarMode() ? "Guitar  /  pattern" : "Voicing  /  rhythm", "PG-05");
        module(g, soundArea, "Preview  /  export", "PG-06");
        station::drawCaps(g, "Chords", countLabel.toFloat(), juce::Justification::centredRight, 10.0f, dim);
        if (pp.guitarMode()) station::drawCaps(g, "Neck position", positionLabel.toFloat(), juce::Justification::centredLeft, 10.0f, dim);
        else station::drawCaps(g, "Register", octaveLabel.toFloat(), juce::Justification::centredLeft, 10.0f, dim);
        // after which chord the suggestions are for
        const int s = pp.selected;
        const juce::String after = s == 0 ? "to open with" : "after " + pp.name(pp.chords[(size_t)s - 1]);
        g.setColour(dim); g.setFont(station::mono(11.0f));
        g.drawText("Slot " + juce::String(s + 1) + ", " + after, suggArea.reduced(18, 0).withTrimmedRight(64).withHeight(station::kModuleTitle).translated(0, 2), juce::Justification::centredRight);
    }
    void tick() override {
        if (pp.uiVersion != shownVersion) { shownVersion = pp.uiVersion; strip.repaint(); updateKeys(); drag.repaint(); }
        const int live = pp.uiSlot.load();
        if (live != shownLive) { shownLive = live; strip.repaint(); }
        if (playB.getToggleState() != pp.ownPlay.load()) playB.setToggleState(pp.ownPlay.load(), juce::dontSendNotification);
    }
private:
    ProgressionProcessor& pp;
    SlotStrip strip; SuggestionGrid sugg; ChordPanel panel; harmony::MiniKeys keysView; harmony::DragTile drag;
    Choice keyC, scaleC; Segments mood; Dial complexity; Segments countS, lengthS;
    Choice voicing; Segments octave; Choice rhythm; Dial strum, humanize;
    Segments sound; Dial volume; Switch bass, follow;
    Segments instrument; Choice gpattern; Segments gposition, gtone; Fretboard fretboard;
    juce::TextButton generateB{ "Generate" }, recolourB{ "Recolour" }, playB{ "Play" };
    juce::Rectangle<int> topArea, stripArea, suggArea, chordArea, voiceArea, soundArea, countLabel, octaveLabel, positionLabel;
    int shownVersion = -1, shownLive = -2;
};

juce::AudioProcessorEditor* ProgressionProcessor::createEditor() { return new ProgressionEditor(*this); }
} // namespace

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ProgressionProcessor(); }
