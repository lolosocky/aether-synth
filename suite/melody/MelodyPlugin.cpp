// LGN Melody: writes melodies over a chord progression. The chords come from LGN Progression (linked
// automatically), from a MIDI file dropped on it, or typed in by hand. Seven styles (hook, melodic rap, trap lead,
// boom bap keys, R&B, arp, counter melody). A motif is written once and follows the changes, phrased call, call,
// call, answer. Preview it on a bell, keys or a lead with the chords underneath, then drag the MIDI into FL Studio.
#include "../common/Harmony.h"
#include "../dsp/Preview.h"

namespace {
#include "Presets.inc"
using namespace lgn;
namespace th = lgn::theory;
using station::ink; using station::dim; using station::faint;

const juce::Colour kAccent{ 0xff5cc8ff };   // sky
constexpr int kMaxSlots = 32;
enum Source { linked, file, manual };
// the preview sounds, in the order the parameter lists them
const int kSounds[] = { PreviewKeys::Bell, PreviewKeys::Keys, PreviewKeys::Lead, PreviewKeys::Pluck, PreviewKeys::Off };

juce::StringArray fromC(const char* const* n, int count) { juce::StringArray a; for (int i = 0; i < count; i++) a.add(n[i]); return a; }

class MelodyProcessor : public Processor, private juce::Timer {
public:
    MelodyProcessor() : Processor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true), "LGNMelody", layout()) {
        setPresets(factoryPresets(), presetKeep());
        slots = { { th::Chord{ 9, th::Q::Min7 }, 4 }, { th::Chord{ 5, th::Q::Maj7 }, 4 }, { th::Chord{ 0, th::Q::Maj }, 4 }, { th::Chord{ 7, th::Q::Maj }, 4 } };
        key = 9; scale = th::Scale::Minor;
        pollLink(true);
        rebuild();
        startTimerHz(10);
    }
    ~MelodyProcessor() override { stopTimer(); }
    static param::Layout layout() {
        using namespace param;
        Layout l;
        addChoice(l, "style", "Style", fromC(th::melodyStyleNames(), (int)th::MelodyStyle::count), 0);
        addPct(l, "density", "Density", 50);
        addPct(l, "repeat", "Catchy", 65);
        addPct(l, "range", "Range", 50);
        addPct(l, "swing", "Swing", 0);
        addChoice(l, "register", "Register", { "Low", "Mid", "High" }, 1);
        addChoice(l, "sound", "Sound", { "Bell", "Keys", "Lead", "Pluck", "Off" }, 0);
        addBool(l, "chords", "Hear Chords", true);
        addDb(l, "volume", "Volume", -30, 6, -6);
        addBool(l, "follow", "Play With Song", true);
        return l;
    }

    // ------------------------------------------------------------ chords and the melody (message thread)
    std::vector<th::Slot> slots;
    int key = 0; th::Scale scale = th::Scale::Minor;
    Source source = linked; juce::String sourceName, status;
    uint32_t seed = 1;
    std::vector<th::Note> notes;   // the current melody, for the editor
    int uiVersion = 0;
    std::atomic<bool> ownPlay{ false };
    std::atomic<float> uiBeat{ -1 };
    std::atomic<double> lastBpm{ 90 };

    th::MelodyParams params() const {
        th::MelodyParams mp;
        mp.style = (th::MelodyStyle)juce::roundToInt(p("style"));
        mp.density = p("density") / 100.0; mp.repeat = p("repeat") / 100.0; mp.range = p("range") / 100.0; mp.swing = p("swing") / 100.0;
        static const int centres[] = { 64, 72, 81 };
        mp.centre = centres[juce::jlimit(0, 2, juce::roundToInt(p("register")))];
        mp.seed = seed; mp.tonic = key; mp.scale = scale;
        return mp;
    }
    juce::String name(const th::Chord& c) const { return th::chordNameIn(c, key, scale); }
    void newVariation() { seed = (uint32_t)juce::Random::getSystemRandom().nextInt(1 << 30) + 1; rebuild(); }
    void setSource(Source s) { source = s; if (s == linked) pollLink(true); rebuild(); }
    void editSlots(std::vector<th::Slot> s) {
        if (s.empty()) return;
        if ((int)s.size() > kMaxSlots) s.resize(kMaxSlots);
        slots = std::move(s); source = manual; sourceName = {};
        guessKey(); rebuild();
    }
    void setKey(int k, th::Scale s) { key = th::pcOf(k); scale = s; rebuild(); }
    bool loadMidi(const juce::File& f) {
        juce::String err;
        auto n = harmony::readMidiNotes(f, err);
        auto s = th::chordsFromNotes(n);
        if (s.empty()) { status = err.isNotEmpty() ? err : "No chords found in " + f.getFileName(); uiVersion++; return false; }
        if ((int)s.size() > kMaxSlots) s.resize(kMaxSlots);
        slots = s; source = file; sourceName = f.getFileNameWithoutExtension(); guessKey();
        status = juce::String((int)slots.size()) + " chords from " + f.getFileName();
        rebuild(); return true;
    }
    juce::File exportFile() const {
        juce::StringArray names; for (auto& s : slots) names.add(name(s.chord));
        return harmony::writeTempMidi(notes, lastBpm.load(), "LGN Melody - " + juce::String(th::melodyStyleNames()[(int)params().style]) + " - " + names.joinIntoString(" ").substring(0, 60));
    }

    // ------------------------------------------------------------ audio
    bool isBusesLayoutSupported(const BusesLayout& b) const override {
        const auto out = b.getMainOutputChannelSet();
        return b.inputBuses.isEmpty() && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
    }
    bool acceptsMidi() const override { return true; }
    void prepareToPlay(double sr, int) override { sampleRate = sr; lead.prepare(sr); pad.prepare(sr); pad.setSound(PreviewKeys::Pad); rebuild(); }
    void reset() override { lead.kill(); pad.kill(); }
    void processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) override {
        juce::ScopedNoDenormals nd;
        const int n = buf.getNumSamples();
        buf.clear();
        shared.fetch(play, seen); chordShared.fetch(chordPlay, chordSeen);
        const int snd = kSounds[juce::jlimit(0, 4, juce::roundToInt(p("sound")))];
        if (snd != lastSound) { lead.allOff(); lastSound = snd; }
        lead.setSound(snd == PreviewKeys::Off ? PreviewKeys::Bell : snd);
        // keys played in: the lead sound at that pitch
        for (const auto m : midi) {
            const auto msg = m.getMessage();
            if (msg.isNoteOn()) lead.noteOn(msg.getNoteNumber(), msg.getFloatVelocity());
            else if (msg.isNoteOff()) lead.noteOff(msg.getNoteNumber());
            else if (msg.isAllNotesOff() || msg.isAllSoundOff()) lead.allOff();
        }
        double from = 0, to = 0; bool restarted = false;
        const bool running = clock.advance(getPlayHead(), p("follow") > 0.5f, ownPlay.load(), n, sampleRate, from, to, restarted);
        lastBpm = clock.bpm;
        float* L = buf.getWritePointer(0); float* R = buf.getNumChannels() > 1 ? buf.getWritePointer(1) : nullptr;
        scratch.resize((size_t)n); std::fill(scratch.begin(), scratch.end(), 0.0f);
        padL.resize((size_t)n); padR.resize((size_t)n);
        std::fill(padL.begin(), padL.end(), 0.0f); std::fill(padR.begin(), padR.end(), 0.0f);
        float* RR = R ? R : scratch.data();
        const bool chordsOn = p("chords") > 0.5f;
        if (running) {
            if (restarted) { lead.allOff(); pad.allOff(); }
            if (snd != PreviewKeys::Off)
                harmony::playLoop(play, from, to, restarted, n,
                    [&](int pitch, int vel) { lead.noteOn(pitch, vel / 127.0f); },
                    [&](int pitch) { lead.noteOff(pitch); },
                    [&](int o, int m) { lead.process(L + o, RR + o, m); });
            else lead.process(L, RR, n);
            if (chordsOn)
                harmony::playLoop(chordPlay, from, to, restarted, n,
                    [&](int pitch, int vel) { pad.noteOn(pitch, vel / 127.0f * 0.7f); },
                    [&](int pitch) { pad.noteOff(pitch); },
                    [&](int o, int m) { pad.process(padL.data() + o, padR.data() + o, m); });
            else { pad.allOff(); pad.process(padL.data(), padR.data(), n); }
            uiBeat = (float)std::fmod(std::fmod(to, play.loop) + play.loop, play.loop);
        } else {
            if (wasRunning) { lead.allOff(); pad.allOff(); }
            lead.process(L, RR, n);
            pad.process(padL.data(), padR.data(), n);
            uiBeat = -1;
        }
        wasRunning = running;
        for (int i = 0; i < n; i++) { L[i] += padL[(size_t)i] * 0.55f; RR[i] += padR[(size_t)i] * 0.55f; }
        const float g = juce::Decibels::decibelsToGain(p("volume"));
        buf.applyGain(0, 0, n, g); if (R) buf.applyGain(1, 0, n, g);
        meterOutput(buf, n);
    }
    double getTailLengthSeconds() const override { return 3.0; }
    juce::AudioProcessorEditor* createEditor() override;

    // ------------------------------------------------------------ state
    void getStateInformation(juce::MemoryBlock& dest) override {
        auto st = apvts.copyState();
        st.setProperty("preset", currentPreset(), nullptr); st.setProperty("presetModified", presetModified(), nullptr);
        st.removeChild(st.getChildWithName("melody"), nullptr);
        auto t = harmony::slotsToTree(slots, "melody");
        t.setProperty("key", key, nullptr); t.setProperty("scale", (int)scale, nullptr); t.setProperty("source", (int)source, nullptr);
        t.setProperty("sourceName", sourceName, nullptr); t.setProperty("seed", (int)seed, nullptr); t.setProperty("stamp", linkStamp, nullptr);
        st.appendChild(t, nullptr);
        if (auto xml = st.createXml()) copyXmlToBinary(*xml, dest);
    }
    void setStateInformation(const void* data, int size) override {
        Processor::setStateInformation(data, size);
        auto t = apvts.state.getChildWithName("melody");
        if (t.isValid()) {
            auto s = harmony::slotsFromTree(t);
            if (!s.empty()) slots = s;
            key = th::pcOf((int)t.getProperty("key", 0)); scale = (th::Scale)juce::jlimit(0, (int)th::Scale::count - 1, (int)t.getProperty("scale", 1));
            source = (Source)juce::jlimit(0, 2, (int)t.getProperty("source", 0)); sourceName = t.getProperty("sourceName").toString();
            seed = (uint32_t)(int)t.getProperty("seed", 1); linkStamp = (juce::int64)t.getProperty("stamp", 0);
        }
        if (source == linked) pollLink(false);
        rebuild();
    }

private:
    void guessKey() {
        if (slots.empty()) return;
        key = slots[0].chord.root;
        scale = th::minorThird(slots[0].chord.q) || slots[0].chord.q == th::Q::Power ? th::Scale::Minor : th::Scale::Major;
    }
    void pollLink(bool force) {
        if (source != linked) return;
        const auto f = harmony::Link::file();
        if (!f.existsAsFile()) { status = "Open LGN Progression to link its chords, or drop a MIDI file here"; return; }
        const auto mod = f.getLastModificationTime().toMilliseconds();
        if (!force && mod == linkModified) return;
        linkModified = mod;
        if (auto l = harmony::Link::read()) {
            if (!force && l->stamp == linkStamp) return;
            linkStamp = l->stamp; slots = l->slots; key = l->key; scale = l->scale;
            if ((int)slots.size() > kMaxSlots) slots.resize(kMaxSlots);
            status = "Following LGN Progression";
            if (!force) rebuild();
        }
    }
    static void fill(harmony::PlayData& d, const std::vector<th::Note>& src, const std::vector<th::Slot>& slots) {
        d.count = std::min<int>((int)src.size(), harmony::PlayData::kMaxNotes);
        for (int i = 0; i < d.count; i++) d.notes[(size_t)i] = src[(size_t)i];
        d.loop = th::totalBeats(slots);
        d.slots = std::min<int>((int)slots.size(), harmony::PlayData::kMaxSlots); double t = 0;
        for (int i = 0; i < d.slots; i++) { d.slotStart[(size_t)i] = t; d.slotBeats[(size_t)i] = slots[(size_t)i].beats; t += slots[(size_t)i].beats; }
    }
    void rebuild() {
        notes = th::melody(slots, params());
        auto d = std::make_unique<harmony::PlayData>();
        fill(*d, notes, slots); shared.publish(*d);
        th::ProgressionStyle ps; ps.centre = std::min(60, params().centre - 10); ps.bass = true;
        fill(*d, th::progressionNotes(slots, ps), slots); chordShared.publish(*d);
        if (source == manual) status = "Your chords";
        uiVersion++;
    }
    void timerCallback() override {
        double h = 0;
        for (auto* id : { "style", "density", "repeat", "range", "swing", "register" }) h = h * 31.0 + p(id);
        if (h != paramHash) { paramHash = h; rebuild(); }
        if (++polls % 5 == 0) pollLink(false);
    }

    juce::int64 linkStamp = 0, linkModified = 0; double paramHash = -1; int polls = 0;
    harmony::Shared shared, chordShared; harmony::PlayData play, chordPlay; uint64_t seen = 0, chordSeen = 0;
    harmony::Clock clock; bool wasRunning = false; int lastSound = -1;
    PreviewKeys lead, pad; double sampleRate = 48000; std::vector<float> scratch, padL, padR;
};

// ---------------------------------------------------------------- chord strip (click a chord to change it)
class ChordStrip : public juce::Component, public juce::SettableTooltipClient {
public:
    explicit ChordStrip(MelodyProcessor& p) : proc(p) { setTooltip("Click a chord to change it, its length, or add and remove chords"); }
    std::function<void()> onChange;
    void paint(juce::Graphics& g) override {
        const double total = th::totalBeats(proc.slots);
        if (total <= 0) return;
        const float beat = proc.uiBeat.load();
        double t = 0;
        for (size_t i = 0; i < proc.slots.size(); i++) {
            auto r = cell(t, proc.slots[i].beats, total);
            const bool live = beat >= t && beat < t + proc.slots[i].beats;
            station::drawPlate(g, r, 7, 1.0f);
            if (live) { g.setColour(kAccent.withAlpha(0.16f)); g.fillRoundedRectangle(r, 7); g.setColour(kAccent); g.drawRoundedRectangle(r.reduced(1.0f), 7, 1.6f); }
            g.setColour(ink); g.setFont(station::sans(r.getWidth() < 60 ? 13.0f : 17.0f, station::bold));
            g.drawFittedText(proc.name(proc.slots[i].chord), r.reduced(6, 2).toNearestInt(), juce::Justification::centred, 1, 0.6f);
            t += proc.slots[i].beats;
        }
    }
    void mouseDown(const juce::MouseEvent& e) override {
        const double total = th::totalBeats(proc.slots); double t = 0;
        for (size_t i = 0; i < proc.slots.size(); i++) {
            if (cell(t, proc.slots[i].beats, total).contains(e.position)) { menu((int)i); return; }
            t += proc.slots[i].beats;
        }
    }
private:
    juce::Rectangle<float> cell(double t, double beats, double total) const {
        const float w = (float)getWidth();
        return { (float)(t / total) * w + 3, 2, (float)(beats / total) * w - 6, (float)getHeight() - 4 };
    }
    void menu(int i) {
        juce::PopupMenu m, roots, quals, lens;
        const auto c = proc.slots[(size_t)i].chord;
        for (int r = 0; r < 12; r++) roots.addItem(100 + r, th::noteName(r, th::useFlats(proc.key, proc.scale)), true, r == c.root);
        static const th::Q qs[] = { th::Q::Maj, th::Q::Min, th::Q::Dom7, th::Q::Maj7, th::Q::Min7, th::Q::Sus2, th::Q::Sus4, th::Q::Dim, th::Q::HalfDim, th::Q::Dim7, th::Q::Aug, th::Q::Power };
        for (auto q : qs) quals.addItem(200 + (int)q, th::qualityLabels()[(int)q], true, q == c.q);
        const double bs[] = { 1, 2, 4, 8 }; const char* bn[] = { "1 beat", "2 beats", "1 bar", "2 bars" };
        for (int k = 0; k < 4; k++) lens.addItem(300 + k, bn[k], true, std::abs(proc.slots[(size_t)i].beats - bs[k]) < 1e-6);
        m.addSectionHeader(proc.name(c));
        m.addSubMenu("Root", roots); m.addSubMenu("Type", quals); m.addSubMenu("Length", lens);
        m.addSeparator();
        m.addItem(1, "Add a chord after", (int)proc.slots.size() < kMaxSlots);
        m.addItem(2, "Remove", proc.slots.size() > 1);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [this, i, bs](int r) {
            if (r == 0) return;
            auto s = proc.slots;
            auto& sl = s[(size_t)i];
            if (r >= 100 && r < 112) sl.chord.root = r - 100;
            else if (r >= 200 && r < 200 + (int)th::Q::count) { sl.chord.q = (th::Q)(r - 200); sl.chord.inv = 0; if (sl.chord.q == th::Q::Power) sl.chord.ext = th::Ext::None; }
            else if (r >= 300 && r < 304) sl.beats = bs[r - 300];
            else if (r == 1) s.insert(s.begin() + i + 1, sl);
            else if (r == 2) s.erase(s.begin() + i);
            proc.editSlots(s);
            if (onChange) onChange();
        });
    }
    MelodyProcessor& proc;
};

// ---------------------------------------------------------------- piano roll, with each chord's tones shaded
class Roll : public juce::Component {
public:
    explicit Roll(MelodyProcessor& p) : proc(p) {}
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        station::drawWell(g, r, 8);
        r = r.reduced(8);
        const auto& notes = proc.notes;
        const double total = th::totalBeats(proc.slots);
        if (total <= 0) return;
        int lo = 127, hi = 0; for (auto& n : notes) { lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); }
        if (notes.empty()) { lo = 64; hi = 80; }
        lo -= 2; hi += 2; if (hi - lo < 18) { const int c = (lo + hi) / 2; lo = c - 9; hi = c + 9; }
        auto keys = r.removeFromLeft(34.0f);
        const float rowH = r.getHeight() / (float)(hi - lo + 1);
        auto y = [&](int pitch) { return r.getBottom() - (pitch - lo + 1) * rowH; };
        auto x = [&](double beat) { return r.getX() + (float)(beat / total) * r.getWidth(); };
        for (int pch = lo; pch <= hi; pch++) {
            const int pc = pch % 12; const bool black = pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
            if (black) { g.setColour(station::ink.withAlpha(0.025f)); g.fillRect(r.getX(), y(pch), r.getWidth(), rowH); }
            if (pc == 0) {
                g.setColour(station::ink.withAlpha(0.07f)); g.fillRect(r.getX(), y(pch) + rowH - 1, r.getWidth(), 1.0f);
                g.setColour(faint); g.setFont(station::mono(9.0f)); g.drawText("C" + juce::String(pch / 12 - 1), keys.withY(y(pch)).withHeight(rowH), juce::Justification::centredLeft);
            }
        }
        // chord tones under each chord
        double t = 0;
        for (auto& s : proc.slots) {
            const auto pcs = th::pitchClasses(th::Chord{ s.chord.root, s.chord.q });
            for (int pch = lo; pch <= hi; pch++)
                if (std::find(pcs.begin(), pcs.end(), pch % 12) != pcs.end()) {
                    g.setColour(kAccent.withAlpha(pch % 12 == s.chord.root ? 0.13f : 0.07f));
                    g.fillRect(x(t), y(pch), x(t + s.beats) - x(t), rowH);
                }
            t += s.beats;
        }
        for (int b = 0; b <= (int)total; b++) { g.setColour(station::ink.withAlpha(b % 4 == 0 ? 0.13f : 0.045f)); g.fillRect(x(b), r.getY(), 1.0f, r.getHeight()); }
        t = 0;
        for (auto& s : proc.slots) {
            g.setColour(kAccent.withAlpha(0.35f)); g.fillRect(x(t), r.getY(), 1.5f, r.getHeight());
            g.setColour(dim); g.setFont(station::mono(10.0f, true)); g.drawText(proc.name(s.chord), juce::Rectangle<float>(x(t) + 4, r.getY() + 2, 120, 14), juce::Justification::left);
            t += s.beats;
        }
        // the melody line, then the notes
        if (notes.size() > 1) {
            juce::Path line;
            for (size_t i = 0; i < notes.size(); i++) {
                const float px = x(notes[i].start) + 2, py = y(notes[i].pitch) + rowH / 2;
                if (i == 0) line.startNewSubPath(px, py); else line.lineTo(px, py);
            }
            g.setColour(kAccent.withAlpha(0.28f)); g.strokePath(line, juce::PathStrokeType(1.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        const float beat = proc.uiBeat.load();
        for (auto& n : notes) {
            const float x0 = x(n.start), x1 = x(std::min(total, n.start + n.len));
            auto nr = juce::Rectangle<float>(x0, y(n.pitch) + 1, std::max(3.0f, x1 - x0 - 1), std::max(3.0f, rowH - 2));
            const bool sounding = beat >= n.start && beat < n.start + n.len;
            g.setColour(kAccent.withAlpha(0.35f + 0.65f * n.vel / 127.0f)); g.fillRoundedRectangle(nr, 2.5f);
            g.setColour(kAccent.brighter(0.4f)); g.drawRoundedRectangle(nr, 2.5f, 0.8f);
            if (sounding) station::drawGlow(g, nr, 2.5f, kAccent, 0.7f);
        }
        if (beat >= 0) { g.setColour(ink.withAlpha(0.85f)); g.fillRect(x(beat), r.getY(), 1.5f, r.getHeight()); }
    }
private:
    MelodyProcessor& proc;
};

// ---------------------------------------------------------------- the editor
class MelodyEditor : public Editor, public juce::FileDragAndDropTarget {
public:
    explicit MelodyEditor(MelodyProcessor& p)
        : Editor(p, "Melody", "Melody writer", kAccent, 1180, 800), mp(p), strip(p), roll(p), drag(kAccent),
          style(p.apvts, "style"), density(p.apvts, "density", "Density"), repeat(p.apvts, "repeat", "Catchy"), range(p.apvts, "range", "Range"),
          swing(p.apvts, "swing", "Swing"), reg(p.apvts, "register"), sound(p.apvts, "sound"),
          volume(p.apvts, "volume", "Volume"), chords(p.apvts, "chords", "Hear chords"), follow(p.apvts, "follow", "Play with song") {
        for (juce::Component* c : std::initializer_list<juce::Component*>{ &strip, &roll, &drag, &style, &density, &repeat, &range, &swing, &reg, &sound, &volume, &chords, &follow,
                                                                         &linkB, &fileB, &manualB, &keyB, &newB, &playB })
            body.addAndMakeVisible(c);
        for (auto* b : { &linkB, &fileB, &manualB }) { b->getProperties().set("led", true); b->setRadioGroupId(7); }
        linkB.setTooltip("Follow the chords in LGN Progression (any instance, updates live)");
        fileB.setTooltip("Read the chords from a MIDI file (or drop one anywhere on this window)");
        manualB.setTooltip("Type in your own chords: click a chord below to change it");
        keyB.setTooltip("The key the melody's in between chord tones. Set automatically from Progression or the chords.");
        linkB.onClick = [this] { mp.setSource(linked); refresh(); };
        manualB.onClick = [this] { mp.editSlots(mp.slots); refresh(); };
        fileB.onClick = [this] {
            chooser = std::make_unique<juce::FileChooser>("Chords from a MIDI file", juce::File::getSpecialLocation(juce::File::userDocumentsDirectory), "*.mid;*.midi");
            chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& fc) {
                if (fc.getResult().existsAsFile()) mp.loadMidi(fc.getResult());
                refresh();
            });
        };
        keyB.onClick = [this] {
            juce::PopupMenu m, keys, scales;
            for (int k = 0; k < 12; k++) keys.addItem(100 + k, th::keyNames()[k], true, k == mp.key);
            for (int s = 0; s < (int)th::Scale::count; s++) scales.addItem(200 + s, th::scaleNames()[s], true, s == (int)mp.scale);
            m.addSubMenu("Key", keys); m.addSubMenu("Scale", scales);
            m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&keyB), [this](int r) {
                if (r >= 100 && r < 112) mp.setKey(r - 100, mp.scale);
                else if (r >= 200 && r < 200 + (int)th::Scale::count) mp.setKey(mp.key, (th::Scale)(r - 200));
                refresh();
            });
        };
        newB.getProperties().set("tone", "accent");
        newB.setTooltip("A new melody in this style over the same chords");
        newB.onClick = [this] { mp.newVariation(); refresh(); };
        playB.setClickingTogglesState(true);
        playB.setTooltip("Loop the melody. With Play with song on, it also plays whenever FL plays.");
        playB.onClick = [this] { mp.ownPlay = playB.getToggleState(); };
        density.slider.setTooltip("How many notes: a few long ones, up to busy runs");
        repeat.slider.setTooltip("How much the idea repeats: high is a hook you can sing back, low keeps changing");
        range.slider.setTooltip("How far the melody moves up and down");
        swing.slider.setTooltip("Delay the off-beats for a lazier pocket");
        drag.makeFile = [this] { return mp.exportFile(); };
        drag.caption = [this] { const double b = th::totalBeats(mp.slots); return juce::String((int)mp.notes.size()) + " notes, " + juce::String(b / 4.0, 0) + (b == 4 ? " bar" : " bars"); };
        strip.onChange = [this] { refresh(); };
        setReady();
        refresh();
    }
    bool isInterestedInFileDrag(const juce::StringArray& files) override { for (auto& f : files) if (f.endsWithIgnoreCase(".mid") || f.endsWithIgnoreCase(".midi")) return true; return false; }
    void filesDropped(const juce::StringArray& files, int, int) override {
        for (auto& f : files) if (f.endsWithIgnoreCase(".mid") || f.endsWithIgnoreCase(".midi")) { mp.loadMidi(juce::File(f)); break; }
        refresh();
    }
protected:
    void refresh() {
        linkB.setToggleState(mp.source == linked, juce::dontSendNotification);
        fileB.setToggleState(mp.source == file, juce::dontSendNotification);
        manualB.setToggleState(mp.source == manual, juce::dontSendNotification);
        keyB.setButtonText(juce::String(th::noteName(mp.key, th::useFlats(mp.key, mp.scale))) + " " + th::scaleNames()[(int)mp.scale]);
        strip.repaint(); roll.repaint(); drag.repaint(); body.repaint();
    }
    void layout(juce::Rectangle<int> r) override {
        chordArea = r.removeFromTop(150); r.removeFromTop(12);
        {   auto a = chordArea.reduced(14, 10).withTrimmedTop(station::kModuleTitle - 10);
            auto row = a.removeFromTop(32);
            linkB.setBounds(row.removeFromLeft(170)); row.removeFromLeft(6);
            fileB.setBounds(row.removeFromLeft(130)); row.removeFromLeft(6);
            manualB.setBounds(row.removeFromLeft(110)); row.removeFromLeft(14);
            keyB.setBounds(row.removeFromRight(170)); row.removeFromRight(10);
            statusArea = row;
            a.removeFromTop(10);
            strip.setBounds(a); }
        rollArea = r.removeFromTop(310); r.removeFromTop(12);
        {   auto a = rollArea.reduced(12, 10);
            auto head = a.removeFromTop(station::kModuleTitle - 10);
            playB.setBounds(head.removeFromRight(80).withSizeKeepingCentre(80, 24)); head.removeFromRight(8);
            newB.setBounds(head.removeFromRight(130).withSizeKeepingCentre(130, 24));
            roll.setBounds(a.withTrimmedTop(4)); }
        outArea = r.removeFromRight(440); r.removeFromRight(12); styleArea = r;
        {   auto a = styleArea.reduced(14, 10).withTrimmedTop(station::kModuleTitle - 10);
            style.setBounds(a.removeFromTop(30)); a.removeFromTop(8);
            auto rg = a.removeFromRight(170); regLabel = rg.removeFromTop(18); reg.setBounds(rg.removeFromTop(28));
            a.removeFromRight(8);
            const int w = a.getWidth() / 4;
            for (Dial* d : { &density, &repeat, &range, &swing }) d->setBounds(a.removeFromLeft(w)); }
        {   auto a = outArea.reduced(14, 10).withTrimmedTop(station::kModuleTitle - 10);
            sound.setBounds(a.removeFromTop(30)); a.removeFromTop(8);
            auto right = a.removeFromRight(180);
            drag.setBounds(right.removeFromBottom(60)); right.removeFromBottom(8);
            follow.setBounds(right.removeFromBottom(26)); right.removeFromBottom(4);
            chords.setBounds(right.removeFromBottom(26));
            volume.setBounds(a.withSizeKeepingCentre(std::min(a.getWidth(), 140), a.getHeight())); }
    }
    void paintBody(juce::Graphics& g) override {
        module(g, chordArea, "Chords", "ML-01");
        module(g, rollArea, "Melody", "ML-02");
        module(g, styleArea, "Style", "ML-03");
        module(g, outArea, "Preview  /  export", "ML-04");
        station::drawCaps(g, "Register", regLabel.toFloat(), juce::Justification::centredLeft, 10.0f, dim);
        g.setColour(dim); g.setFont(station::mono(11.5f));
        g.drawFittedText(mp.status, statusArea, juce::Justification::centredLeft, 1);
    }
    void tick() override {
        if (mp.uiVersion != shown) { shown = mp.uiVersion; refresh(); }
        const float b = mp.uiBeat.load();
        if (b != shownBeat) { shownBeat = b; roll.repaint(); strip.repaint(); }
        if (playB.getToggleState() != mp.ownPlay.load()) playB.setToggleState(mp.ownPlay.load(), juce::dontSendNotification);
    }
private:
    MelodyProcessor& mp;
    ChordStrip strip; Roll roll; harmony::DragTile drag;
    Segments style; Dial density, repeat, range, swing; Segments reg, sound; Dial volume; Switch chords, follow;
    juce::TextButton linkB{ "From Progression" }, fileB{ "MIDI file" }, manualB{ "Manual" }, keyB{ "Key" }, newB{ "New melody" }, playB{ "Play" };
    juce::Rectangle<int> chordArea, rollArea, styleArea, outArea, statusArea, regLabel;
    std::unique_ptr<juce::FileChooser> chooser;
    int shown = -1; float shownBeat = -2;
};

juce::AudioProcessorEditor* MelodyProcessor::createEditor() { return new MelodyEditor(*this); }
} // namespace

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MelodyProcessor(); }
