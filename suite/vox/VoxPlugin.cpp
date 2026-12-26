// LGN Vox: vocal cuts played across the keyboard. Every recording is a real person (singers, hummers, choirs, people
// shouting "yeah"), all CC0 on Freesound; nothing AI-made, no text-to-speech, no vocal synths. The sources are listed in
// "LGN Vox Credits.txt" next to the samples.
// Each cut knows the note it sings, so a key plays it at that pitch. Tape mode transposes like a classic sampler;
// Natural mode moves the pitch with the vowel and timing kept (and lets Formant and Speed move on their own).
#include "../common/Suite.h"
#include "../dsp/Common.h"
#include "../dsp/Delay.h"
#include "../dsp/Mod.h"
#include "../dsp/Reverb.h"
#include "VoxVoice.h"
#include <random>

namespace {
using namespace lgn;
using namespace lgn::vox;
using station::ink; using station::dim; using station::faint; using station::hairline;

const juce::Colour kAccent{ 0xffe8a25a };   // warm amber
constexpr const char* kPackName = "LGN Vox Samples.bin";
constexpr int kMaxSounds = 512;
const char* const kCats[] = { "Notes", "Phrases", "Stacks", "Adlibs", "Hums", "Breaths" };
constexpr int kNumCats = 6;
juce::Colour catColour(const juce::String& c) {
    static const juce::Colour cols[] = { juce::Colour(0xffe8a25a), juce::Colour(0xffd9677a), juce::Colour(0xff8f7ae0),
                                         juce::Colour(0xff5fb7d9), juce::Colour(0xff7fc46a), juce::Colour(0xff9aa3ad) };
    for (int i = 0; i < kNumCats; i++) if (c == kCats[i]) return cols[i];
    return faint;
}
juce::String noteName(double midi) {
    static const char* n[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const int m = (int)std::lround(midi);
    const int cents = (int)std::lround((midi - m) * 100);
    return juce::String(n[((m % 12) + 12) % 12]) + juce::String(m / 12) + (cents != 0 ? (cents > 0 ? " +" : " ") + juce::String(cents) + "c" : juce::String());
}

juce::Array<juce::File> packDirs() {
    juce::Array<juce::File> d;
    const auto exe = juce::File::getSpecialLocation(juce::File::currentExecutableFile);
    d.add(exe.getParentDirectory().getParentDirectory().getChildFile("Resources"));
#if JUCE_MAC
    for (auto base : { juce::File("/Library/Audio/Plug-Ins"), juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("Library/Audio/Plug-Ins") }) {
        d.add(base.getChildFile("VST3/LGN Vox.vst3/Contents/Resources"));
        d.add(base.getChildFile("Components/LGN Vox.component/Contents/Resources"));
    }
#elif JUCE_WINDOWS
    d.add(juce::File::getSpecialLocation(juce::File::globalApplicationsDirectory).getChildFile("Common Files/VST3/LGN Vox.vst3/Contents/Resources"));
#endif
    d.add(juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("LGN/Vox"));
    return d;
}
juce::File findPack() {
    const auto env = juce::SystemStats::getEnvironmentVariable("LGN_VOX_SAMPLES", {});
    if (env.isNotEmpty() && juce::File(env).existsAsFile()) return juce::File(env);
    for (auto& dir : packDirs()) if (auto f = dir.getChildFile(kPackName); f.existsAsFile()) return f;
    return {};
}

// Decoded once on a background thread and shared by every LGN Vox in the session; silent until ready.
class Library : private juce::Thread {
public:
    static Library& get() { static Library l; return l; }
    void start() {
        if (started.exchange(true)) return;
        if (juce::SystemStats::getEnvironmentVariable("LGN_VOX_SYNC", {}).isNotEmpty()) { load(); return; }
        startThread(juce::Thread::Priority::low);
    }
    bool ready() const { return isReady.load(); }
    float progress() const { return prog.load(); }
    juce::String error() const { const juce::SpinLock::ScopedLockType l(lock); return err; }
    const Sound* sound(int i) const { return ready() && juce::isPositiveAndBelow(i, (int)sounds.size()) ? &sounds[(size_t)i] : nullptr; }
    int count() const { return ready() ? (int)sounds.size() : 0; }
    const std::vector<int>& inCat(int c) const { static const std::vector<int> none; return ready() && juce::isPositiveAndBelow(c, kNumCats) ? byCat[(size_t)c] : none; }
    ~Library() override { stopThread(4000); }
private:
    Library() : juce::Thread("LGN Vox samples") {}
    void run() override { load(); }
    void fail(const juce::String& e) { const juce::SpinLock::ScopedLockType l(lock); err = e; }
    void load() {
        const auto f = findPack();
        juce::MemoryBlock data;
        if (!f.existsAsFile()) { fail("Samples not found. Reinstall the suite so \"" + juce::String(kPackName) + "\" sits inside the LGN Vox plugin."); return; }
        if (!f.loadFileAsData(data) || data.getSize() < 16 || std::memcmp(data.getData(), "LGNVOXPK", 8) != 0) { fail("The sample pack is damaged. Reinstall LGN Vox."); return; }
        const auto* bytes = static_cast<const uint8_t*>(data.getData());
        const uint32_t jl = (uint32_t)bytes[12] | ((uint32_t)bytes[13] << 8) | ((uint32_t)bytes[14] << 16) | ((uint32_t)bytes[15] << 24);
        if (16 + (size_t)jl > data.getSize()) { fail("The sample pack is damaged. Reinstall LGN Vox."); return; }
        const auto doc = juce::JSON::parse(juce::String::fromUTF8(reinterpret_cast<const char*>(bytes + 16), (int)jl));
        auto* list = doc.getProperty("sounds", {}).getArray();
        if (!list) { fail("The sample pack is damaged. Reinstall LGN Vox."); return; }
        const size_t base = 16 + (size_t)jl;
        juce::OggVorbisAudioFormat ogg;
        std::vector<Sound> out; out.reserve((size_t)list->size());
        int done = 0;
        for (auto& v : *list) {
            if (threadShouldExit()) return;
            Sound s;
            s.name = v.getProperty("name", "").toString(); s.cat = v.getProperty("cat", "").toString();
            s.credit = v.getProperty("credit", "").toString(); s.license = v.getProperty("license", "").toString(); s.source = v.getProperty("source", "").toString();
            s.root = (double)v.getProperty("root", 60.0); s.pitched = (bool)v.getProperty("pitched", false);
            s.loop = (bool)v.getProperty("loop", false);
            s.loopStart = (int)v.getProperty("loopStart", 0); s.loopEnd = (int)v.getProperty("loopEnd", 0);
            s.offset = base + (size_t)(juce::int64)v.getProperty("offset", 0); s.size = (size_t)(juce::int64)v.getProperty("size", 0);
            if (s.offset + s.size <= data.getSize()) {
                std::unique_ptr<juce::AudioFormatReader> r(ogg.createReaderFor(new juce::MemoryInputStream(bytes + s.offset, s.size, false), true));
                if (r && r->lengthInSamples > 0) {
                    const int len = (int)r->lengthInSamples;
                    juce::AudioBuffer<float> b(2, len); b.clear();
                    r->read(&b, 0, len, 0, true, true);
                    if (r->numChannels < 2) b.copyFrom(1, 0, b, 0, 0, len);
                    s.sr = r->sampleRate; s.len = len;
                    s.L.resize((size_t)len); s.R.resize((size_t)len);
                    for (int i = 0; i < len; i++) {
                        s.L[(size_t)i] = (juce::int16)juce::jlimit(-32767, 32767, juce::roundToInt(b.getSample(0, i) * 32767.0f));
                        s.R[(size_t)i] = (juce::int16)juce::jlimit(-32767, 32767, juce::roundToInt(b.getSample(1, i) * 32767.0f));
                    }
                    s.overview.assign(256, 0.0f);
                    for (int i = 0; i < len; i++) { auto& o = s.overview[(size_t)((juce::int64)i * 256 / len)]; o = juce::jmax(o, std::abs(b.getSample(0, i)), std::abs(b.getSample(1, i))); }
                    if (!s.loop || s.loopEnd <= s.loopStart + 64 || s.loopEnd > len) { s.loop = false; s.loopStart = 0; s.loopEnd = len; }
                    analyse(s);
                }
            }
            out.push_back(std::move(s));
            prog = (float)++done / (float)juce::jmax(1, list->size());
        }
        for (auto& c : byCat) c.clear();
        for (int i = 0; i < (int)out.size(); i++)
            for (int c = 0; c < kNumCats; c++) if (out[(size_t)i].cat == kCats[c]) byCat[(size_t)c].push_back(i);
        sounds = std::move(out);
        isReady = !sounds.empty();
        if (!isReady) fail("The sample pack is empty. Reinstall LGN Vox.");
    }
    std::vector<Sound> sounds;
    std::array<std::vector<int>, kNumCats> byCat;
    std::atomic<bool> started{ false }, isReady{ false };
    std::atomic<float> prog{ 0 };
    juce::String err; mutable juce::SpinLock lock;
};

const char* const kDivNames[] = { "1/16", "1/8T", "1/8", "1/8D", "1/4T", "1/4", "1/4D", "1/2" };
constexpr double kDivBeats[] = { 0.25, 1.0 / 3.0, 0.5, 0.75, 2.0 / 3.0, 1.0, 1.5, 2.0 };

#include "Presets.inc"

// ------------------------------------------------------------------ processor
class VoxProcessor : public Processor {
public:
    VoxProcessor() : Processor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true), "LGNVox", layout()) {
        setPresets(factoryPresets());
        Library::get().start();
    }
    static param::Layout layout() {
        using namespace param;
        Layout l;
        add(l, "sound", "Sound", { 1, (float)kMaxSounds, 1 }, 1, "", 0);
        addChoice(l, "engine", "Engine", { "Tape", "Natural" }, 0);
        add(l, "pitch", "Pitch", { -24, 24, 1 }, 0, "st", 0);
        add(l, "fine", "Fine", { -100, 100, 1 }, 0, "ct", 0);
        add(l, "formant", "Formant", { -12, 12, 0.1f }, 0, "st", 1);
        add(l, "speed", "Speed", { 25, 200, 1 }, 100, "%", 0);
        addBool(l, "keytrack", "Key Track", true);
        addPct(l, "start", "Start", 0);
        add(l, "length", "Length", { 1, 100, 0.1f }, 100, "%", 0);
        addBool(l, "reverse", "Reverse", false);
        addBool(l, "loop", "Loop", true);
        addBool(l, "gate", "Gate", true);
        add(l, "attack", "Attack", skewRange(0, 2000, 80), 3, "ms", 0);
        add(l, "decay", "Decay", skewRange(10, 8000, 600), 800, "ms", 0);
        addPct(l, "sustain", "Sustain", 100);
        add(l, "release", "Release", skewRange(5, 8000, 400), 250, "ms", 0);
        addChoice(l, "voicemode", "Voices", { "Poly", "Mono", "Legato" }, 0);
        add(l, "glide", "Glide", skewRange(0, 2000, 150), 0, "ms", 0);
        add(l, "unison", "Unison", { 1, 4, 1 }, 1, "", 0);
        add(l, "detune", "Detune", { 0, 50, 0.1f }, 12, "ct", 1);
        addPct(l, "spread", "Spread", 60);
        addPct(l, "octdown", "Oct Down", 0);
        addPct(l, "octup", "Oct Up", 0);
        addPct(l, "human", "Humanize", 0);
        add(l, "tone", "Tone", { -100, 100, 1 }, 0, "%", 0);
        addPct(l, "crush", "Crush", 0);
        addChoice(l, "ftype", "Filter", { "Off", "Low", "High", "Band" }, 0);
        addHz(l, "cutoff", "Cutoff", 40, 18000, 18000);
        addPct(l, "reso", "Reso", 15);
        addPct(l, "drive", "Drive", 0);
        addPct(l, "chorus", "Chorus", 0);
        addPct(l, "delay", "Delay", 0);
        addChoice(l, "ddiv", "Delay Time", { kDivNames[0], kDivNames[1], kDivNames[2], kDivNames[3], kDivNames[4], kDivNames[5], kDivNames[6], kDivNames[7] }, 3);
        addPct(l, "dfeed", "Feedback", 35);
        addPct(l, "verb", "Reverb", 0);
        addPct(l, "vsize", "Room", 55);
        add(l, "vdecay", "Decay Time", { 0.3f, 12.0f, 0.1f }, 2.2f, "s", 1);
        add(l, "velsens", "Velocity", { 0, 100, 1 }, 70, "%", 0);
        addDb(l, "volume", "Volume", -24, 12, 0);
        return l;
    }
    bool isBusesLayoutSupported(const BusesLayout& b) const override {
        const auto out = b.getMainOutputChannelSet();
        return b.inputBuses.isEmpty() && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
    }
    bool acceptsMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 8.0; }
    void prepareToPlay(double sr, int block) override {
        rate = sr; for (auto& v : voices) v.kill();
        scratchL.assign((size_t)juce::jmax(block, 512), 0.0f); scratchR.assign((size_t)juce::jmax(block, 512), 0.0f);
        for (auto& f : filt) f.reset();
        { ModParams mp; mp.mix = 0; chorus.set(mp); DelayParams dp; dp.mix = 0; delay.set(dp); VerbParams vp; vp.mix = 0; verb.set(vp); }   // start dry
        chorus.prepare(sr); delay.prepare(sr); verb.prepare(sr); lastVol = -1;
        held.clear(); fCut = -1;
    }
    void reset() override { for (auto& v : voices) v.kill(); held.clear(); for (auto& f : filt) f.reset(); }

    PlaySettings settings() const {
        PlaySettings ps;
        ps.mode = p("engine") > 0.5f ? 1 : 0;
        ps.start = p("start") / 100.0f; ps.length = p("length") / 100.0f;
        ps.attack = p("attack") / 1000.0f; ps.decay = p("decay") / 1000.0f; ps.sustain = p("sustain") / 100.0f; ps.release = p("release") / 1000.0f;
        ps.reverse = p("reverse") > 0.5f; ps.gate = p("gate") > 0.5f; ps.loop = p("loop") > 0.5f;
        ps.formant = p("formant"); ps.speed = p("speed") / 100.0;
        ps.tone = p("tone") / 100.0f; ps.crush = p("crush") / 100.0f;
        return ps;
    }
    void processAudio(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) override {
        juce::ScopedNoDenormals nd;
        const int n = buf.getNumSamples();
        buf.clear();
        auto& lib = Library::get();
        const auto ps = settings();
        float* L = buf.getWritePointer(0);
        float* R = buf.getNumChannels() > 1 ? buf.getWritePointer(1) : nullptr;
        if ((int)scratchR.size() < n) { scratchR.resize((size_t)n); scratchL.resize((size_t)n); }
        if (!R) { std::fill(scratchR.begin(), scratchR.begin() + n, 0.0f); R = scratchR.data(); }
        int done = 0;
        auto renderTo = [&](int upTo) { for (auto& v : voices) if (v.active) v.render(L + done, R + done, upTo - done, ps); done = upTo; };
        const int aud = audition.exchange(-1);
        if (aud >= 0 && lib.ready()) { if (auto* s = lib.sound(aud)) { auditionKey = (int)std::lround(s->root); noteOn(aud, auditionKey, 0.85f, ps); auditionOn = true; auditionLeft = (int)(rate * 1.6); } }
        for (const auto m : midi) {
            const auto msg = m.getMessage();
            const int at = juce::jlimit(0, n, m.samplePosition);
            if (at > done) renderTo(at);
            if (msg.isNoteOn() && lib.ready()) {
                const float vs = p("velsens") / 100.0f, vel = 1.0f - vs + vs * msg.getFloatVelocity();
                const int s = juce::jlimit(0, lib.count() - 1, (int)p("sound") - 1);
                noteOn(s, msg.getNoteNumber(), vel, ps);
            } else if (msg.isNoteOff()) {
                noteOff(msg.getNoteNumber(), ps);
            } else if (msg.isAllNotesOff() || msg.isAllSoundOff()) {
                for (auto& v : voices) if (v.active) v.quick();
                held.clear();
            }
        }
        if (n > done) renderTo(n);
        if (auditionOn) { auditionLeft -= n; if (auditionLeft <= 0) { auditionOn = false; noteOff(auditionKey, ps); } }

        // ---- the strip after the voices: filter, drive, chorus, delay, reverb
        const int ft = (int)p("ftype");
        if (ft > 0) {
            const double cut = p("cutoff"), q = 0.5 + p("reso") / 100.0 * 9.5;
            if (cut != fCut || q != fQ || ft != fType) {
                for (auto& f : filt) f.set(ft == 1 ? Svf::lowpass : ft == 2 ? Svf::highpass : Svf::bandpass, rate, cut, q);
                fCut = cut; fQ = q; fType = ft;
            }
            for (int i = 0; i < n; i++) { L[i] = (float)filt[0].process(L[i]); R[i] = (float)filt[1].process(R[i]); }
        }
        const float drv = p("drive") / 100.0f;
        if (drv > 0.001f) {
            const float g = 1.0f + drv * 9.0f, comp = 1.0f / std::tanh(g * 0.5f) * 0.5f;
            for (int i = 0; i < n; i++) {
                const float a = std::tanh(L[i] * g) * comp, b = std::tanh(R[i] * g) * comp;
                L[i] += (a - L[i]) * drv; R[i] += (b - R[i]) * drv;
            }
        }
        float* ch[2] = { L, R };
        // the effects always run (at zero mix when off) so turning one up never jumps
        {
            const float c = p("chorus") / 100.0f;
            ModParams mp; mp.mode = ModMode::chorus; mp.voices = 3; mp.rateHz = 0.35 + c * 0.6; mp.depth = 0.25 + c * 0.5; mp.delayMs = 14;
            mp.spreadDeg = 120; mp.mix = c * 0.5; chorus.set(mp); chorus.process(ch, 2, n);
        }
        {
            const float d = p("delay") / 100.0f;
            double bpm = 90;
            if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) if (auto b = pos->getBpm()) bpm = *b;
            DelayParams dp; dp.timeMs = 60000.0 / juce::jlimit(30.0, 300.0, bpm) * kDivBeats[juce::jlimit(0, 7, (int)p("ddiv"))];
            dp.feedback = p("dfeed") / 100.0 * 0.92; dp.mix = d * 0.6; dp.lowCutHz = 180; dp.highCutHz = 7000; dp.warmth = 0.3; dp.wow = 0.08; dp.mode = 1;
            delay.set(dp); delay.process(ch, 2, n);
        }
        {
            const float v = p("verb") / 100.0f;
            VerbParams vp; vp.sizePct = p("vsize"); vp.decayS = p("vdecay"); vp.mix = v * 0.7; vp.preMs = 18; vp.dampHz = 7500; vp.lowCutHz = 150;
            verb.set(vp); verb.process(ch, 2, n);
        }
        if (buf.getNumChannels() == 1) for (int i = 0; i < n; i++) L[i] = 0.5f * (L[i] + scratchR[(size_t)i]);
        const float vol = juce::Decibels::decibelsToGain(p("volume"));
        buf.applyGainRamp(0, n, lastVol < 0 ? vol : lastVol, vol); lastVol = vol;
        int playing = -1; for (auto& v : voices) if (v.active) { playing = v.sound; break; }
        nowPlaying.store(playing);
        meterOutput(buf, n);
    }
    juce::AudioProcessorEditor* createEditor() override;
    void audit(int sound) { audition.store(sound); }
    std::atomic<int> nowPlaying{ -1 };
private:
    double semisFor(const Sound& s, int key) const {
        const bool track = p("keytrack") > 0.5f;
        return (track ? (double)key - s.root : 0.0) + p("pitch") + p("fine") / 100.0;
    }
    void noteOn(int s, int key, float vel, const PlaySettings& ps) {
        const auto* snd = Library::get().sound(s);
        if (!snd || snd->len < 64) return;
        const int mode = (int)p("voicemode");
        const float glide = p("glide") / 1000.0f;
        const int prevKey = held.empty() ? -1 : held.back();
        held.erase(std::remove(held.begin(), held.end(), key), held.end()); held.push_back(key);
        if (mode == 2 && prevKey >= 0) {   // legato: the sounding voices slide to the new key
            bool any = false;
            for (auto& v : voices) if (v.active && v.held) { v.retarget(semisFor(*snd, key) + layerOffset(v), glide); v.key = key; any = true; }
            if (any) return;
        }
        if (mode >= 1) for (auto& v : voices) if (v.active) v.quick();
        else for (auto& v : voices) if (v.active && v.key == key) v.quick();
        const double from = (mode >= 1 && prevKey >= 0) ? semisFor(*snd, prevKey) : semisFor(*snd, key);
        const int uni = juce::jlimit(1, 4, (int)p("unison"));
        const float det = p("detune"), spr = p("spread") / 100.0f, hum = p("human") / 100.0f;
        const float od = p("octdown") / 100.0f, ou = p("octup") / 100.0f;
        const float hPitch = hum * 18.0f * (rnd() - 0.5f), hGain = 1.0f - hum * 0.25f * rnd();
        const float uniGain = 1.0f / std::sqrt((float)uni);
        auto spawn = [&](double layerSemis, float layerGain, int u) {
            Voice* best = nullptr;
            for (auto& v : voices) if (!v.active) { best = &v; break; }
            if (!best) { best = &voices[0]; for (auto& v : voices) if (v.age < best->age) best = &v; }
            const float off = uni > 1 ? (float)u / (float)(uni - 1) * 2.0f - 1.0f : 0.0f;
            const double cents = (det * off + hPitch) / 100.0;
            best->pan = off * spr; best->layerGain = layerGain * uniGain * hGain;
            best->start(*snd, s, key, vel, semisFor(*snd, key) + layerSemis + cents, from + layerSemis + cents, mode >= 1 ? glide : 0.0f, ps, rate, ++stamp);
            best->layerSemis = layerSemis + cents;
        };
        for (int u = 0; u < uni; u++) {
            spawn(0, 1.0f, u);
            if (od > 0.001f) spawn(-12, od, u);
            if (ou > 0.001f) spawn(12, ou, u);
        }
    }
    double layerOffset(const Voice& v) const { return v.layerSemis; }
    void noteOff(int key, const PlaySettings& ps) {
        const int mode = (int)p("voicemode");
        held.erase(std::remove(held.begin(), held.end(), key), held.end());
        if (mode == 2 && !held.empty()) {
            // legato: fall back to the key still held
            const auto* snd = Library::get().sound(juce::jlimit(0, juce::jmax(0, Library::get().count() - 1), (int)p("sound") - 1));
            if (snd) { for (auto& v : voices) if (v.active && v.key == key) { v.retarget(semisFor(*snd, held.back()) + v.layerSemis, p("glide") / 1000.0f); v.key = held.back(); } return; }
        }
        for (auto& v : voices) if (v.active && v.key == key && v.held) v.release(ps);
    }
    float rnd() { return dist(rng); }
    double rate = 48000;
    std::array<Voice, 128> voices;
    std::vector<int> held;
    std::vector<float> scratchL, scratchR;
    std::array<Svf, 2> filt; double fCut = -1, fQ = -1; int fType = -1;
    ModDsp chorus; DelayDsp delay; VerbDsp verb;
    std::atomic<int> audition{ -1 };
    bool auditionOn = false; int auditionLeft = 0, auditionKey = 60;
    uint32_t stamp = 0;
    float lastVol = -1;
    std::mt19937 rng{ 0x10c5u }; std::uniform_real_distribution<float> dist{ 0.0f, 1.0f };
};

// ------------------------------------------------------------------ editor
// Browser: a tab per category, the cuts in a scrolling grid (lit while playing). Click to hear and select.
class Browser : public juce::Component {
public:
    explicit Browser(VoxProcessor& p) : proc(p) {}
    std::function<void(int)> onPick;
    int cat = 0, selected = 0, playing = -1, scroll = 0;
    static constexpr int kCols = 4, kRowH = 30, kTabH = 30;
    void paint(juce::Graphics& g) override {
        auto& lib = Library::get();
        auto r = getLocalBounds().toFloat();
        auto tabs = r.removeFromTop((float)kTabH);
        const float tw = tabs.getWidth() / kNumCats;
        for (int c = 0; c < kNumCats; c++) {
            auto t = juce::Rectangle<float>(tabs.getX() + c * tw, tabs.getY(), tw, tabs.getHeight()).reduced(2.0f, 2.0f);
            const auto col = catColour(kCats[c]);
            g.setColour(col.withAlpha(c == cat ? 0.30f : 0.08f)); g.fillRoundedRectangle(t, 5);
            g.setColour(c == cat ? col : col.withAlpha(0.45f)); g.drawRoundedRectangle(t, 5, c == cat ? 1.6f : 1.0f);
            g.setColour(c == cat ? ink : dim); g.setFont(station::caps(10.5f));
            g.drawText(juce::String(kCats[c]) + "  " + juce::String((int)lib.inCat(c).size()), t, juce::Justification::centred);
        }
        r.removeFromTop(6);
        grid = r;
        const auto& list = lib.inCat(cat);
        if (list.empty()) {
            g.setColour(dim); g.setFont(station::sans(14));
            const auto err = lib.error();
            g.drawFittedText(err.isNotEmpty() ? err : "Loading the voices... " + juce::String(juce::roundToInt(lib.progress() * 100)) + "%", r.toNearestInt(), juce::Justification::centred, 3);
            return;
        }
        g.saveState(); g.reduceClipRegion(r.toNearestInt());
        const float cw = r.getWidth() / kCols;
        for (int k = 0; k < (int)list.size(); k++) {
            const int row = k / kCols, col = k % kCols;
            auto cell = juce::Rectangle<float>(r.getX() + col * cw, r.getY() + row * kRowH - scroll, cw, (float)kRowH).reduced(2.0f);
            if (cell.getBottom() < r.getY() || cell.getY() > r.getBottom()) continue;
            const int i = list[(size_t)k];
            const auto* s = lib.sound(i);
            const bool sel = i == selected, on = i == playing;
            const auto c = catColour(kCats[cat]);
            g.setColour(c.withAlpha(on ? 0.5f : sel ? 0.22f : 0.07f)); g.fillRoundedRectangle(cell, 4);
            if (sel) { g.setColour(kAccent); g.drawRoundedRectangle(cell, 4, 1.5f); }
            g.setColour(sel || on ? ink : dim); g.setFont(station::sans(11.5f));
            g.drawFittedText(s ? s->name : "-", cell.reduced(6, 0).toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
            if (s && s->pitched) { g.setColour(faint); g.setFont(station::mono(9.0f)); g.drawText(noteName(s->root).upToFirstOccurrenceOf(" ", false, false), cell.reduced(5, 0), juce::Justification::centredRight); }
        }
        g.restoreState();
        const int rows = ((int)list.size() + kCols - 1) / kCols;
        const float total = (float)rows * kRowH;
        if (total > r.getHeight()) {
            const float h = r.getHeight() * r.getHeight() / total, y = r.getY() + (r.getHeight() - h) * (float)scroll / juce::jmax(1.0f, total - r.getHeight());
            g.setColour(faint.withAlpha(0.6f)); g.fillRoundedRectangle(r.getRight() - 3, y, 3, h, 1.5f);
        }
    }
    void mouseDown(const juce::MouseEvent& e) override {
        auto& lib = Library::get();
        if (e.position.y < kTabH) { cat = juce::jlimit(0, kNumCats - 1, (int)(e.position.x / (getWidth() / (float)kNumCats))); scroll = 0; repaint(); return; }
        const auto& list = lib.inCat(cat);
        if (list.empty() || !grid.contains(e.position)) return;
        const int col = juce::jlimit(0, kCols - 1, (int)((e.position.x - grid.getX()) / (grid.getWidth() / kCols)));
        const int row = (int)((e.position.y - grid.getY() + scroll) / kRowH);
        const int k = row * kCols + col;
        if (!juce::isPositiveAndBelow(k, (int)list.size())) return;
        selected = list[(size_t)k]; proc.audit(selected); if (onPick) onPick(selected); repaint();
    }
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& w) override {
        const auto& list = Library::get().inCat(cat);
        const int rows = ((int)list.size() + kCols - 1) / kCols;
        const int maxScroll = juce::jmax(0, rows * kRowH - (int)grid.getHeight());
        scroll = juce::jlimit(0, maxScroll, scroll - (int)(w.deltaY * 240));
        repaint();
    }
    void showSound(int i) {
        selected = i;
        const auto* s = Library::get().sound(i);
        if (!s) return;
        for (int c = 0; c < kNumCats; c++) if (s->cat == kCats[c] && c != cat) { cat = c; scroll = 0; }
        const auto& list = Library::get().inCat(cat);
        const auto it = std::find(list.begin(), list.end(), i);
        if (it != list.end()) {
            const int row = (int)(it - list.begin()) / kCols, y = row * kRowH;
            if (y < scroll || y + kRowH > scroll + (int)grid.getHeight()) scroll = juce::jmax(0, y - (int)grid.getHeight() / 2);
        }
        repaint();
    }
private:
    VoxProcessor& proc;
    juce::Rectangle<float> grid;
};

// The chosen cut: name, the note it sings, its waveform with start/length and loop, and where it came from.
class CutView : public juce::Component {
public:
    explicit CutView(VoxProcessor& p) : proc(p) {}
    int sound = 0;
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        const auto* s = Library::get().sound(sound);
        auto head = r.removeFromTop(48);
        if (!s) { g.setColour(dim); g.setFont(station::sans(13)); g.drawText("-", head, juce::Justification::centredLeft); return; }
        g.setColour(ink); g.setFont(station::sans(20, station::bold));
        g.drawText(s->name, head.removeFromTop(26), juce::Justification::centredLeft);
        g.setColour(catColour(s->cat)); g.setFont(station::caps(11));
        g.drawText(s->cat + (s->pitched ? "  /  sings " + noteName(s->root) : "  /  unpitched: plays as is on " + noteName(60)) + (s->loop ? "  /  loops while held" : ""),
                   head, juce::Justification::centredLeft);
        auto foot = r.removeFromBottom(34);
        auto wave = r.reduced(0, 6);
        station::drawWell(g, wave, 6);
        const float st = proc.apvts.getRawParameterValue("start")->load() / 100.0f, ln = proc.apvts.getRawParameterValue("length")->load() / 100.0f;
        const float x0 = wave.getX() + wave.getWidth() * st, x1 = x0 + (wave.getRight() - x0) * ln;
        g.setColour(kAccent.withAlpha(0.10f)); g.fillRect(juce::Rectangle<float>(x0, wave.getY(), x1 - x0, wave.getHeight()));
        if (s->loop) {
            const float l0 = wave.getX() + wave.getWidth() * (float)s->loopStart / (float)s->len, l1 = wave.getX() + wave.getWidth() * (float)s->loopEnd / (float)s->len;
            g.setColour(catColour(s->cat).withAlpha(0.10f)); g.fillRect(juce::Rectangle<float>(l0, wave.getY(), l1 - l0, wave.getHeight()));
            g.setColour(catColour(s->cat).withAlpha(0.5f)); g.drawVerticalLine((int)l0, wave.getY(), wave.getBottom()); g.drawVerticalLine((int)l1, wave.getY(), wave.getBottom());
        }
        juce::Path p; const float mid = wave.getCentreY(), hh = wave.getHeight() * 0.45f;
        for (int i = 0; i < 256; i++) { const float x = wave.getX() + wave.getWidth() * (i + 0.5f) / 256.0f, a = s->overview[(size_t)i]; p.addRectangle(x - 0.8f, mid - a * hh, 1.6f, juce::jmax(1.0f, 2 * a * hh)); }
        g.setColour(catColour(s->cat).withAlpha(0.9f)); g.fillPath(p);
        g.setColour(kAccent); g.fillRect(x0 - 1, wave.getY(), 2.0f, wave.getHeight()); g.fillRect(x1 - 1, wave.getY(), 2.0f, wave.getHeight());
        g.setColour(faint); g.setFont(station::sans(11.5f));
        g.drawFittedText(juce::String(s->len / s->sr, 2) + " s  /  " + s->license + "  /  " + s->credit, foot.removeFromTop(17).toNearestInt(), juce::Justification::centredLeft, 1);
        g.drawFittedText(s->source, foot.toNearestInt(), juce::Justification::centredLeft, 1);
    }
private:
    VoxProcessor& proc;
};

class VoxEditor : public Editor {
public:
    explicit VoxEditor(VoxProcessor& p) : Editor(p, "Vox", "real voices, every key", kAccent, 1240, 860), vp(p), browser(p), view(p),
        engine(p.apvts, "engine", { "Tape", "Natural" }), voicemode(p.apvts, "voicemode", { "Poly", "Mono", "Legato" }),
        ftype(p.apvts, "ftype", { "Off", "Low", "High", "Band" }), ddiv(p.apvts, "ddiv", "Delay Time"),
        pitch(p.apvts, "pitch", "Pitch"), fine(p.apvts, "fine", "Fine"), formant(p.apvts, "formant", "Formant"), speed(p.apvts, "speed", "Speed"),
        start(p.apvts, "start", "Start"), length(p.apvts, "length", "Length"),
        attack(p.apvts, "attack", "Attack"), decay(p.apvts, "decay", "Decay"), sustain(p.apvts, "sustain", "Sustain"), release(p.apvts, "release", "Release"),
        glide(p.apvts, "glide", "Glide"), unison(p.apvts, "unison", "Unison"), detune(p.apvts, "detune", "Detune"), spread(p.apvts, "spread", "Spread"),
        octdown(p.apvts, "octdown", "Oct Down"), octup(p.apvts, "octup", "Oct Up"), human(p.apvts, "human", "Humanize"),
        tone(p.apvts, "tone", "Tone"), crush(p.apvts, "crush", "Crush"), cutoff(p.apvts, "cutoff", "Cutoff"), reso(p.apvts, "reso", "Reso"),
        drive(p.apvts, "drive", "Drive"), chorus(p.apvts, "chorus", "Chorus"), delay(p.apvts, "delay", "Delay"), dfeed(p.apvts, "dfeed", "Feedback"),
        verb(p.apvts, "verb", "Reverb"), vsize(p.apvts, "vsize", "Room"), vdecay(p.apvts, "vdecay", "Decay Time"),
        vel(p.apvts, "velsens", "Velocity"), volume(p.apvts, "volume", "Volume"),
        keytrack(p.apvts, "keytrack", "Key Track"), reverse(p.apvts, "reverse", "Reverse"), loop(p.apvts, "loop", "Loop"), gate(p.apvts, "gate", "Gate") {
        for (juce::Component* c : allControls()) body.addAndMakeVisible(c);
        body.addAndMakeVisible(browser); body.addAndMakeVisible(view);
        browser.onPick = [this](int i) {
            view.sound = i; view.repaint();
            if (auto* prm = vp.apvts.getParameter("sound")) { prm->beginChangeGesture(); prm->setValueNotifyingHost(prm->convertTo0to1((float)(i + 1))); prm->endChangeGesture(); }
        };
        const int s = (int)vp.apvts.getRawParameterValue("sound")->load() - 1;
        view.sound = s; browser.selected = s;
        setReady();
    }
protected:
    std::vector<juce::Component*> allControls() {
        return { &engine, &voicemode, &ftype, &ddiv, &pitch, &fine, &formant, &speed, &start, &length, &attack, &decay, &sustain, &release,
                 &glide, &unison, &detune, &spread, &octdown, &octup, &human, &tone, &crush, &cutoff, &reso, &drive, &chorus, &delay, &dfeed,
                 &verb, &vsize, &vdecay, &vel, &volume, &keytrack, &reverse, &loop, &gate };
    }
    void layout(juce::Rectangle<int> r) override {
        auto top = r.removeFromTop(r.getHeight() * 52 / 100);
        browseArea = top.removeFromLeft(top.getWidth() * 55 / 100); top.removeFromLeft(10); cutArea = top;
        browser.setBounds(browseArea.reduced(12, 10).withTrimmedTop(station::kModuleTitle - 8));
        view.setBounds(cutArea.reduced(16, 10).withTrimmedTop(station::kModuleTitle - 6));
        r.removeFromTop(10);
        auto row1 = r.removeFromTop(r.getHeight() / 2); r.removeFromTop(8); auto row2 = r;
        // row 1: Play (engine, pitch...) | Shape (ADSR)
        playArea = row1.removeFromLeft(row1.getWidth() * 56 / 100); row1.removeFromLeft(10); shapeArea = row1;
        // row 2: Voices | Colour | Space
        voiceArea = row2.removeFromLeft(row2.getWidth() * 34 / 100); row2.removeFromLeft(10);
        colourArea = row2.removeFromLeft(row2.getWidth() * 46 / 100); row2.removeFromLeft(10); spaceArea = row2;
        auto inner = [](juce::Rectangle<int> a) { return a.reduced(12, 8).withTrimmedTop(station::kModuleTitle - 10); };
        {
            auto a = inner(playArea);
            auto left = a.removeFromLeft(150);
            engineLabel = left.removeFromTop(14); engine.setBounds(left.removeFromTop(28)); left.removeFromTop(6);
            auto sw = left.removeFromTop(24); keytrack.setBounds(sw);
            left.removeFromTop(4); auto sw2 = left.removeFromTop(24); reverse.setBounds(sw2.removeFromLeft(75)); loop.setBounds(sw2);
            a.removeFromLeft(6);
            const int w = a.getWidth() / 6;
            for (auto* d : { &pitch, &fine, &formant, &speed, &start, &length }) d->setBounds(a.removeFromLeft(w));
        }
        {
            auto a = inner(shapeArea);
            auto left = a.removeFromLeft(80); left.removeFromTop(20); gate.setBounds(left.removeFromTop(26));
            const int w = a.getWidth() / 5;
            for (auto* d : { &attack, &decay, &sustain, &release, &vel }) d->setBounds(a.removeFromLeft(w));
        }
        {
            auto a = inner(voiceArea);
            auto left = a.removeFromLeft(130);
            voiceLabel = left.removeFromTop(14); voicemode.setBounds(left.removeFromTop(28));
            const int w = a.getWidth() / 3;
            auto top2 = a.removeFromTop(a.getHeight() / 2);
            for (auto* d : { &glide, &unison, &detune }) d->setBounds(top2.removeFromLeft(w));
            for (auto* d : { &spread, &octdown, &octup }) d->setBounds(a.removeFromLeft(w));
            left.removeFromTop(10); human.setBounds(left.removeFromTop(juce::jmin(left.getHeight(), 90)));
        }
        {
            auto a = inner(colourArea);
            auto left = a.removeFromLeft(150);
            filterLabel = left.removeFromTop(14); ftype.setBounds(left.removeFromTop(28));
            const int w = a.getWidth() / 3;
            auto top2 = a.removeFromTop(a.getHeight() / 2);
            for (auto* d : { &cutoff, &reso, &drive }) d->setBounds(top2.removeFromLeft(w));
            for (auto* d : { &tone, &crush, &chorus }) d->setBounds(a.removeFromLeft(w));
        }
        {
            auto a = inner(spaceArea);
            auto topRow = a.removeFromTop(a.getHeight() / 2);
            const int w = topRow.getWidth() / 4;
            ddiv.setBounds(topRow.removeFromLeft(w).reduced(2, 10));
            for (auto* d : { &delay, &dfeed, &volume }) d->setBounds(topRow.removeFromLeft(w));
            const int w2 = a.getWidth() / 3;
            for (auto* d : { &verb, &vsize, &vdecay }) d->setBounds(a.removeFromLeft(w2));
        }
    }
    void paintBody(juce::Graphics& g) override {
        module(g, browseArea, "Voices", "V-01");
        module(g, cutArea, "Selected", "V-02");
        module(g, playArea, "Play", "V-03");
        module(g, shapeArea, "Shape", "V-04");
        module(g, voiceArea, "Stack", "V-05");
        module(g, colourArea, "Colour", "V-06");
        module(g, spaceArea, "Space", "V-07");
        station::drawCaps(g, "Engine", engineLabel.toFloat(), juce::Justification::centredLeft, 10.0f, dim);
        station::drawCaps(g, "Voices", voiceLabel.toFloat(), juce::Justification::centredLeft, 10.0f, dim);
        station::drawCaps(g, "Filter", filterLabel.toFloat(), juce::Justification::centredLeft, 10.0f, dim);
        g.setColour(faint); g.setFont(station::sans(11.0f));
        const bool nat = vp.apvts.getRawParameterValue("engine")->load() > 0.5f;
        g.drawFittedText(nat ? "Natural: pitch moves, the vowel and timing stay. Formant and Speed are free."
                             : "Tape: classic sampler. Every key plays the cut at its own note.",
                         playArea.withHeight(station::kModuleTitle).reduced(80, 0).translated(0, 2), juce::Justification::centredRight, 1);
    }
    void tick() override {
        const int s = (int)vp.apvts.getRawParameterValue("sound")->load() - 1;
        if (s != view.sound) { view.sound = s; browser.showSound(s); view.repaint(); }
        const int pl = vp.nowPlaying.load();
        if (pl != browser.playing) { browser.playing = pl; browser.repaint(); }
        const bool ready = Library::get().ready();
        if (ready != wasReady || !ready) { wasReady = ready; if (ready) browser.showSound(s); browser.repaint(); view.repaint(); }
        const float st = vp.apvts.getRawParameterValue("start")->load(), ln = vp.apvts.getRawParameterValue("length")->load();
        if (st != lastStart || ln != lastLen) { lastStart = st; lastLen = ln; view.repaint(); }
        const bool nat = vp.apvts.getRawParameterValue("engine")->load() > 0.5f;
        formant.setAlpha(nat ? 1.0f : 0.35f); speed.setAlpha(nat ? 1.0f : 0.35f);
        if (nat != lastNat) { lastNat = nat; repaint(); }
    }
private:
    VoxProcessor& vp;
    Browser browser; CutView view;
    Segments engine, voicemode, ftype;
    Choice ddiv;
    Dial pitch, fine, formant, speed, start, length, attack, decay, sustain, release, glide, unison, detune, spread, octdown, octup, human,
         tone, crush, cutoff, reso, drive, chorus, delay, dfeed, verb, vsize, vdecay, vel, volume;
    Switch keytrack, reverse, loop, gate;
    juce::Rectangle<int> browseArea, cutArea, playArea, shapeArea, voiceArea, colourArea, spaceArea, engineLabel, voiceLabel, filterLabel;
    bool wasReady = false, lastNat = false; float lastStart = -1, lastLen = -1;
};

juce::AudioProcessorEditor* VoxProcessor::createEditor() { return new VoxEditor(*this); }
} // namespace

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VoxProcessor(); }
