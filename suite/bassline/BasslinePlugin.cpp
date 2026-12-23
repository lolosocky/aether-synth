// LGN Bassline: writes basslines over a chord progression. The chords come from LGN Progression (linked
// automatically), from a MIDI file dropped on it, or typed in by hand. Seven styles (boom bap, trap 808, drill,
// lo-fi, R&B, funk, walking) with density, syncopation, glide and swing; a gliding 808 to preview it in time with
// the song; drag the result into FL Studio's piano roll as MIDI.
#include "../common/Harmony.h"
#include "../dsp/Preview.h"

namespace {
#include "Presets.inc"
using namespace lgn;
namespace th = lgn::theory;
using station::ink; using station::dim; using station::faint;

const juce::Colour kAccent{ 0xffc6e23a };   // 808 lime
constexpr int kMaxSlots = 32;
enum Source { linked, file, manual };

juce::StringArray fromC(const char* const* n, int count) { juce::StringArray a; for (int i = 0; i < count; i++) a.add(n[i]); return a; }

class BasslineProcessor : public Processor, private juce::Timer {
public:
    BasslineProcessor() : Processor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true), "LGNBassline", layout()) {
        setPresets(factoryPresets(), presetKeep());
        slots = { { th::Chord{ 9, th::Q::Min7 }, 4 }, { th::Chord{ 5, th::Q::Maj7 }, 4 }, { th::Chord{ 0, th::Q::Maj }, 4 }, { th::Chord{ 7, th::Q::Maj }, 4 } };
        key = 9; scale = th::Scale::Minor;
        pollLink(true);
        rebuild();
        startTimerHz(10);
    }
    ~BasslineProcessor() override { stopTimer(); }
    static param::Layout layout() {
        using namespace param;
        Layout l;
        addChoice(l, "style", "Style", fromC(th::bassStyleNames(), (int)th::BassStyle::count), 1);
        addPct(l, "density", "Density", 50);
        addPct(l, "sync", "Syncopation", 50);
        addPct(l, "glide", "Glide", 35);
        addPct(l, "swing", "Swing", 0);
        addChoice(l, "register", "Register", { "Low", "Mid", "High" }, 1);
        addMs(l, "decay", "808 Decay", 80, 4000, 1100, 700);
        addPct(l, "drive", "808 Drive", 30);
        addDb(l, "volume", "Volume", -30, 6, -6);
        addBool(l, "follow", "Play With Song", true);
        return l;
    }

    // ------------------------------------------------------------ chords and the bassline (message thread)
    std::vector<th::Slot> slots;
    int key = 0; th::Scale scale = th::Scale::Minor;
    Source source = linked; juce::String sourceName, status;
    uint32_t seed = 1;
    std::vector<th::Note> notes;   // the current bassline, for the editor
    int uiVersion = 0;
    std::atomic<bool> ownPlay{ false };
    std::atomic<float> uiBeat{ -1 };
    std::atomic<double> lastBpm{ 90 };

    th::BassParams params() const {
        th::BassParams bp;
        bp.style = (th::BassStyle)juce::roundToInt(p("style"));
        bp.density = p("density") / 100.0; bp.syncopation = p("sync") / 100.0; bp.glide = p("glide") / 100.0; bp.swing = p("swing") / 100.0;
        static const int lows[] = { 24, 28, 33 };
        bp.low = lows[juce::jlimit(0, 2, juce::roundToInt(p("register")))];
        bp.seed = seed; bp.tonic = key; bp.scale = scale;
        return bp;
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
        return harmony::writeTempMidi(notes, lastBpm.load(), "LGN Bassline - " + juce::String(th::bassStyleNames()[(int)params().style]) + " - " + names.joinIntoString(" ").substring(0, 60));
    }

    // ------------------------------------------------------------ audio
    bool isBusesLayoutSupported(const BusesLayout& b) const override {
        const auto out = b.getMainOutputChannelSet();
        return b.inputBuses.isEmpty() && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
    }
    bool acceptsMidi() const override { return true; }
    void prepareToPlay(double sr, int) override { sampleRate = sr; bass.prepare(sr); rebuild(); }
    void reset() override { bass.kill(); }
    void processAudio(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) override {
        juce::ScopedNoDenormals nd;
        const int n = buf.getNumSamples();
        buf.clear();
        shared.fetch(play, seen);
        // playing a key auditions the bassline's notes transposed? No: keys just preview an 808 at that pitch.
        for (const auto m : midi) {
            const auto msg = m.getMessage();
            if (msg.isNoteOn()) bass.noteOn(msg.getNoteNumber(), msg.getFloatVelocity());
            else if (msg.isNoteOff()) bass.noteOff(msg.getNoteNumber());
            else if (msg.isAllNotesOff() || msg.isAllSoundOff()) bass.allOff();
        }
        bass.set(p("decay") / 1000.0, p("drive") / 100.0, 0.03 + 0.12 * p("glide") / 100.0);
        double from = 0, to = 0; bool restarted = false;
        const bool running = clock.advance(getPlayHead(), p("follow") > 0.5f, ownPlay.load(), n, sampleRate, from, to, restarted);
        lastBpm = clock.bpm;
        float* L = buf.getWritePointer(0); float* R = buf.getNumChannels() > 1 ? buf.getWritePointer(1) : nullptr;
        scratch.resize((size_t)n); std::fill(scratch.begin(), scratch.end(), 0.0f);
        float* RR = R ? R : scratch.data();
        if (running) {
            if (restarted) bass.allOff();
            harmony::playLoop(play, from, to, restarted, n,
                [&](int pitch, int vel) { bass.noteOn(pitch, vel / 127.0f); },
                [&](int pitch) { bass.noteOff(pitch); },
                [&](int o, int m) { bass.process(L + o, RR + o, m); });
            uiBeat = (float)std::fmod(std::fmod(to, play.loop) + play.loop, play.loop);
        } else {
            if (wasRunning) bass.allOff();
            bass.process(L, RR, n);
            uiBeat = -1;
        }
        wasRunning = running;
        const float g = juce::Decibels::decibelsToGain(p("volume"));   // ramped from the last block's value: no zipper
        if (lastVol < 0) lastVol = g;
        buf.applyGainRamp(0, 0, n, lastVol, g); if (R) buf.applyGainRamp(1, 0, n, lastVol, g);
        lastVol = g;
        meterOutput(buf, n);
    }
    double getTailLengthSeconds() const override { return 4.0; }
    juce::AudioProcessorEditor* createEditor() override;

    // ------------------------------------------------------------ state
    void getStateInformation(juce::MemoryBlock& dest) override {
        auto st = apvts.copyState();
        st.setProperty("preset", currentPreset(), nullptr); st.setProperty("presetModified", presetModified(), nullptr);
        st.removeChild(st.getChildWithName("bassline"), nullptr);
        auto t = harmony::slotsToTree(slots, "bassline");
        t.setProperty("key", key, nullptr); t.setProperty("scale", (int)scale, nullptr); t.setProperty("source", (int)source, nullptr);
        t.setProperty("sourceName", sourceName, nullptr); t.setProperty("seed", (int)seed, nullptr); t.setProperty("stamp", linkStamp, nullptr);
        st.appendChild(t, nullptr);
        if (auto xml = st.createXml()) copyXmlToBinary(*xml, dest);
    }
    void setStateInformation(const void* data, int size) override {
        Processor::setStateInformation(data, size);
        auto t = apvts.state.getChildWithName("bassline");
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
        // the first chord is usually home
        key = slots[0].chord.root;
        scale = th::minorThird(slots[0].chord.q) || slots[0].chord.q == th::Q::Power ? th::Scale::Minor : th::Scale::Major;
    }
    // follow LGN Progression. `force` takes the file even if it is older than what we have.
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
    void rebuild() {
        notes = th::bassline(slots, params());
        harmony::PlayData d;
        d.count = std::min<int>((int)notes.size(), harmony::PlayData::kMaxNotes);
        for (int i = 0; i < d.count; i++) d.notes[(size_t)i] = notes[(size_t)i];
        d.loop = th::totalBeats(slots);
        d.slots = std::min<int>((int)slots.size(), harmony::PlayData::kMaxSlots); double t = 0;
        for (int i = 0; i < d.slots; i++) { d.slotStart[(size_t)i] = t; d.slotBeats[(size_t)i] = slots[(size_t)i].beats; t += slots[(size_t)i].beats; }
        shared.publish(d);
        if (source == manual) status = "Your chords";
        uiVersion++;
    }
    void timerCallback() override {
        double h = 0;
        for (auto* id : { "style", "density", "sync", "glide", "swing", "register" }) h = h * 31.0 + p(id);
        if (h != paramHash) { paramHash = h; rebuild(); }
        if (++polls % 5 == 0) pollLink(false);
    }

    juce::int64 linkStamp = 0, linkModified = 0; double paramHash = -1; int polls = 0;
    harmony::Shared shared; harmony::PlayData play; uint64_t seen = 0;
    harmony::Clock clock; bool wasRunning = false;
    Preview808 bass; double sampleRate = 48000; float lastVol = -1; std::vector<float> scratch;
};

// ---------------------------------------------------------------- chord strip (click a chord to change it)
class ChordStrip : public juce::Component, public juce::SettableTooltipClient {
public:
    explicit ChordStrip(BasslineProcessor& p) : proc(p) { setTooltip("Click a chord to change it, its length, or add and remove chords"); }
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
    BasslineProcessor& proc;
};

// ---------------------------------------------------------------- piano roll
class Roll : public juce::Component {
public:
    explicit Roll(BasslineProcessor& p) : proc(p) {}
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        station::drawWell(g, r, 8);
        r = r.reduced(8);
        const auto& notes = proc.notes;
        const double total = th::totalBeats(proc.slots);
        if (total <= 0) return;
        int lo = 127, hi = 0; for (auto& n : notes) { lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); }
        if (notes.empty()) { lo = 28; hi = 40; }
        lo -= 2; hi += 2; if (hi - lo < 14) { const int c = (lo + hi) / 2; lo = c - 7; hi = c + 7; }
        auto keys = r.removeFromLeft(34.0f);
        const float rowH = r.getHeight() / (float)(hi - lo + 1);
        auto y = [&](int pitch) { return r.getBottom() - (pitch - lo + 1) * rowH; };
        auto x = [&](double beat) { return r.getX() + (float)(beat / total) * r.getWidth(); };
        // rows: black keys darker, C labelled
        for (int pch = lo; pch <= hi; pch++) {
            const int pc = pch % 12; const bool black = pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
            if (black) { g.setColour(station::ink.withAlpha(0.025f)); g.fillRect(r.getX(), y(pch), r.getWidth(), rowH); }
            if (pc == 0) {
                g.setColour(station::ink.withAlpha(0.07f)); g.fillRect(r.getX(), y(pch) + rowH - 1, r.getWidth(), 1.0f);
                g.setColour(faint); g.setFont(station::mono(9.0f)); g.drawText("C" + juce::String(pch / 12 - 1), keys.withY(y(pch)).withHeight(rowH), juce::Justification::centredLeft);
            }
        }
        // beats and bars
        for (int b = 0; b <= (int)total; b++) { g.setColour(station::ink.withAlpha(b % 4 == 0 ? 0.13f : 0.045f)); g.fillRect(x(b), r.getY(), 1.0f, r.getHeight()); }
        // chord changes
        double t = 0;
        for (auto& s : proc.slots) {
            g.setColour(kAccent.withAlpha(0.35f)); g.fillRect(x(t), r.getY(), 1.5f, r.getHeight());
            g.setColour(dim); g.setFont(station::mono(10.0f, true)); g.drawText(proc.name(s.chord), juce::Rectangle<float>(x(t) + 4, r.getY() + 2, 120, 14), juce::Justification::left);
            t += s.beats;
        }
        // notes, with the slides drawn as a line into the next note
        for (size_t i = 0; i < notes.size(); i++) {
            const auto& n = notes[i];
            const float x0 = x(n.start), x1 = x(std::min(total, n.start + n.len));
            auto nr = juce::Rectangle<float>(x0, y(n.pitch) + 1, std::max(3.0f, x1 - x0 - 1), std::max(3.0f, rowH - 2));
            g.setColour(kAccent.withAlpha(0.35f + 0.65f * n.vel / 127.0f)); g.fillRoundedRectangle(nr, 2.5f);
            g.setColour(kAccent.brighter(0.4f)); g.drawRoundedRectangle(nr, 2.5f, 0.8f);
            if (n.slide && i + 1 < notes.size()) {
                const auto& m = notes[i + 1];
                juce::Path pth; pth.startNewSubPath(x(m.start) - 6, y(n.pitch) + rowH / 2); pth.lineTo(x(m.start) + 2, y(m.pitch) + rowH / 2);
                g.setColour(ink.withAlpha(0.8f)); g.strokePath(pth, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
        }
        const float beat = proc.uiBeat.load();
        if (beat >= 0) { g.setColour(ink.withAlpha(0.85f)); g.fillRect(x(beat), r.getY(), 1.5f, r.getHeight()); }
    }
private:
    BasslineProcessor& proc;
};

// ---------------------------------------------------------------- the editor
class BasslineEditor : public Editor, public juce::FileDragAndDropTarget {
public:
    explicit BasslineEditor(BasslineProcessor& p)
        : Editor(p, "Bassline", "Bass writer", kAccent, 1180, 780), bp(p), strip(p), roll(p), drag(kAccent),
          style(p.apvts, "style"), density(p.apvts, "density", "Density"), sync(p.apvts, "sync", "Syncopation"), glide(p.apvts, "glide", "Glide"),
          swing(p.apvts, "swing", "Swing"), reg(p.apvts, "register"), decay(p.apvts, "decay", "Decay"), drive(p.apvts, "drive", "Drive"),
          volume(p.apvts, "volume", "Volume"), follow(p.apvts, "follow", "Play with song") {
        for (juce::Component* c : std::initializer_list<juce::Component*>{ &strip, &roll, &drag, &style, &density, &sync, &glide, &swing, &reg, &decay, &drive, &volume, &follow,
                                                                         &linkB, &fileB, &manualB, &newB, &playB })
            body.addAndMakeVisible(c);
        for (auto* b : { &linkB, &fileB, &manualB }) { b->getProperties().set("led", true); b->setRadioGroupId(7); }
        linkB.setTooltip("Follow the chords in LGN Progression (any instance, updates live)");
        fileB.setTooltip("Read the chords from a MIDI file (or drop one anywhere on this window)");
        manualB.setTooltip("Type in your own chords: click a chord below to change it");
        linkB.onClick = [this] { bp.setSource(linked); refresh(); };
        manualB.onClick = [this] { bp.editSlots(bp.slots); refresh(); };
        fileB.onClick = [this] {
            chooser = std::make_unique<juce::FileChooser>("Chords from a MIDI file", juce::File::getSpecialLocation(juce::File::userDocumentsDirectory), "*.mid;*.midi");
            chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& fc) {
                if (fc.getResult().existsAsFile()) bp.loadMidi(fc.getResult());
                refresh();
            });
        };
        newB.getProperties().set("tone", "accent");
        newB.setTooltip("A new variation of this style over the same chords");
        newB.onClick = [this] { bp.newVariation(); refresh(); };
        playB.setClickingTogglesState(true);
        playB.setTooltip("Loop the bassline on the preview 808. With Play with song on, it also plays whenever FL plays.");
        playB.onClick = [this] { bp.ownPlay = playB.getToggleState(); };
        density.slider.setTooltip("How many notes: just the roots, up to a busy line");
        sync.slider.setTooltip("Off-beat pushes versus notes on the beat");
        glide.slider.setTooltip("How often notes slide into the next (overlapping notes: turn on Slide or Portamento on your 808 in FL)");
        swing.slider.setTooltip("Delay the off sixteenths for a lazier pocket");
        drag.makeFile = [this] { return bp.exportFile(); };
        drag.caption = [this] { const double b = th::totalBeats(bp.slots); return juce::String((int)bp.notes.size()) + " notes, " + juce::String(b / 4.0, 0) + (b == 4 ? " bar" : " bars"); };
        strip.onChange = [this] { refresh(); };
        setReady();
        refresh();
    }
    bool isInterestedInFileDrag(const juce::StringArray& files) override { for (auto& f : files) if (f.endsWithIgnoreCase(".mid") || f.endsWithIgnoreCase(".midi")) return true; return false; }
    void filesDropped(const juce::StringArray& files, int, int) override {
        for (auto& f : files) if (f.endsWithIgnoreCase(".mid") || f.endsWithIgnoreCase(".midi")) { bp.loadMidi(juce::File(f)); break; }
        refresh();
    }
protected:
    void refresh() {
        linkB.setToggleState(bp.source == linked, juce::dontSendNotification);
        fileB.setToggleState(bp.source == file, juce::dontSendNotification);
        manualB.setToggleState(bp.source == manual, juce::dontSendNotification);
        strip.repaint(); roll.repaint(); drag.repaint(); body.repaint();
    }
    void layout(juce::Rectangle<int> r) override {
        chordArea = r.removeFromTop(150); r.removeFromTop(12);
        {   auto a = chordArea.reduced(14, 10).withTrimmedTop(station::kModuleTitle - 10);
            auto row = a.removeFromTop(32);
            linkB.setBounds(row.removeFromLeft(170)); row.removeFromLeft(6);
            fileB.setBounds(row.removeFromLeft(130)); row.removeFromLeft(6);
            manualB.setBounds(row.removeFromLeft(110)); row.removeFromLeft(14);
            statusArea = row;
            a.removeFromTop(10);
            strip.setBounds(a); }
        rollArea = r.removeFromTop(290); r.removeFromTop(12);
        {   auto a = rollArea.reduced(12, 10);
            auto head = a.removeFromTop(station::kModuleTitle - 10);
            playB.setBounds(head.removeFromRight(80).withSizeKeepingCentre(80, 24)); head.removeFromRight(8);
            newB.setBounds(head.removeFromRight(130).withSizeKeepingCentre(130, 24));
            roll.setBounds(a.withTrimmedTop(4)); }
        outArea = r.removeFromRight(420); r.removeFromRight(12); styleArea = r;
        {   auto a = styleArea.reduced(14, 10).withTrimmedTop(station::kModuleTitle - 10);
            style.setBounds(a.removeFromTop(30)); a.removeFromTop(8);
            auto rg = a.removeFromRight(170); regLabel = rg.removeFromTop(18); reg.setBounds(rg.removeFromTop(28));
            a.removeFromRight(8);
            const int w = a.getWidth() / 4;
            for (Dial* d : { &density, &sync, &glide, &swing }) d->setBounds(a.removeFromLeft(w)); }
        {   auto a = outArea.reduced(14, 10).withTrimmedTop(station::kModuleTitle - 10);
            auto right = a.removeFromRight(170);
            drag.setBounds(right.removeFromBottom(60)); right.removeFromBottom(10);
            follow.setBounds(right.removeFromBottom(28));
            const int w = a.getWidth() / 3;
            for (Dial* d : { &decay, &drive, &volume }) d->setBounds(a.removeFromLeft(w)); }
    }
    void paintBody(juce::Graphics& g) override {
        module(g, chordArea, "Chords", "BL-01");
        module(g, rollArea, "Bassline", "BL-02");
        module(g, styleArea, "Style", "BL-03");
        module(g, outArea, "808 preview  /  export", "BL-04");
        station::drawCaps(g, "Register", regLabel.toFloat(), juce::Justification::centredLeft, 10.0f, dim);
        g.setColour(dim); g.setFont(station::mono(11.5f));
        g.drawFittedText(bp.status, statusArea, juce::Justification::centredLeft, 1);
    }
    void tick() override {
        if (bp.uiVersion != shown) { shown = bp.uiVersion; refresh(); }
        const float b = bp.uiBeat.load();
        if (b != shownBeat) { shownBeat = b; roll.repaint(); strip.repaint(); }
        if (playB.getToggleState() != bp.ownPlay.load()) playB.setToggleState(bp.ownPlay.load(), juce::dontSendNotification);
    }
private:
    BasslineProcessor& bp;
    ChordStrip strip; Roll roll; harmony::DragTile drag;
    Segments style; Dial density, sync, glide, swing; Segments reg; Dial decay, drive, volume; Switch follow;
    juce::TextButton linkB{ "From Progression" }, fileB{ "MIDI file" }, manualB{ "Manual" }, newB{ "New variation" }, playB{ "Play" };
    juce::Rectangle<int> chordArea, rollArea, styleArea, outArea, statusArea, regLabel;
    std::unique_ptr<juce::FileChooser> chooser;
    int shown = -1; float shownBeat = -2;
};

juce::AudioProcessorEditor* BasslineProcessor::createEditor() { return new BasslineEditor(*this); }
} // namespace

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BasslineProcessor(); }
