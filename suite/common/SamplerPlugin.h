// The shell shared by LGN's sampled instruments (Strings, Woodwinds, Mallets, Bass): the sample pack loader, the
// processor and the editor. Each plugin's .cpp defines samplerConfig() (its instruments, articulations, players
// and look), includes its Presets.inc, then includes this file.
//
// Pack format (built by tools/sample_pack.py):
//   8-byte magic, u32 version, u32 json length, json {"insts":[...], "arts":[...], "zones":[...]}, then Ogg files.
// Instruments are decoded the first time a player needs one, in the background, and shared by every instance.
#pragma once
#include "Suite.h"
#include "../dsp/Sampler.h"
#include "../dsp/Reverb.h"
#include <functional>
#include <map>

namespace {
using namespace lgn;
using station::ink; using station::dim; using station::faint; using station::hairline;

// Modelled instruments that play beside the recordings (LGN Keys' electric pianos and organs). Instruments numbered
// from SamplerConfig::firstSynthInst up are sent here instead of to the sampler; the layer adds into the output.
struct SynthLayer {
    virtual ~SynthLayer() = default;
    virtual void prepare(double sr, int maxBlock) = 0;
    virtual void set(const std::function<float(const char*)>& p) = 0;
    virtual void noteOn(int inst, int key, int note, double vel, double gainDb, double pan, double detuneCents) = 0;
    virtual void noteOff(int key) = 0;
    virtual void pedal(bool down) = 0;
    virtual void bend(double semis) = 0;
    virtual void controller(int cc, double v) = 0;
    virtual void allOff() = 0;
    virtual void process(float* L, float* R, int n) = 0;   // adds into L and R
    virtual void sounding(std::array<float, 128>& keys) const = 0;   // max() into keys
    virtual int activeVoices() const = 0;
};

struct SamplerPlayer { const char* name; const char* line; std::vector<SamplerMember> members; };
struct SamplerConfig {
    const char* product = "Sampler";         // "Strings" -> plugin "LGN Strings", pack "LGN Strings Samples.bin"
    const char* subtitle = "";
    juce::Colour accent{ 0xffd0a060 };
    const char* stateId = "LGNSampler";
    const char* magic = "LGNSMPLR";           // 8 characters
    const char* envVar = "LGN_SAMPLER_SAMPLES";
    std::vector<const char*> insts, arts;
    std::vector<std::vector<int>> fallback;  // per articulation
    std::vector<SamplerPlayer> players; int playerCols = 4;
    std::vector<const char*> dials;          // twelve parameter ids for the Shape module, in two rows
    int keyswitchLow = 24;                   // C1 in FL Studio's naming
    bool keyswitchDefault = true, legatoDefault = false, foldDefault = true;
    double releaseDefault = 600;
    const char* credits = "";
    const char* code = "SM";                 // module codes: SM-01..
    std::function<void(SamplerSettings&, std::function<float(const char*)>)> tweak;   // plugin-specific settings
    std::function<std::unique_ptr<SynthLayer>()> synth; int firstSynthInst = 1 << 20;
    std::map<juce::String, juce::String> labels;   // dial label overrides
    juce::String modwheelLabel = "Mod wheel = dynamics";
};
const SamplerConfig& samplerConfig();

juce::String dialLabel(const juce::String& id) {
    if (auto o = samplerConfig().labels.find(id); o != samplerConfig().labels.end()) return o->second;
    static const std::map<juce::String, juce::String> m = {
        { "attack", "Attack" }, { "release", "Release" }, { "glide", "Glide" }, { "scoop", "Scoop" }, { "fall", "Fall" },
        { "vibrato", "Vibrato" }, { "tremolo", "Tremolo" }, { "tremrate", "Trem Rate" }, { "drive", "Drive" }, { "room", "Room" },
        { "humanize", "Humanize" }, { "velocity", "Velocity" }, { "tone", "Tone" }, { "width", "Width" }, { "tune", "Tune" }, { "volume", "Volume" }, { "char1", "Character" }, { "char2", "Colour" } };
    auto it = m.find(id); return it != m.end() ? it->second : id;
}

juce::String productName() { return "LGN " + juce::String(samplerConfig().product); }
juce::String packName() { return productName() + " Samples.bin"; }

// ------------------------------------------------------------------ the sample pack
juce::Array<juce::File> packDirs() {
    juce::Array<juce::File> d;
    const auto exe = juce::File::getSpecialLocation(juce::File::currentExecutableFile);
    d.add(exe.getParentDirectory().getParentDirectory().getChildFile("Resources"));
    const auto prod = productName();
#if JUCE_MAC
    for (auto base : { juce::File("/Library/Audio/Plug-Ins"), juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("Library/Audio/Plug-Ins") }) {
        d.add(base.getChildFile("VST3/" + prod + ".vst3/Contents/Resources"));
        d.add(base.getChildFile("Components/" + prod + ".component/Contents/Resources"));
    }
    d.add(juce::File("/Library/Application Support/LGN/" + juce::String(samplerConfig().product)));
#elif JUCE_WINDOWS
    d.add(juce::File::getSpecialLocation(juce::File::globalApplicationsDirectory).getChildFile("Common Files/VST3/" + prod + ".vst3/Contents/Resources"));
    d.add(juce::File::getSpecialLocation(juce::File::commonApplicationDataDirectory).getChildFile("LGN/" + juce::String(samplerConfig().product)));
#endif
    d.add(juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("LGN/" + juce::String(samplerConfig().product)));
    return d;
}
juce::File findPack() {
    const auto env = juce::SystemStats::getEnvironmentVariable(samplerConfig().envVar, {});
    if (env.isNotEmpty() && juce::File(env).existsAsFile()) return juce::File(env);
    for (auto& dir : packDirs()) if (auto f = dir.getChildFile(packName()); f.existsAsFile()) return f;
    return {};
}

class SharedPack : private juce::Thread {
public:
    static SharedPack& get() { static SharedPack s; return s; }
    std::shared_ptr<const SamplerLibrary> library() { const juce::SpinLock::ScopedLockType l(lock); return lib; }
    std::shared_ptr<const SamplerLibrary> tryLibrary() { const juce::SpinLock::ScopedTryLockType l(lock); return l.isLocked() ? lib : nullptr; }
    void want(uint64_t mask) { wanted.fetch_or(mask); }
    bool ready(uint64_t mask) const { return (loadedMask.load() & mask) == mask; }
    juce::String error() { const juce::SpinLock::ScopedLockType l(lock); return err; }
    float progress() const { return prog.load(); }
    void start() {
        if (started.exchange(true)) return;
        if (juce::SystemStats::getEnvironmentVariable("LGN_SAMPLER_SYNC", {}).isNotEmpty()) {   // tests: everything, now
            open(); for (int i = 0; i < (int)samplerConfig().insts.size(); i++) decode(i); return;
        }
        startThread(juce::Thread::Priority::low);
    }
    ~SharedPack() override { stopThread(4000); }
private:
    SharedPack() : juce::Thread("LGN samples") {}
    void run() override {
        open();
        const int ni = (int)samplerConfig().insts.size();
        while (!threadShouldExit()) {
            const uint64_t todo = wanted.load() & ~loadedMask.load();
            if (todo && ok) { for (int i = 0; i < ni && !threadShouldExit(); i++) if (todo & (1ull << i)) decode(i); }
            else wait(60);
        }
    }
    void setError(const juce::String& e) { const juce::SpinLock::ScopedLockType l(lock); err = e; }
    static int indexOf(const std::vector<const char*>& v, const juce::String& s) { for (int i = 0; i < (int)v.size(); i++) if (s == v[(size_t)i]) return i; return -1; }
    void open() {
        const auto& cfg = samplerConfig();
        const auto damaged = "The sample pack is damaged. Reinstall " + productName() + ".";
        const auto f = findPack();
        if (!f.existsAsFile()) { setError("Samples not found. Reinstall the suite so \"" + packName() + "\" sits inside the " + productName() + " plugin."); return; }
        if (!f.loadFileAsData(data) || data.getSize() < 16 || std::memcmp(data.getData(), cfg.magic, 8) != 0) { setError(damaged); return; }
        const auto* bytes = static_cast<const uint8_t*>(data.getData());
        const uint32_t jl = (uint32_t)bytes[12] | ((uint32_t)bytes[13] << 8) | ((uint32_t)bytes[14] << 16) | ((uint32_t)bytes[15] << 24);
        if (16 + (size_t)jl > data.getSize()) { setError(damaged); return; }
        const auto doc = juce::JSON::parse(juce::String::fromUTF8(reinterpret_cast<const char*>(bytes + 16), (int)jl));
        auto* zs = doc.getProperty("zones", {}).getArray();
        if (!zs) { setError(damaged); return; }
        const size_t base = 16 + (size_t)jl;
        for (auto& zv : *zs) {
            Entry e; auto& z = e.zone;
            z.inst = indexOf(cfg.insts, zv.getProperty("inst", "").toString());
            z.art = indexOf(cfg.arts, zv.getProperty("art", "").toString());
            z.note = (int)zv.getProperty("note", 60); z.root = (double)zv.getProperty("root", 60.0);
            z.layer = (int)zv.getProperty("layer", 0); z.layers = (int)zv.getProperty("layers", 1); z.rr = (int)zv.getProperty("rr", 0);
            const auto kind = zv.getProperty("kind", "shot").toString();
            z.kind = kind == "sus" ? smp::Loop : kind == "hold" ? smp::Hold : smp::Shot;
            z.loopStart = (int)zv.getProperty("loopStart", -1); z.loopEnd = (int)zv.getProperty("loopEnd", -1); z.bodyLen = (int)zv.getProperty("bodyLen", -1);
            e.offset = base + (size_t)(juce::int64)zv.getProperty("offset", 0); e.size = (size_t)(juce::int64)zv.getProperty("size", 0);
            if (z.inst < 0 || z.art < 0 || e.offset + e.size > data.getSize()) continue;
            entries.push_back(std::move(e));
        }
        ok = !entries.empty();
        if (!ok) setError(damaged);
    }
    void decode(int inst) {
        if (!ok) return;
        const auto& cfg = samplerConfig();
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
                if (e.zone.loopEnd > len) { e.zone.loopStart = e.zone.loopEnd = -1; if (e.zone.kind == smp::Loop) e.zone.kind = smp::Hold; }
            }
            prog = (float)++done / (float)juce::jmax(1, total);
            if (threadShouldExit()) return;
        }
        auto l = std::make_shared<SamplerLibrary>();
        l->numInsts = (int)cfg.insts.size(); l->numArts = (int)cfg.arts.size(); l->fallback = cfg.fallback;
        for (auto& e : entries) if (e.zone.pcm) l->zones.push_back(e.zone);
        l->index();
        {
            const juce::SpinLock::ScopedLockType sl(lock);
            if (lib) retired.push_back(lib);   // old snapshots stay alive: the audio thread never frees one
            lib = l;
        }
        loadedMask.fetch_or(1ull << inst);
    }
    struct Entry { SamplerZone zone; size_t offset = 0, size = 0; };
    juce::MemoryBlock data; std::vector<Entry> entries; bool ok = false;
    juce::SpinLock lock; std::shared_ptr<const SamplerLibrary> lib; std::vector<std::shared_ptr<const SamplerLibrary>> retired; juce::String err;
    std::atomic<bool> started{ false }; std::atomic<uint64_t> wanted{ 0 }, loadedMask{ 0 }; std::atomic<float> prog{ 0 };
};

juce::StringArray playerNames() { juce::StringArray a; for (auto& p : samplerConfig().players) a.add(p.name); return a; }
juce::StringArray artNames() { juce::StringArray a; for (auto* s : samplerConfig().arts) a.add(s); return a; }

// ------------------------------------------------------------------ processor
class SamplerProcessor : public Processor {
public:
    SamplerProcessor() : Processor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true), samplerConfig().stateId, layout()) {
        setPresets(factoryPresets(), presetKeep());
        SharedPack::get().want(neededMask());
        SharedPack::get().start();
    }
    static param::Layout layout() {
        using namespace param;
        const auto& c = samplerConfig();
        Layout l;
        addChoice(l, "player", "Player", playerNames(), 0);
        addChoice(l, "art", "Articulation", artNames(), 0);
        addChoice(l, "octave", "Octave", { "-2", "-1", "0", "+1", "+2" }, 2);
        addMs(l, "attack", "Attack", 0, 600, 0, 60);
        addMs(l, "release", "Release", 20, 5000, (float)c.releaseDefault, 600);
        addBool(l, "legato", "Legato", c.legatoDefault);
        addMs(l, "glide", "Glide", 20, 400, 90, 100);
        addPct(l, "scoop", "Scoop", 0);
        addPct(l, "fall", "Fall", 0);
        addPct(l, "vibrato", "Vibrato", 0);
        addPct(l, "tremolo", "Tremolo", 0);
        param::add(l, "tremrate", "Tremolo Rate", { 1, 12, 0.01f }, 5.5f, "Hz", 1);
        addPct(l, "drive", "Drive", 0);
        addPct(l, "room", "Room", 0);
        addPct(l, "humanize", "Humanize", 30);
        addPct(l, "velocity", "Velocity", 60);
        addPct(l, "tone", "Tone", 50);
        addPct(l, "width", "Width", 100);
        param::add(l, "tune", "Tune", { -50, 50, 1 }, 0, "ct", 0);
        addDb(l, "volume", "Volume", -30, 12, 0);
        addPct(l, "char1", "Character", 50);
        addPct(l, "char2", "Colour", 30);
        addBool(l, "fold", "Fold Into Range", c.foldDefault);
        addBool(l, "keyswitch", "Keyswitches", c.keyswitchDefault);
        addBool(l, "modwheel", "Mod Wheel Dynamics", false);
        return l;
    }
    bool isBusesLayoutSupported(const BusesLayout& b) const override {
        const auto out = b.getMainOutputChannelSet();
        return b.inputBuses.isEmpty() && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
    }
    bool acceptsMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 4.0; }
    void prepareToPlay(double sr, int maxBlock) override {
        sampleRate = sr; engine.prepare(sr);
        for (auto& f : tone) f.reset();
        exprS.setTime(sr, 0.02); exprS.reset(1);
        for (auto* sm : { &volS, &widthS, &driveS }) sm->setTime(sr, 0.02);
        volS.reset(dbToGain(p("volume")) * sectionGain()); widthS.reset(p("width") / 100.0); driveS.reset(p("drive") / 100.0);
        verb.prepare(sr);
        if (samplerConfig().synth && !synthL) synthL = samplerConfig().synth();
        if (synthL) synthL->prepare(sr, juce::jmax(maxBlock, 4096));
        scratch.assign((size_t)juce::jmax(maxBlock, 4096), 0.0f);
    }
    void reset() override { engine.reset(); verb.reset(); if (synthL) synthL->allOff(); }
    int numArts() const { return (int)samplerConfig().arts.size(); }
    int articulation() const {
        const int panel = juce::roundToInt(p("art"));
        const int ks = ksArt.load();
        return ks >= 0 && panel == ksPanel.load() ? ks : panel;
    }
    int playerIndex() const { return juce::jlimit(0, (int)samplerConfig().players.size() - 1, juce::roundToInt(p("player"))); }
    bool isKeyswitch(int note) const { const int lo = samplerConfig().keyswitchLow; return numArts() > 1 && note >= lo && note < lo + numArts(); }

    void processAudio(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) override {
        juce::ScopedNoDenormals nd;
        const int n = buf.getNumSamples();
        buf.clear();
        const uint64_t need = neededMask();
        SharedPack::get().want(need);
        if (lib == nullptr || haveMask != need) {
            auto& pack = SharedPack::get();
            const bool r = pack.ready(need);
            if (auto l = pack.tryLibrary()) {
                if (l.get() != lastSnap) { lib = l; lastSnap = l.get(); engine.setLibrary(lib); }
                haveMask = r ? need : 0;
            }
        }
        SamplerSettings s;
        s.art = articulation();
        const int oct = juce::roundToInt(p("octave")) - 2;
        s.members = samplerConfig().players[(size_t)playerIndex()].members;
        for (auto& m : s.members) m.octave += oct;
        s.attackMs = p("attack"); s.releaseMs = p("release");
        s.legato = p("legato") > 0.5f; s.glideMs = p("glide");
        s.scoop = p("scoop") / 100.0; s.fall = p("fall") / 100.0; s.vibrato = p("vibrato") / 100.0;
        s.tremolo = p("tremolo") / 100.0; s.tremRate = p("tremrate");
        s.humanize = p("humanize") / 100.0; s.velSens = p("velocity") / 100.0; s.tuneCents = p("tune");
        s.fold = p("fold") > 0.5f;
        if (samplerConfig().tweak) samplerConfig().tweak(s, [this](const char* id) { return p(id); });
        engine.set(s);
        const bool ks = p("keyswitch") > 0.5f, wheel = p("modwheel") > 0.5f;
        float* L = buf.getWritePointer(0); float* R = buf.getNumChannels() > 1 ? buf.getWritePointer(1) : nullptr;
        if (scratch.size() < (size_t)n) scratch.resize((size_t)n);
        float* RR = R ? R : scratch.data();
        int pos = 0;
        if (synthL) synthL->set([this](const char* id) { return p(id); });
        auto render = [&](int upto) { if (upto > pos) { engine.process(L + pos, RR + pos, upto - pos); if (synthL) synthL->process(L + pos, RR + pos, upto - pos); pos = upto; } };
        const int firstSynth = samplerConfig().firstSynthInst;
        for (const auto m : midi) {
            const auto msg = m.getMessage();
            render(juce::jlimit(0, n, m.samplePosition));
            if (msg.isNoteOn()) {
                const int note = msg.getNoteNumber();
                if (ks && isKeyswitch(note)) {
                    ksArt = note - samplerConfig().keyswitchLow; ksPanel = juce::roundToInt(p("art"));
                    s.art = articulation(); engine.set(s);
                    continue;
                }
                engine.noteOn(note, msg.getFloatVelocity());
                if (synthL) for (const auto& m : s.members) if (m.inst >= firstSynth) {
                    const int nn = note + 12 * m.octave;
                    if (nn >= 0 && nn < 128) synthL->noteOn(m.inst - firstSynth, note, nn, msg.getFloatVelocity(), m.gainDb, m.pan, m.detuneCents + s.tuneCents);
                }
            } else if (msg.isNoteOff()) {
                const int note = msg.getNoteNumber();
                if (ks && isKeyswitch(note)) continue;
                engine.noteOff(note);
                if (synthL) synthL->noteOff(note);
            } else if (msg.isPitchWheel()) { engine.setBend((msg.getPitchWheelValue() - 8192) / 8192.0 * 2.0); if (synthL) synthL->bend((msg.getPitchWheelValue() - 8192) / 8192.0 * 2.0); }
            else if (msg.isController()) {
                const int cc = msg.getControllerNumber(); const double v = msg.getControllerValue() / 127.0;
                if (synthL) synthL->controller(cc, v);
                if (cc == 1 && wheel) wheelValue = v;
                else if (cc == 11) cc11 = v;
                else if (cc == 64) { engine.setPedal(v >= 0.5); if (synthL) synthL->pedal(v >= 0.5); }
                else if (cc == 120 || cc == 123) { engine.allOff(); if (synthL) synthL->allOff(); }
            } else if (msg.isAllNotesOff() || msg.isAllSoundOff()) { engine.allOff(); if (synthL) synthL->allOff(); }
        }
        const double ex = (wheel ? wheelValue : 1.0) * cc11;
        engine.setExpression(exprS.next(ex));
        render(n);
        // drive (warm saturation, level-matched), tone tilt, room, width, volume, soft ceiling
        // drive, width and volume glide per sample (20 ms), so turning or automating them never zippers
        const double driveT = p("drive") / 100.0;
        const double t = p("tone") / 100.0;
        const double shelf = (t - 0.5) * 18.0 - (1.0 - ex) * 6.0;
        if (std::abs(shelf - lastShelf) > 0.01) { for (auto& f : tone) f.set(Svf::highShelf, sampleRate, 2200, 0.6, shelf); lastShelf = shelf; }
        for (int i = 0; i < n; i++) {
            double l = L[i], r = RR[i];
            const double drive = driveS.next(driveT);
            if (drive > 0.005) {
                const double k = 1.0 + 7.0 * drive * drive, comp = 1.0 / std::tanh(std::min(k * 0.35, 3.0)) * 0.35;
                const double wet = std::min(1.0, drive / 0.02);   // fades the shaper in from zero, no jump at the threshold
                l = l + (std::tanh(l * k) * comp - l) * wet; r = r + (std::tanh(r * k) * comp - r) * wet;
            }
            L[i] = (float)tone[0].process(l); RR[i] = (float)tone[1].process(r);
        }
        const double room = p("room") / 100.0;
        if (room > 0.005 || verbOn) {
            VerbParams vp; vp.character = room < 0.5 ? VerbDsp::room : VerbDsp::hall; vp.sizePct = 35 + 50 * room; vp.decayS = 0.7 + 2.6 * room;
            vp.preMs = 12; vp.dampHz = 6500; vp.lowCutHz = 180; vp.mix = 0.45 * room; vp.modPct = 25;
            verb.set(vp);
            float* ch[2] = { L, RR };
            verb.process(ch, 2, n);
            verbOn = room > 0.005 || engine.activeVoices() > 0 || (synthL && synthL->activeVoices() > 0);
        }
        const double wT = p("width") / 100.0, volT = dbToGain(p("volume")) * sectionGain();
        for (int i = 0; i < n; i++) {
            double l = L[i], r = RR[i];
            const double w = widthS.next(wT), vol = volS.next(volT);
            const double mid = 0.5 * (l + r), side = 0.5 * (l - r) * w;
            l = (mid + side) * vol; r = (mid - side) * vol;
            auto soft = [](double x) { const double a = std::abs(x); return a < 0.7 ? x : std::copysign(0.7 + 0.29 * std::tanh((a - 0.7) / 0.29), x); };
            L[i] = (float)soft(l); RR[i] = (float)soft(r);
        }
        if (!R) for (int i = 0; i < n; i++) L[i] = 0.5f * (L[i] + RR[i]);
        engine.sounding(keys);
        if (synthL) synthL->sounding(keys);
        for (int kk = 0; kk < 128; kk++) uiKeys[(size_t)kk].store(keys[(size_t)kk], std::memory_order_relaxed);
        meterOutput(buf, n);
    }
    uint64_t neededMask() const { uint64_t m = 0; for (auto& x : samplerConfig().players[(size_t)playerIndex()].members) if (x.inst < samplerConfig().firstSynthInst) m |= 1ull << x.inst; return m; }
    double sectionGain() const { return 1.0 / std::sqrt((double)samplerConfig().players[(size_t)playerIndex()].members.size()); }

    juce::AudioProcessorEditor* createEditor() override;
    SamplerEngine engine;
    std::array<std::atomic<float>, 128> uiKeys{};
    std::atomic<int> ksArt{ -1 }, ksPanel{ -1 };
    std::shared_ptr<const SamplerLibrary> lib;
private:
    const void* lastSnap = nullptr; uint64_t haveMask = 0;
    double sampleRate = 44100, wheelValue = 1, cc11 = 1, lastShelf = 1e9;
    std::array<Svf, 2> tone{};
    Smooth exprS, volS, widthS, driveS;
    VerbDsp verb; bool verbOn = false;
    std::unique_ptr<SynthLayer> synthL;
    std::vector<float> scratch;
    std::array<float, 128> keys{};
};

// ------------------------------------------------------------------ editor parts
class Tiles : public juce::Component, private juce::AudioProcessorValueTreeState::Listener, private juce::AsyncUpdater {
public:
    Tiles(juce::AudioProcessorValueTreeState& s, const char* pid, int columns) : apvts(s), id(pid), cols(columns) { apvts.addParameterListener(id, this); }
    ~Tiles() override { apvts.removeParameterListener(id, this); }
    std::function<juce::String(int)> title, line;
    std::function<bool(int)> available = [](int) { return true; };
    std::function<int()> lit = [] { return -1; };
    int count = 0;
    void paint(juce::Graphics& g) override {
        const auto accent = samplerConfig().accent;
        const int sel = lit() >= 0 ? lit() : juce::roundToInt(apvts.getRawParameterValue(id)->load());
        for (int i = 0; i < count; i++) {
            auto r = cell(i).toFloat().reduced(4);
            const bool on = i == sel, ok = available(i);
            if (on) {
                station::drawGlow(g, r, 9, accent, 0.55f);
                g.setGradientFill(juce::ColourGradient(accent.brighter(0.15f), r.getX(), r.getY(), accent.darker(0.35f), r.getX(), r.getBottom(), false));
                g.fillRoundedRectangle(r, 9);
                station::drawBrushed(g, r, 9, 0.35f);
            } else station::drawPlate(g, r, 9, 0.8f);
            const auto txt = on ? station::onAccent(accent) : ok ? ink : faint;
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

// Six octaves of keys: the players' recorded range shaded, keyswitches marked, sounding notes lit.
class KeyStrip : public juce::Component {
public:
    explicit KeyStrip(SamplerProcessor& p) : proc(p) {}
    static constexpr int lo = 12, hi = 96;
    void paint(juce::Graphics& g) override {
        const auto accent = samplerConfig().accent;
        auto r = getLocalBounds().toFloat();
        station::drawWell(g, r, 8);
        r = r.reduced(8, 8);
        auto labels = r.removeFromBottom(14);
        int whites = 0; for (int k = lo; k <= hi; k++) whites += !black(k);
        const float ww = r.getWidth() / whites;
        int rl = 127, rh = 0;
        if (auto lib = SharedPack::get().library()) {
            const int oct = juce::roundToInt(proc.p("octave")) - 2;
            for (auto& m : samplerConfig().players[(size_t)proc.playerIndex()].members) { int a, b; lib->range(m.inst, a, b); rl = std::min(rl, a - 12 * (m.octave + oct)); rh = std::max(rh, b - 12 * (m.octave + oct)); }
        }
        const bool fold = proc.p("fold") > 0.5f;
        const bool ks = proc.p("keyswitch") > 0.5f && proc.numArts() > 1;
        const int art = proc.articulation(), ksLo = samplerConfig().keyswitchLow;
        auto keyRect = [&](int k) {
            int wi = 0; for (int j = lo; j < k; j++) wi += !black(j);
            if (!black(k)) return juce::Rectangle<float>(r.getX() + wi * ww, r.getY(), ww, r.getHeight());
            return juce::Rectangle<float>(r.getX() + wi * ww - ww * 0.32f, r.getY(), ww * 0.64f, r.getHeight() * 0.6f);
        };
        for (int pass = 0; pass < 2; pass++)
            for (int k = lo; k <= hi; k++) {
                if (black(k) != (pass == 1)) continue;
                auto kr = keyRect(k).reduced(0.6f, 0);
                const bool inRange = fold || (k >= rl - 2 && k <= rh + 5);
                const bool isKs = ks && k >= ksLo && k < ksLo + proc.numArts();
                juce::Colour c = black(k) ? juce::Colour(0xff121317) : juce::Colour(inRange ? 0xffd9d5ca : 0xff6c6a64);
                if (fold && !black(k) && (k < rl - 1 || k > rh + 2)) c = juce::Colour(0xffbdb8ac);   // folded keys: a shade darker
                if (isKs) c = black(k) ? accent.darker(1.6f) : accent.darker(0.6f);
                if (isKs && k - ksLo == art) c = accent;
                g.setColour(c); g.fillRoundedRectangle(kr, 2);
                const float litv = proc.uiKeys[(size_t)k].load();
                if (litv > 0.01f) { g.setColour(accent.withAlpha(0.35f + 0.6f * litv)); g.fillRoundedRectangle(kr, 2); }
                g.setColour(juce::Colour(0xff000000).withAlpha(0.5f)); g.drawRoundedRectangle(kr, 2, 0.8f);
            }
        g.setFont(station::mono(9.0f)); g.setColour(faint);
        for (int k = lo; k <= hi; k += 12) {
            auto kr = keyRect(k);
            g.drawText("C" + juce::String(k / 12 - 1), juce::Rectangle<float>(kr.getX(), labels.getY() + 2, 30, 12), juce::Justification::centredLeft);
        }
        if (ks) {
            auto a = keyRect(ksLo), b = keyRect(ksLo + proc.numArts() - 1);
            g.setColour(accent.withAlpha(0.9f));
            g.drawText("ARTIC.", juce::Rectangle<float>(a.getX() + 24, labels.getY() + 2, juce::jmax(60.0f, b.getRight() - a.getX() - 20), 12), juce::Justification::centredLeft);
        }
    }
private:
    static bool black(int k) { const int pc = k % 12; return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10; }
    SamplerProcessor& proc;
};

// ------------------------------------------------------------------ editor
class SamplerEditor : public Editor {
public:
    explicit SamplerEditor(SamplerProcessor& p)
        : Editor(p, samplerConfig().product, samplerConfig().subtitle, samplerConfig().accent, 1120, 880), sp(p),
          playerTiles(p.apvts, "player", samplerConfig().playerCols), artTiles(p.apvts, "art", juce::jmax(1, (int)samplerConfig().arts.size())), keys(p),
          octave(p.apvts, "octave"), legato(p.apvts, "legato", "Legato (one line, slides)"), fold(p.apvts, "fold", "Fold into range"),
          keyswitch(p.apvts, "keyswitch", "Keyswitches"), modwheel(p.apvts, "modwheel", samplerConfig().modwheelLabel) {
        const auto& c = samplerConfig();
        for (auto* id : c.dials) dials.add(new Dial(p.apvts, id, dialLabel(id)));
        playerTiles.count = (int)c.players.size();
        playerTiles.title = [](int i) { return juce::String(samplerConfig().players[(size_t)i].name); };
        playerTiles.line = [](int i) { return juce::String(samplerConfig().players[(size_t)i].line); };
        artTiles.count = (int)c.arts.size();
        artTiles.title = [](int i) { return juce::String(samplerConfig().arts[(size_t)i]); };
        artTiles.available = [this](int a) {
            auto lib = SharedPack::get().library(); if (!lib) return true;
            for (auto& m : samplerConfig().players[(size_t)sp.playerIndex()].members) if (m.art < 0 && lib->has(m.inst, a)) return true;
            return false;
        };
        artTiles.lit = [this] { const int ks = sp.ksArt.load(); return ks >= 0 && sp.ksPanel.load() == juce::roundToInt(sp.p("art")) ? ks : -1; };
        for (juce::Component* comp : std::initializer_list<juce::Component*>{ &playerTiles, &artTiles, &keys, &octave, &legato, &fold, &keyswitch, &modwheel }) body.addAndMakeVisible(comp);
        for (auto* d : dials) body.addAndMakeVisible(d);
        fold.button.setTooltip("Every key plays: keys below or above the instrument's real range are moved by octaves into it");
        legato.button.setTooltip("Overlapping notes slide into each other (one line at a time)");
        const int ksLo = c.keyswitchLow;
        keyswitch.button.setTooltip("Keys " + juce::MidiMessage::getMidiNoteName(ksLo, true, true, 4) + " and up switch articulation");
        keyswitch.button.setButtonText("Keyswitches " + juce::MidiMessage::getMidiNoteName(ksLo, true, true, 4) + "-" + juce::MidiMessage::getMidiNoteName(ksLo + juce::jmax(0, (int)c.arts.size() - 1), true, true, 4));
        modwheel.button.setTooltip("The mod wheel controls how loud and bright the players are");
        setReady();
    }
protected:
    void layout(juce::Rectangle<int> r) override {
        const bool arts = samplerConfig().arts.size() > 1;
        auto top = r.removeFromTop(arts ? 236 : 300);
        playersArea = top.removeFromLeft(top.getWidth() * 62 / 100); top.removeFromLeft(12); statusArea = top;
        playerTiles.setBounds(playersArea.reduced(12, 10).withTrimmedTop(station::kModuleTitle - 10));
        r.removeFromTop(12);
        if (arts) {
            artArea = r.removeFromTop(104);
            artTiles.setBounds(artArea.reduced(12, 10).withTrimmedTop(station::kModuleTitle - 10));
            r.removeFromTop(12);
        } else { artArea = {}; artTiles.setVisible(false); }
        keysArea = r.removeFromTop(118);
        keys.setBounds(keysArea.reduced(12, 10).withTrimmedTop(station::kModuleTitle - 12));
        r.removeFromTop(12);
        controlsArea = r;
        auto k = r.reduced(14, 10).withTrimmedTop(station::kModuleTitle - 10);
        auto side = k.removeFromRight(240); k.removeFromRight(10);
        octaveArea = side.removeFromTop(46); octave.setBounds(octaveArea.withTrimmedTop(16));
        side.removeFromTop(12);
        for (Switch* s : { &fold, &legato, &keyswitch, &modwheel }) { s->setBounds(side.removeFromTop(28)); side.removeFromTop(6); }
        keyswitch.setVisible(arts);
        const int per = (dials.size() + 1) / 2;
        auto row1 = k.removeFromTop(k.getHeight() / 2), row2 = k;
        const int w1 = row1.getWidth() / juce::jmax(1, per);
        for (int i = 0; i < dials.size(); i++) dials[i]->setBounds((i < per ? row1 : row2).removeFromLeft(w1));
    }
    void paintBody(juce::Graphics& g) override {
        const auto& c = samplerConfig();
        const juce::String code(c.code);
        module(g, playersArea, "Players", code + "-01");
        module(g, statusArea, "Now playing", code + "-02");
        if (!artArea.isEmpty()) module(g, artArea, "Articulation", code + "-03");
        module(g, keysArea, "Keys", code + "-04");
        module(g, controlsArea, "Shape", code + "-05");
        station::drawCaps(g, "Octave", octaveArea.withHeight(12).toFloat(), juce::Justification::centredLeft, 8.5f, dim);
        auto s = statusArea.reduced(18, 12).withTrimmedTop(station::kModuleTitle - 6).toFloat();
        auto& pack = SharedPack::get();
        const auto err = pack.error();
        const auto lib = pack.library();
        const auto& pl = c.players[(size_t)sp.playerIndex()];
        g.setColour(ink); g.setFont(juce::Font(station::sans(26.0f, station::bold)));
        g.drawFittedText(pl.name, s.removeFromTop(34).toNearestInt(), juce::Justification::centredLeft, 1);
        const int art = sp.articulation();
        if (c.arts.size() > 1) {
            g.setColour(c.accent); g.setFont(juce::Font(station::sans(15.0f)));
            g.drawFittedText(juce::String(c.arts[(size_t)juce::jlimit(0, (int)c.arts.size() - 1, art)]) + (sp.ksArt.load() >= 0 && art != juce::roundToInt(sp.p("art")) ? "  (keyswitch)" : ""),
                             s.removeFromTop(24).toNearestInt(), juce::Justification::centredLeft, 1);
        }
        s.removeFromTop(8);
        g.setFont(juce::Font(station::sans(11.0f))); g.setColour(dim);
        juce::String info;
        if (err.isNotEmpty()) { g.setColour(juce::Colour(0xffff6b5b)); info = err; }
        else if (sp.neededMask() != 0 && (!lib || !pack.ready(sp.neededMask()))) info = "Loading samples... " + juce::String(juce::roundToInt(pack.progress() * 100)) + "%";
        else {
            juce::StringArray lines;
            for (auto& m : pl.members) {
                if (m.inst >= c.firstSynthInst) { lines.add(juce::String(c.insts[(size_t)m.inst]) + ": modelled" + (m.octave != 0 ? " (" + juce::String(m.octave > 0 ? "+" : "") + juce::String(m.octave) + " oct)" : juce::String())); continue; }
                const int want = m.art >= 0 ? m.art : art;
                const int used = lib->resolve(m.inst, want);
                int lo, hi; lib->range(m.inst, lo, hi);
                juce::String l = juce::String(c.insts[(size_t)m.inst]);
                if (m.octave != 0) l << " (" << (m.octave > 0 ? "+" : "") << m.octave << " oct)";
                if (c.arts.size() > 1) l << ": " << juce::String(c.arts[(size_t)juce::jlimit(0, (int)c.arts.size() - 1, used)]).toLowerCase() << (used != want ? " (no " + juce::String(c.arts[(size_t)juce::jlimit(0, (int)c.arts.size() - 1, want)]).toLowerCase() + " recording)" : "");
                l << "  " << juce::MidiMessage::getMidiNoteName(lo, true, true, 4) << "-" << juce::MidiMessage::getMidiNoteName(hi, true, true, 4);
                lines.add(l);
            }
            info = lines.joinIntoString("\n");
        }
        g.drawFittedText(info, s.removeFromTop(c.arts.size() > 1 ? 86 : 150).toNearestInt(), juce::Justification::topLeft, 8);
        g.setFont(station::mono(9.0f)); g.setColour(faint);
        g.drawFittedText(juce::String("Samples: ") + c.credits, s.toNearestInt(), juce::Justification::bottomLeft, 3);
    }
    void tick() override {
        keys.repaint(); artTiles.repaint();
        if (!SharedPack::get().ready(sp.neededMask())) { body.repaint(statusArea); wasLoading = true; }
        else if (wasLoading) { wasLoading = false; body.repaint(statusArea); repaint(); }
        const int a = sp.articulation(), pl = sp.playerIndex();
        if (a != lastArt || pl != lastPlayer) { lastArt = a; lastPlayer = pl; body.repaint(statusArea); }
    }
private:
    SamplerProcessor& sp;
    Tiles playerTiles, artTiles; KeyStrip keys;
    juce::OwnedArray<Dial> dials;
    Segments octave; Switch legato, fold, keyswitch, modwheel;
    juce::Rectangle<int> playersArea, statusArea, artArea, keysArea, controlsArea, octaveArea;
    int lastArt = -1, lastPlayer = -1; bool wasLoading = true;
};

juce::AudioProcessorEditor* SamplerProcessor::createEditor() { return new SamplerEditor(*this); }
} // namespace

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SamplerProcessor(); }
