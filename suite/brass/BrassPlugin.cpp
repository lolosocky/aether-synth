// LGN Brass: real recorded brass, no synthesis. Trumpet, trombone, French horn, tuba and tenor sax, plus ready
// sections (soul horns, a brass section, low brass) that stack the players in octaves on every key.
// Seven articulations (sustain, vibrato, staccato, straight mute, harmon mute, fall, growl), switchable from the
// panel or with keyswitches. Sustains loop seamlessly and end with the player's own release; legato slides,
// scoops, falls, mod wheel dynamics.
//
// The samples are public domain (CC0): VS Chamber Orchestra 2 Community Edition and the Versilian Community
// Sample Library, both by Versilian Studios. They ship next to the plugin as "LGN Brass Samples.bin"
// (built by tools/brass_samples.py) and load in the background, shared by every instance.
#include "../common/Suite.h"
#include "../dsp/Brass.h"

namespace {
#include "Presets.inc"
using namespace lgn;
using station::ink; using station::dim; using station::faint; using station::hairline;

const juce::Colour kAccent{ 0xffe8b04a };   // polished brass
const char* kPackName = "LGN Brass Samples.bin";

// ------------------------------------------------------------------ players: one instrument or a section
struct Player { const char* name; const char* line; std::vector<BrassMember> members; };
const std::vector<Player>& players() {
    using namespace brass;
    static const std::vector<Player> p = {
        { "Trumpet", "Solo trumpet", { { Trumpet, 0, 0, 0 } } },
        { "Trombone", "1950s Olds trombone", { { Trombone, 0, 0, 0 } } },
        { "French Horn", "Solo horn", { { Horn, 0, 0, 0 } } },
        { "Tuba", "Solo tuba", { { Tuba, 0, 0, 0 } } },
        { "Tenor Sax", "Solo tenor sax", { { Sax, 0, 0, 0 } } },
        { "Soul Horns", "Trumpet, sax and trombone an octave down", { { Trumpet, 0, -2, -0.35, 0, 3 }, { Sax, -1, -3, 0.35, 6, -4 }, { Trombone, -1, -3, 0.05, 11, 2 } } },
        { "Brass Section", "Trumpet, horn, trombone, tuba", { { Trumpet, 0, -3, -0.3, 0, 2 }, { Horn, -1, -4, 0.4, 9, -3 }, { Trombone, -1, -4, -0.1, 5, 4 }, { Tuba, -2, -5, 0.1, 13, -2 } } },
        { "Low Brass", "Trombone with tuba an octave down", { { Trombone, 0, -1, -0.2, 0, 0 }, { Tuba, -1, -2, 0.2, 8, -3 } } },
    };
    return p;
}
juce::StringArray playerNames() { juce::StringArray a; for (auto& p : players()) a.add(p.name); return a; }
juce::StringArray artNames() { juce::StringArray a; for (int i = 0; i < brass::numArts; i++) a.add(brass::artName(i)); return a; }
constexpr int kKeyswitchLow = 24;   // C1 in FL Studio's naming: C1..F#1 pick the seven articulations

// ------------------------------------------------------------------ the sample pack
juce::Array<juce::File> packDirs() {
    juce::Array<juce::File> d;
    // next to the plugin binary: <bundle>/Contents/Resources (VST3 on both systems, AU on the Mac)
    const auto exe = juce::File::getSpecialLocation(juce::File::currentExecutableFile);
    d.add(exe.getParentDirectory().getParentDirectory().getChildFile("Resources"));
#if JUCE_MAC
    for (auto base : { juce::File("/Library/Audio/Plug-Ins"), juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("Library/Audio/Plug-Ins") }) {
        d.add(base.getChildFile("VST3/LGN Brass.vst3/Contents/Resources"));
        d.add(base.getChildFile("Components/LGN Brass.component/Contents/Resources"));
    }
    d.add(juce::File("/Library/Application Support/LGN/Brass"));
#elif JUCE_WINDOWS
    d.add(juce::File::getSpecialLocation(juce::File::globalApplicationsDirectory).getChildFile("Common Files/VST3/LGN Brass.vst3/Contents/Resources"));
    d.add(juce::File::getSpecialLocation(juce::File::commonApplicationDataDirectory).getChildFile("LGN/Brass"));
#endif
    d.add(juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("LGN/Brass"));
    return d;
}
juce::File findPack() {
    const auto env = juce::SystemStats::getEnvironmentVariable("LGN_BRASS_SAMPLES", {});
    if (env.isNotEmpty() && juce::File(env).existsAsFile()) return juce::File(env);
    for (auto& dir : packDirs()) if (auto f = dir.getChildFile(kPackName); f.existsAsFile()) return f;
    return {};
}

// The pack: "LGNBRASS", u32 version, u32 json length, json, then the Ogg Vorbis files. The file is read once;
// an instrument's recordings are decoded the first time a player needs it, so memory holds only what is used.
// Every LGN Brass in the session shares one copy.
class SharedPack : private juce::Thread {
public:
    static SharedPack& get() { static SharedPack s; return s; }
    // the newest snapshot (zones of every instrument decoded so far)
    std::shared_ptr<const BrassLibrary> library() { const juce::SpinLock::ScopedLockType l(lock); return lib; }
    std::shared_ptr<const BrassLibrary> tryLibrary() { const juce::SpinLock::ScopedTryLockType l(lock); return l.isLocked() ? lib : nullptr; }
    // audio-thread safe: ask for instruments (bit per instrument); the loader picks it up
    void want(uint32_t mask) { wanted.fetch_or(mask); }
    bool ready(uint32_t mask) const { return (loadedMask.load() & mask) == mask; }
    juce::String error() { const juce::SpinLock::ScopedLockType l(lock); return err; }
    float progress() const { return prog.load(); }
    void start() {
        if (started.exchange(true)) return;
        if (juce::SystemStats::getEnvironmentVariable("LGN_BRASS_SYNC", {}).isNotEmpty()) {   // tests: everything, now
            wanted = (1u << brass::numInsts) - 1; open(); for (int i = 0; i < brass::numInsts; i++) decode(i); return;
        }
        startThread(juce::Thread::Priority::low);
    }
    ~SharedPack() override { stopThread(4000); }
private:
    SharedPack() : juce::Thread("LGN Brass samples") {}
    void run() override {
        open();
        while (!threadShouldExit()) {
            const uint32_t todo = wanted.load() & ~loadedMask.load() & ~failedMask;
            if (todo && ok) { for (int i = 0; i < brass::numInsts && !threadShouldExit(); i++) if (todo & (1u << i)) decode(i); }
            else wait(60);
        }
    }
    void setError(const juce::String& e) { const juce::SpinLock::ScopedLockType l(lock); err = e; }
    void open() {
        const auto f = findPack();
        if (!f.existsAsFile()) { setError("Samples not found. Reinstall the suite so \"" + juce::String(kPackName) + "\" sits inside the LGN Brass plugin."); return; }
        if (!f.loadFileAsData(data) || data.getSize() < 16 || std::memcmp(data.getData(), "LGNBRASS", 8) != 0) { setError("The sample pack is damaged. Reinstall LGN Brass."); return; }
        const auto* bytes = static_cast<const uint8_t*>(data.getData());
        const uint32_t jl = (uint32_t)bytes[12] | ((uint32_t)bytes[13] << 8) | ((uint32_t)bytes[14] << 16) | ((uint32_t)bytes[15] << 24);
        if (16 + (size_t)jl > data.getSize()) { setError("The sample pack is damaged. Reinstall LGN Brass."); return; }
        const auto doc = juce::JSON::parse(juce::String::fromUTF8(reinterpret_cast<const char*>(bytes + 16), (int)jl));
        auto* zs = doc.getProperty("zones", {}).getArray();
        if (!zs) { setError("The sample pack is damaged. Reinstall LGN Brass."); return; }
        const size_t base = 16 + (size_t)jl;
        for (auto& zv : *zs) {
            Entry e;
            auto& z = e.zone;
            z.inst = brass::instIndex(zv.getProperty("inst", "").toString().toStdString());
            z.art = brass::artIndex(zv.getProperty("art", "").toString().toStdString());
            z.note = (int)zv.getProperty("note", 60); z.root = (double)zv.getProperty("root", 60.0);
            z.layer = (int)zv.getProperty("layer", 0); z.layers = (int)zv.getProperty("layers", 1); z.rr = (int)zv.getProperty("rr", 0);
            const auto kind = zv.getProperty("kind", "shot").toString();
            z.kind = kind == "sus" ? brass::Loop : kind == "hold" ? brass::Hold : brass::Shot;
            z.loopStart = (int)zv.getProperty("loopStart", -1); z.loopEnd = (int)zv.getProperty("loopEnd", -1); z.bodyLen = (int)zv.getProperty("bodyLen", -1);
            e.offset = base + (size_t)(juce::int64)zv.getProperty("offset", 0); e.size = (size_t)(juce::int64)zv.getProperty("size", 0);
            if (z.inst < 0 || z.art < 0 || e.offset + e.size > data.getSize()) continue;
            entries.push_back(std::move(e));
        }
        ok = !entries.empty();
        if (!ok) setError("The sample pack is damaged. Reinstall LGN Brass.");
    }
    void decode(int inst) {
        if (!ok) return;
        juce::OggVorbisAudioFormat ogg;
        const auto* bytes = static_cast<const uint8_t*>(data.getData());
        int total = 0, done = 0; for (auto& e : entries) total += e.zone.inst == inst;
        for (auto& e : entries) {
            if (e.zone.inst != inst || e.zone.pcm) continue;
            std::unique_ptr<juce::AudioFormatReader> r(ogg.createReaderFor(new juce::MemoryInputStream(bytes + e.offset, e.size, false), true));
            if (r && r->lengthInSamples > 0) {
                const int len = (int)r->lengthInSamples;
                juce::AudioBuffer<float> b(2, len); b.clear();
                r->read(&b, 0, len, 0, true, true);
                if (r->numChannels < 2) b.copyFrom(1, 0, b, 0, 0, len);
                e.zone.sr = r->sampleRate;
                e.zone.setAudio(b.getReadPointer(0), b.getReadPointer(1), len);
                if (e.zone.loopEnd > len) { e.zone.loopStart = e.zone.loopEnd = -1; if (e.zone.kind == brass::Loop) e.zone.kind = brass::Hold; }
            }
            prog = (float)++done / (float)juce::jmax(1, total);
            if (threadShouldExit()) return;
        }
        // publish a new snapshot with everything decoded so far (zones share their audio)
        auto l = std::make_shared<BrassLibrary>();
        for (auto& e : entries) if (e.zone.pcm) l->zones.push_back(e.zone);
        l->index();
        {
            const juce::SpinLock::ScopedLockType sl(lock);
            if (lib) retired.push_back(lib);   // old snapshots stay alive: the audio thread never frees one
            lib = l;
        }
        loadedMask.fetch_or(1u << inst);
    }
    struct Entry { BrassZone zone; size_t offset = 0, size = 0; };
    juce::MemoryBlock data; std::vector<Entry> entries; bool ok = false; uint32_t failedMask = 0;
    juce::SpinLock lock; std::shared_ptr<const BrassLibrary> lib; std::vector<std::shared_ptr<const BrassLibrary>> retired; juce::String err;
    std::atomic<bool> started{ false }; std::atomic<uint32_t> wanted{ 0 }, loadedMask{ 0 }; std::atomic<float> prog{ 0 };
};

// ------------------------------------------------------------------ processor
class BrassProcessor : public Processor {
public:
    BrassProcessor() : Processor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true), "LGNBrass", layout()) {
        setPresets(factoryPresets(), presetKeep());
        SharedPack::get().want(neededMask());
        SharedPack::get().start();
    }
    static param::Layout layout() {
        using namespace param;
        Layout l;
        addChoice(l, "player", "Player", playerNames(), 0);
        addChoice(l, "art", "Articulation", artNames(), 0);
        addChoice(l, "octave", "Octave", { "-2", "-1", "0", "+1", "+2" }, 2);
        addMs(l, "attack", "Attack", 0, 400, 0, 60);
        addMs(l, "release", "Release", 20, 4000, 1200, 600);
        addBool(l, "legato", "Legato", false);
        addMs(l, "glide", "Glide", 20, 400, 90, 100);
        addPct(l, "scoop", "Scoop", 0);
        addPct(l, "fall", "Fall", 0);
        addPct(l, "vibrato", "Vibrato", 0);
        addPct(l, "humanize", "Humanize", 35);
        addPct(l, "velocity", "Velocity", 60);
        addPct(l, "tone", "Tone", 50);
        addPct(l, "width", "Width", 100);
        param::add(l, "tune", "Tune", { -50, 50, 1 }, 0, "ct", 0);
        addDb(l, "volume", "Volume", -30, 6, 0);
        addBool(l, "keyswitch", "Keyswitches", true);
        addBool(l, "modwheel", "Mod Wheel Dynamics", true);
        return l;
    }
    bool isBusesLayoutSupported(const BusesLayout& b) const override {
        const auto out = b.getMainOutputChannelSet();
        return b.inputBuses.isEmpty() && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
    }
    bool acceptsMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 3.0; }
    void prepareToPlay(double sr, int) override {
        sampleRate = sr; engine.prepare(sr);
        for (auto& f : tone) f.reset();
        exprS.setTime(sr, 0.02); exprS.reset(1);
    }
    void reset() override { engine.reset(); }

    // the articulation in force (a keyswitch overrides the panel until the panel changes)
    int articulation() const {
        const int panel = juce::roundToInt(p("art"));
        const int ks = ksArt.load();
        return ks >= 0 && panel == ksPanel.load() ? ks : panel;
    }
    int playerIndex() const { return juce::jlimit(0, (int)players().size() - 1, juce::roundToInt(p("player"))); }

    void processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) override {
        juce::ScopedNoDenormals nd;
        const int n = buf.getNumSamples();
        buf.clear();
        // pick up newly decoded instruments (a try-lock: never waits)
        const uint32_t need = neededMask();
        SharedPack::get().want(need);
        if (lib == nullptr || haveMask != need) {
            auto& pack = SharedPack::get();
            const bool r = pack.ready(need);   // read before the snapshot: a snapshot is published before its bit is set
            if (auto l = pack.tryLibrary()) {
                if (l.get() != lastSnap) { lib = l; lastSnap = l.get(); engine.setLibrary(lib); }
                haveMask = r ? need : 0;
            }
        }
        // settings
        BrassSettings s;
        s.art = articulation();
        const int oct = juce::roundToInt(p("octave")) - 2;
        s.members = players()[(size_t)playerIndex()].members;
        for (auto& m : s.members) m.octave += oct;
        s.attackMs = p("attack"); s.releaseMs = p("release");
        s.legato = p("legato") > 0.5f; s.glideMs = p("glide");
        s.scoop = p("scoop") / 100.0; s.fall = p("fall") / 100.0; s.vibrato = p("vibrato") / 100.0;
        s.humanize = p("humanize") / 100.0; s.velSens = p("velocity") / 100.0; s.tuneCents = p("tune");
        engine.set(s);
        const bool ks = p("keyswitch") > 0.5f, wheel = p("modwheel") > 0.5f;
        float* L = buf.getWritePointer(0); float* R = buf.getNumChannels() > 1 ? buf.getWritePointer(1) : nullptr;
        scratch.resize((size_t)n);
        float* RR = R ? R : scratch.data();
        int pos = 0;
        auto render = [&](int upto) { if (upto > pos) { engine.process(L + pos, RR + pos, upto - pos); pos = upto; } };
        for (const auto m : midi) {
            const auto msg = m.getMessage();
            render(juce::jlimit(0, n, m.samplePosition));
            if (msg.isNoteOn()) {
                const int note = msg.getNoteNumber();
                if (ks && note >= kKeyswitchLow && note < kKeyswitchLow + brass::numArts) {
                    ksArt = note - kKeyswitchLow; ksPanel = juce::roundToInt(p("art"));
                    s.art = articulation(); engine.set(s);
                    continue;
                }
                engine.noteOn(note, msg.getFloatVelocity());
            } else if (msg.isNoteOff()) {
                const int note = msg.getNoteNumber();
                if (ks && note >= kKeyswitchLow && note < kKeyswitchLow + brass::numArts) continue;
                engine.noteOff(note);
            } else if (msg.isPitchWheel()) engine.setBend((msg.getPitchWheelValue() - 8192) / 8192.0 * 2.0);
            else if (msg.isController()) {
                const int cc = msg.getControllerNumber(); const double v = msg.getControllerValue() / 127.0;
                if (cc == 1 && wheel) wheelValue = v;
                else if (cc == 11) cc11 = v;
                else if (cc == 64) engine.setPedal(v >= 0.5);
                else if (cc == 120 || cc == 123) engine.allOff();
            } else if (msg.isAllNotesOff() || msg.isAllSoundOff()) engine.allOff();
        }
        // dynamics from the wheel / CC11: level, plus a darker tone when soft
        const double ex = (wheel ? wheelValue : 1.0) * cc11;
        engine.setExpression(exprS.next(ex));
        render(n);
        // tone (a gentle tilt: darker below the middle, brighter above), width, volume
        const double t = p("tone") / 100.0;
        const double exprDark = (1.0 - ex) * 6.0;
        const double shelf = (t - 0.5) * 18.0 - exprDark;
        if (std::abs(shelf - lastShelf) > 0.01) { for (auto& f : tone) f.set(Svf::highShelf, sampleRate, 2200, 0.6, shelf); lastShelf = shelf; }
        const double w = p("width") / 100.0, vol = dbToGain(p("volume")) * sectionGain();
        for (int i = 0; i < n; i++) {
            double l = tone[0].process(L[i]), r = tone[1].process(RR[i]);
            const double mid = 0.5 * (l + r), side = 0.5 * (l - r) * w;
            l = (mid + side) * vol; r = (mid - side) * vol;
            // a soft ceiling: big section chords round off near 0 dBFS instead of clipping
            auto soft = [](double x) { const double a = std::abs(x); return a < 0.7 ? x : std::copysign(0.7 + 0.29 * std::tanh((a - 0.7) / 0.29), x); };
            L[i] = (float)soft(l); RR[i] = (float)soft(r);
        }
        if (!R) for (int i = 0; i < n; i++) L[i] = 0.5f * (L[i] + RR[i]);
        engine.sounding(keys);
        for (int k = 0; k < 128; k++) uiKeys[(size_t)k].store(keys[(size_t)k], std::memory_order_relaxed);
        meterOutput(buf, n);
    }
    uint32_t neededMask() const { uint32_t m = 0; for (auto& x : players()[(size_t)playerIndex()].members) m |= 1u << x.inst; return m; }
    double sectionGain() const { return 1.0 / std::sqrt((double)players()[(size_t)playerIndex()].members.size()); }

    juce::AudioProcessorEditor* createEditor() override;
    BrassEngine engine;
    std::array<std::atomic<float>, 128> uiKeys{};
    std::atomic<int> ksArt{ -1 }, ksPanel{ -1 };
    std::shared_ptr<const BrassLibrary> lib;
private:
    const void* lastSnap = nullptr; uint32_t haveMask = 0;
    double sampleRate = 44100, wheelValue = 1, cc11 = 1, lastShelf = 1e9;
    std::array<Svf, 2> tone{};
    Smooth exprS;
    std::vector<float> scratch;
    std::array<float, 128> keys{};
};

// ------------------------------------------------------------------ editor parts
// A row of metal tiles bound to a choice parameter; tiles can be marked unavailable (drawn faint).
class Tiles : public juce::Component, private juce::AudioProcessorValueTreeState::Listener, private juce::AsyncUpdater {
public:
    Tiles(juce::AudioProcessorValueTreeState& s, const char* pid, int columns) : apvts(s), id(pid), cols(columns) { apvts.addParameterListener(id, this); }
    ~Tiles() override { apvts.removeParameterListener(id, this); }
    std::function<juce::String(int)> title, line;
    std::function<bool(int)> available = [](int) { return true; };
    std::function<int()> lit = [] { return -1; };   // shown lit instead of the parameter (keyswitch)
    int count = 0;
    void paint(juce::Graphics& g) override {
        const int sel = lit() >= 0 ? lit() : juce::roundToInt(apvts.getRawParameterValue(id)->load());
        for (int i = 0; i < count; i++) {
            auto r = cell(i).toFloat().reduced(4);
            const bool on = i == sel, ok = available(i);
            if (on) {
                station::drawGlow(g, r, 9, kAccent, 0.55f);
                g.setGradientFill(juce::ColourGradient(kAccent.brighter(0.15f), r.getX(), r.getY(), kAccent.darker(0.35f), r.getX(), r.getBottom(), false));
                g.fillRoundedRectangle(r, 9);
                station::drawBrushed(g, r, 9, 0.35f);
            } else station::drawPlate(g, r, 9, 0.8f);
            const auto txt = on ? station::onAccent(kAccent) : ok ? ink : faint;
            auto tr = r.reduced(10, 6);
            const bool two = line != nullptr && tr.getHeight() > 40;
            g.setColour(txt); g.setFont(juce::Font(station::sans(two ? 15.0f : 13.0f, station::bold)));
            g.drawFittedText(title(i), (two ? tr.removeFromTop(tr.getHeight() * 0.55f) : tr).toNearestInt(), two ? juce::Justification::bottomLeft : juce::Justification::centred, 1);
            if (two) { g.setColour(txt.withAlpha(0.7f)); g.setFont(juce::Font(station::sans(9.5f))); g.drawFittedText(line(i), tr.toNearestInt(), juce::Justification::topLeft, 2); }
        }
    }
    void mouseDown(const juce::MouseEvent& e) override {
        for (int i = 0; i < count; i++) if (cell(i).contains(e.getPosition())) {
            if (auto* q = apvts.getParameter(id)) { q->beginChangeGesture(); q->setValueNotifyingHost(q->convertTo0to1((float)i)); q->endChangeGesture(); }
            repaint(); return;
        }
    }
private:
    juce::Rectangle<int> cell(int i) const {
        const int rows = (count + cols - 1) / cols;
        const float w = getWidth() / (float)cols, h = getHeight() / (float)rows;
        return juce::Rectangle<float>((i % cols) * w, (i / cols) * h, w, h).toNearestInt();
    }
    void parameterChanged(const juce::String&, float) override { triggerAsyncUpdate(); }
    void handleAsyncUpdate() override { repaint(); }
    juce::AudioProcessorValueTreeState& apvts; juce::String id; int cols;
};

// Five and a half octaves of keys: the players' natural range shaded, keyswitches marked, sounding notes lit.
class Keys : public juce::Component {
public:
    explicit Keys(BrassProcessor& p) : proc(p) {}
    static constexpr int lo = 24, hi = 96;
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        station::drawWell(g, r, 8);
        r = r.reduced(8, 8);
        auto labels = r.removeFromBottom(14);
        int whites = 0; for (int k = lo; k <= hi; k++) whites += !black(k);
        const float ww = r.getWidth() / whites;
        // natural range of the current players (with the octave setting)
        int rl = 127, rh = 0;
        if (auto lib = SharedPack::get().library()) {
            const int oct = juce::roundToInt(proc.p("octave")) - 2;
            for (auto& m : players()[(size_t)proc.playerIndex()].members) { int a, b; lib->range(m.inst, a, b); rl = std::min(rl, a - 12 * (m.octave + oct)); rh = std::max(rh, b - 12 * (m.octave + oct)); }
        }
        const bool ks = proc.p("keyswitch") > 0.5f;
        const int art = proc.articulation();
        auto keyRect = [&](int k) {
            int wi = 0; for (int j = lo; j < k; j++) wi += !black(j);
            if (!black(k)) return juce::Rectangle<float>(r.getX() + wi * ww, r.getY(), ww, r.getHeight());
            return juce::Rectangle<float>(r.getX() + wi * ww - ww * 0.32f, r.getY(), ww * 0.64f, r.getHeight() * 0.6f);
        };
        for (int pass = 0; pass < 2; pass++)
            for (int k = lo; k <= hi; k++) {
                if (black(k) != (pass == 1)) continue;
                auto kr = keyRect(k).reduced(0.6f, 0);
                const bool inRange = k >= rl - 2 && k <= rh + 5;
                const bool isKs = ks && k >= kKeyswitchLow && k < kKeyswitchLow + brass::numArts;
                juce::Colour c = black(k) ? juce::Colour(0xff121317) : juce::Colour(inRange ? 0xffd9d5ca : 0xff6c6a64);
                if (isKs) c = black(k) ? juce::Colour(0xff3a2c14) : juce::Colour(0xff8a6a30);
                if (isKs && k - kKeyswitchLow == art) c = kAccent;
                g.setColour(c); g.fillRoundedRectangle(kr, 2);
                const float lit = proc.uiKeys[(size_t)k].load();
                if (lit > 0.01f) { g.setColour(kAccent.withAlpha(0.35f + 0.6f * lit)); g.fillRoundedRectangle(kr, 2); }
                g.setColour(juce::Colour(0xff000000).withAlpha(0.5f)); g.drawRoundedRectangle(kr, 2, 0.8f);
            }
        g.setFont(station::mono(9.0f)); g.setColour(faint);
        for (int k = lo; k <= hi; k += 12) {
            auto kr = keyRect(k);
            g.drawText("C" + juce::String(k / 12 - 1), juce::Rectangle<float>(kr.getX(), labels.getY() + 2, 30, 12), juce::Justification::centredLeft);
        }
        if (ks) {
            auto a = keyRect(kKeyswitchLow), b = keyRect(kKeyswitchLow + brass::numArts - 1);
            g.setColour(kAccent.withAlpha(0.9f));
            g.drawText("ARTICULATIONS", juce::Rectangle<float>(a.getX() + 24, labels.getY() + 2, b.getRight() - a.getX() - 20, 12), juce::Justification::centredLeft);
        }
    }
private:
    static bool black(int k) { const int pc = k % 12; return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10; }
    BrassProcessor& proc;
};

// ------------------------------------------------------------------ editor
class BrassEditor : public Editor {
public:
    explicit BrassEditor(BrassProcessor& p)
        : Editor(p, "Brass", "Real recorded brass", kAccent, 1120, 880), bp(p),
          playerTiles(p.apvts, "player", 4), artTiles(p.apvts, "art", 7), keys(p),
          attack(p.apvts, "attack", "Attack"), release(p.apvts, "release", "Release"), glide(p.apvts, "glide", "Glide"),
          scoop(p.apvts, "scoop", "Scoop"), fall(p.apvts, "fall", "Fall"), vibrato(p.apvts, "vibrato", "Vibrato"),
          humanize(p.apvts, "humanize", "Humanize"), velocity(p.apvts, "velocity", "Velocity"), tone(p.apvts, "tone", "Tone"),
          width(p.apvts, "width", "Width"), tune(p.apvts, "tune", "Tune"), volume(p.apvts, "volume", "Volume"),
          octave(p.apvts, "octave"), legato(p.apvts, "legato", "Legato"), keyswitch(p.apvts, "keyswitch", "Keyswitches C1-F#1"),
          modwheel(p.apvts, "modwheel", "Mod wheel = dynamics") {
        playerTiles.count = (int)players().size();
        playerTiles.title = [](int i) { return juce::String(players()[(size_t)i].name); };
        playerTiles.line = [](int i) { return juce::String(players()[(size_t)i].line); };
        artTiles.count = brass::numArts;
        artTiles.title = [](int i) { return juce::String(brass::artName(i)); };
        artTiles.available = [this](int a) {
            auto lib = SharedPack::get().library(); if (!lib) return true;
            for (auto& m : players()[(size_t)bp.playerIndex()].members) if (lib->has(m.inst, a)) return true;
            return false;
        };
        artTiles.lit = [this] { const int ks = bp.ksArt.load(); return ks >= 0 && bp.ksPanel.load() == juce::roundToInt(bp.p("art")) ? ks : -1; };
        for (juce::Component* c : std::initializer_list<juce::Component*>{ &playerTiles, &artTiles, &keys, &attack, &release, &glide, &scoop, &fall, &vibrato,
                                                                           &humanize, &velocity, &tone, &width, &tune, &volume, &octave, &legato, &keyswitch, &modwheel })
            body.addAndMakeVisible(c);
        legato.button.setTooltip("Overlapping notes slide into each other (one line at a time)");
        keyswitch.button.setTooltip("Keys C1 to F#1 switch articulation: Sustain, Vibrato, Staccato, Mute, Harmon, Fall, Growl");
        modwheel.button.setTooltip("The mod wheel controls how loud and bright the players are, like breath");
        setReady();
    }
protected:
    void layout(juce::Rectangle<int> r) override {
        auto top = r.removeFromTop(236);
        playersArea = top.removeFromLeft(top.getWidth() * 62 / 100); top.removeFromLeft(12); statusArea = top;
        playerTiles.setBounds(playersArea.reduced(12, 10).withTrimmedTop(station::kModuleTitle - 10));
        r.removeFromTop(12);
        artArea = r.removeFromTop(104);
        artTiles.setBounds(artArea.reduced(12, 10).withTrimmedTop(station::kModuleTitle - 10));
        r.removeFromTop(12);
        keysArea = r.removeFromTop(118);
        keys.setBounds(keysArea.reduced(12, 10).withTrimmedTop(station::kModuleTitle - 12));
        r.removeFromTop(12);
        controlsArea = r;
        auto k = r.reduced(14, 10).withTrimmedTop(station::kModuleTitle - 10);
        auto side = k.removeFromRight(230); k.removeFromRight(10);
        octaveArea = side.removeFromTop(46); octave.setBounds(octaveArea.withTrimmedTop(16));
        side.removeFromTop(8);
        side.removeFromTop(6);
        for (Switch* s : { &legato, &keyswitch, &modwheel }) { s->setBounds(side.removeFromTop(30)); side.removeFromTop(8); }
        auto row1 = k.removeFromTop(k.getHeight() / 2), row2 = k;
        const int w1 = row1.getWidth() / 6;
        for (Dial* d : { &attack, &release, &glide, &scoop, &fall, &vibrato }) d->setBounds(row1.removeFromLeft(w1));
        for (Dial* d : { &humanize, &velocity, &tone, &width, &tune, &volume }) d->setBounds(row2.removeFromLeft(w1));
    }
    void paintBody(juce::Graphics& g) override {
        module(g, playersArea, "Players", "BR-01");
        module(g, statusArea, "Now playing", "BR-02");
        module(g, artArea, "Articulation", "BR-03");
        module(g, keysArea, "Keys", "BR-04");
        module(g, controlsArea, "Shape", "BR-05");
        station::drawCaps(g, "Octave", octaveArea.withHeight(12).toFloat(), juce::Justification::centredLeft, 8.5f, dim);
        // status: what is playing, which recordings, or why nothing is
        auto s = statusArea.reduced(18, 12).withTrimmedTop(station::kModuleTitle - 6).toFloat();
        auto& pack = SharedPack::get();
        const auto err = pack.error();
        const auto lib = pack.library();
        const auto& pl = players()[(size_t)bp.playerIndex()];
        g.setColour(ink); g.setFont(juce::Font(station::sans(26.0f, station::bold)));
        g.drawFittedText(pl.name, s.removeFromTop(34).toNearestInt(), juce::Justification::centredLeft, 1);
        const int art = bp.articulation();
        g.setColour(kAccent); g.setFont(juce::Font(station::sans(15.0f)));
        g.drawFittedText(juce::String(brass::artName(art)) + (bp.ksArt.load() >= 0 && art != juce::roundToInt(bp.p("art")) ? "  (keyswitch)" : ""), s.removeFromTop(24).toNearestInt(), juce::Justification::centredLeft, 1);
        s.removeFromTop(8);
        g.setFont(juce::Font(station::sans(11.0f))); g.setColour(dim);
        juce::String info;
        if (err.isNotEmpty()) { g.setColour(juce::Colour(0xffff6b5b)); info = err; }
        else if (!lib || !pack.ready(bp.neededMask())) info = "Loading samples... " + juce::String(juce::roundToInt(pack.progress() * 100)) + "%";
        else {
            juce::StringArray lines;
            for (auto& m : pl.members) {
                const int used = lib->resolve(m.inst, art);
                juce::String l = juce::String(brass::instName(m.inst));
                if (m.octave < 0) l << " (" << m.octave << " oct)";
                l << ": " << (used == art ? "recorded " + juce::String(brass::artName(art)).toLowerCase() : "no " + juce::String(brass::artName(art)).toLowerCase() + " recording, plays " + juce::String(brass::artName(used)).toLowerCase() + (art == brass::Vibrato ? " with vibrato" : art == brass::Fall ? " with a fall" : ""));
                lines.add(l);
            }
            info = lines.joinIntoString("\n");
        }
        g.drawFittedText(info, s.removeFromTop(86).toNearestInt(), juce::Justification::topLeft, 6);
        g.setFont(station::mono(9.0f)); g.setColour(faint);
        g.drawFittedText("Samples: Versilian Studios VSCO 2 CE + VCSL, public domain (CC0)", s.toNearestInt(), juce::Justification::bottomLeft, 2);
    }
    void tick() override {
        keys.repaint(); artTiles.repaint();
        if (!SharedPack::get().ready(bp.neededMask())) { body.repaint(statusArea); wasLoading = true; }
        else if (wasLoading) { wasLoading = false; body.repaint(statusArea); repaint(); }
        const int a = bp.articulation(); if (a != lastArt) { lastArt = a; body.repaint(statusArea); }
    }
private:
    BrassProcessor& bp;
    Tiles playerTiles, artTiles; Keys keys;
    Dial attack, release, glide, scoop, fall, vibrato, humanize, velocity, tone, width, tune, volume;
    Segments octave; Switch legato, keyswitch, modwheel;
    juce::Rectangle<int> playersArea, statusArea, artArea, keysArea, controlsArea, octaveArea;
    int lastArt = -1; bool wasLoading = true;
};

juce::AudioProcessorEditor* BrassProcessor::createEditor() { return new BrassEditor(*this); }
} // namespace

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BrassProcessor(); }
