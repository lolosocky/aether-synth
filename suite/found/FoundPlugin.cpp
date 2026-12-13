// LGN Found: 100 real-world recordings, no instruments: doors, coins, rain, whales, sirens, machines, kitchens.
// Every recording is public domain or CC0 (free for commercial music, no credit needed); the sources are listed in
// "LGN Found Credits.txt" next to the samples. Kit mode puts one sound on every key (sound 1 on note 24);
// Melodic mode plays the chosen sound across the keyboard (note 60 plays it at its own pitch).
#include "../common/Suite.h"
#include <thread>

namespace {
using namespace lgn;
using station::ink; using station::dim; using station::faint; using station::hairline;

const juce::Colour kAccent{ 0xff7fc46a };   // field green
constexpr const char* kPackName = "LGN Found Samples.bin";
constexpr int kSounds = 100;
constexpr int kFirstKey = 24;   // kit mode: sound 1 on MIDI note 24 (C2 in FL Studio's piano roll)
constexpr int kRootKey = 60;    // melodic mode: the sound's own pitch

const char* const kCats[] = { "Foley", "Kitchen", "Nature", "Animals", "City", "Machines", "Human" };
juce::Colour catColour(const juce::String& c) {
    static const juce::Colour cols[] = { juce::Colour(0xffd9a441), juce::Colour(0xffe0703c), juce::Colour(0xff4fae6a), juce::Colour(0xff58a6d6),
                                         juce::Colour(0xffc46ad0), juce::Colour(0xff9aa3ad), juce::Colour(0xffe0607e) };
    for (int i = 0; i < 7; i++) if (c == kCats[i]) return cols[i];
    return faint;
}

// ------------------------------------------------------------------ the sounds
struct Sound {
    juce::String name, cat, credit, license, source;
    bool loop = false;            // a texture: loops while the key is held (its loop is baked seamless)
    int loopStart = 0, loopEnd = 0;
    double sr = 44100;
    std::vector<juce::int16> L, R;   // 16-bit to keep 100 recordings small in memory
    int len = 0;
    size_t offset = 0, size = 0;
    std::vector<float> overview;     // peak per 1/256 of the sound, for drawing
};

juce::Array<juce::File> packDirs() {
    juce::Array<juce::File> d;
    const auto exe = juce::File::getSpecialLocation(juce::File::currentExecutableFile);
    d.add(exe.getParentDirectory().getParentDirectory().getChildFile("Resources"));
#if JUCE_MAC
    for (auto base : { juce::File("/Library/Audio/Plug-Ins"), juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("Library/Audio/Plug-Ins") }) {
        d.add(base.getChildFile("VST3/LGN Found.vst3/Contents/Resources"));
        d.add(base.getChildFile("Components/LGN Found.component/Contents/Resources"));
    }
#elif JUCE_WINDOWS
    d.add(juce::File::getSpecialLocation(juce::File::globalApplicationsDirectory).getChildFile("Common Files/VST3/LGN Found.vst3/Contents/Resources"));
#endif
    d.add(juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("LGN/Found"));
    return d;
}
juce::File findPack() {
    const auto env = juce::SystemStats::getEnvironmentVariable("LGN_FOUND_SAMPLES", {});
    if (env.isNotEmpty() && juce::File(env).existsAsFile()) return juce::File(env);
    for (auto& dir : packDirs()) if (auto f = dir.getChildFile(kPackName); f.existsAsFile()) return f;
    return {};
}

// The pack: "LGNFOUND", u32 version, u32 json length, json, then the Ogg Vorbis files back to back. Decoded once on a
// background thread; every LGN Found in the session shares it. Until it is ready the plugin stays silent.
class Library : private juce::Thread {
public:
    static Library& get() { static Library l; return l; }
    void start() {
        if (started.exchange(true)) return;
        if (juce::SystemStats::getEnvironmentVariable("LGN_FOUND_SYNC", {}).isNotEmpty()) { load(); return; }
        startThread(juce::Thread::Priority::low);
    }
    bool ready() const { return isReady.load(); }
    float progress() const { return prog.load(); }
    juce::String error() const { const juce::SpinLock::ScopedLockType l(lock); return err; }
    const Sound* sound(int i) const { return ready() && juce::isPositiveAndBelow(i, (int)sounds.size()) ? &sounds[(size_t)i] : nullptr; }
    int count() const { return ready() ? (int)sounds.size() : 0; }
    ~Library() override { stopThread(4000); }
private:
    Library() : juce::Thread("LGN Found samples") {}
    void run() override { load(); }
    void fail(const juce::String& e) { const juce::SpinLock::ScopedLockType l(lock); err = e; }
    void load() {
        const auto f = findPack();
        juce::MemoryBlock data;
        if (!f.existsAsFile()) { fail("Samples not found. Reinstall the suite so \"" + juce::String(kPackName) + "\" sits inside the LGN Found plugin."); return; }
        if (!f.loadFileAsData(data) || data.getSize() < 16 || std::memcmp(data.getData(), "LGNFOUND", 8) != 0) { fail("The sample pack is damaged. Reinstall LGN Found."); return; }
        const auto* bytes = static_cast<const uint8_t*>(data.getData());
        const uint32_t jl = (uint32_t)bytes[12] | ((uint32_t)bytes[13] << 8) | ((uint32_t)bytes[14] << 16) | ((uint32_t)bytes[15] << 24);
        if (16 + (size_t)jl > data.getSize()) { fail("The sample pack is damaged. Reinstall LGN Found."); return; }
        const auto doc = juce::JSON::parse(juce::String::fromUTF8(reinterpret_cast<const char*>(bytes + 16), (int)jl));
        auto* list = doc.getProperty("sounds", {}).getArray();
        if (!list) { fail("The sample pack is damaged. Reinstall LGN Found."); return; }
        const size_t base = 16 + (size_t)jl;
        juce::OggVorbisAudioFormat ogg;
        std::vector<Sound> out;
        int done = 0;
        for (auto& v : *list) {
            if (threadShouldExit()) return;
            Sound s;
            s.name = v.getProperty("name", "").toString(); s.cat = v.getProperty("cat", "").toString();
            s.credit = v.getProperty("credit", "").toString(); s.license = v.getProperty("license", "").toString(); s.source = v.getProperty("source", "").toString();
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
                    if (!s.loop || s.loopEnd <= s.loopStart + 64 || s.loopEnd > len) { s.loopStart = 0; s.loopEnd = len; }
                }
            }
            out.push_back(std::move(s));
            prog = (float)++done / (float)juce::jmax(1, list->size());
        }
        sounds = std::move(out);
        isReady = !sounds.empty();
        if (!isReady) fail("The sample pack is empty. Reinstall LGN Found.");
    }
    std::vector<Sound> sounds;
    std::atomic<bool> started{ false }, isReady{ false };
    std::atomic<float> prog{ 0 };
    juce::String err; mutable juce::SpinLock lock;
};

// ------------------------------------------------------------------ playback
struct PlaySettings {
    double pitch = 0;            // semitones (plus the key's offset in melodic mode)
    float start = 0, length = 1; // fractions of the sound
    float attack = 0.002f, release = 0.08f;
    bool reverse = false, gate = false;
    float tone = 0;              // -1 darker (low-pass) .. +1 thinner (high-pass)
    float crush = 0;             // 0..1: sample-rate and bit reduction
};

class Voice {
public:
    bool active = false; int key = -1, sound = -1; uint32_t age = 0; bool held = false;
    void start(const Sound& s, int idx, int k, float vel, double semis, const PlaySettings& ps, double hostSr, uint32_t stamp) {
        snd = &s; sound = idx; key = k; age = stamp; active = true; held = true;
        a0 = juce::jlimit(0, s.len - 1, (int)(ps.start * (float)s.len));
        a1 = juce::jlimit(a0 + 1, s.len, a0 + juce::jmax(16, (int)(ps.length * (float)(s.len - a0))));
        rev = ps.reverse; pos = rev ? (double)a1 - 1 : (double)a0;
        step = std::pow(2.0, semis / 12.0) * s.sr / hostSr;
        gain = 0.5f * std::pow(vel, 1.2f);   // headroom: several keys at once stay under 0 dBFS
        env = 0; envStage = 0;
        attackStep = 1.0f / juce::jmax(1.0f, ps.attack * (float)hostSr);
        relMul = (float)std::pow(0.001, 1.0 / juce::jmax(1.0, (double)ps.release * hostSr));
        fadeLen = juce::jmax(1.0, 0.004 * s.sr);   // 4 ms fade at a hard end
        lpL = lpR = hpL = hpR = 0; holdL = holdR = 0; holdCount = 0;
    }
    void release(const PlaySettings& ps) { held = false; if (snd && (ps.gate || snd->loop) && envStage < 2) envStage = 2; }
    void kill() { active = false; key = -1; }
    void quick() { envStage = 2; relMul = 0.995f; }

    void render(float* L, float* R, int n, const PlaySettings& ps, double hostSr) {
        if (!active || !snd) return;
        const auto& s = *snd;
        const bool looping = s.loop && held;
        // tone: one-pole low-pass (darker) or high-pass (thinner)
        const float fc = ps.tone < 0 ? 18000.0f * std::pow(0.012f, -ps.tone) : 20.0f * std::pow(250.0f, ps.tone);
        const float k = 1.0f - std::exp(-2.0f * juce::MathConstants<float>::pi * juce::jmin(fc, (float)hostSr * 0.45f) / (float)hostSr);
        const int holdN = 1 + (int)(ps.crush * ps.crush * 24.0f);
        const float bits = ps.crush > 0 ? std::pow(2.0f, 16.0f - 12.0f * ps.crush) : 0.0f;
        for (int i = 0; i < n; i++) {
            // envelope
            if (envStage == 0) { env += attackStep; if (env >= 1) { env = 1; envStage = 1; } }
            else if (envStage == 2) { env *= relMul; if (env < 1e-4f) { kill(); return; } }
            // read with cubic interpolation
            const int ip = (int)pos; const float fr = (float)(pos - ip);
            auto at = [&](const std::vector<juce::int16>& d, int j) { return (float)d[(size_t)juce::jlimit(a0, a1 - 1, j)] * (1.0f / 32767.0f); };
            auto cub = [&](const std::vector<juce::int16>& d) {
                const float ym = at(d, ip - 1), y0 = at(d, ip), y1 = at(d, ip + 1), y2 = at(d, ip + 2);
                const float c1 = 0.5f * (y1 - ym), c2 = ym - 2.5f * y0 + 2.0f * y1 - 0.5f * y2, c3 = 0.5f * (y2 - ym) + 1.5f * (y0 - y1);
                return ((c3 * fr + c2) * fr + c1) * fr + y0;
            };
            float l = cub(s.L), r = cub(s.R);
            // a short fade where a one-shot (or a cut length) ends
            const double toEnd = rev ? pos - a0 : (double)a1 - 1 - pos;
            if (!looping && toEnd < fadeLen) { const float f = (float)juce::jmax(0.0, toEnd / fadeLen); l *= f; r *= f; }
            if (ps.crush > 0) {
                if (holdCount-- <= 0) { holdL = std::round(l * bits) / bits; holdR = std::round(r * bits) / bits; holdCount = holdN - 1; }
                l = holdL; r = holdR;
            }
            lpL += k * (l - lpL); lpR += k * (r - lpR);
            if (ps.tone < 0) { l = lpL; r = lpR; } else if (ps.tone > 0) { l -= lpL; r -= lpR; }
            const float g = gain * env;
            L[i] += l * g; R[i] += r * g;
            // advance
            pos += rev ? -step : step;
            if (looping && !rev && pos >= juce::jmin(a1, s.loopEnd)) pos -= (double)(juce::jmin(a1, s.loopEnd) - juce::jmax(a0, s.loopStart));
            else if (looping && rev && pos < juce::jmax(a0, s.loopStart)) pos += (double)(juce::jmin(a1, s.loopEnd) - juce::jmax(a0, s.loopStart));
            if (pos >= a1 - 1 || pos < a0) { kill(); return; }
        }
        juce::ignoreUnused(hpL, hpR);
    }
private:
    const Sound* snd = nullptr;
    double pos = 0, step = 1, fadeLen = 100;
    int a0 = 0, a1 = 1, envStage = 0, holdCount = 0;
    bool rev = false;
    float gain = 1, env = 0, attackStep = 1, relMul = 0.99f;
    float lpL = 0, lpR = 0, hpL = 0, hpR = 0, holdL = 0, holdR = 0;
};

// ------------------------------------------------------------------ processor
class FoundProcessor : public Processor {
public:
    FoundProcessor() : Processor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true), "LGNFound", layout()) {
        setPresets({
            { "Kit", "Every Key a Sound", {} },
            { "Kit", "Lo-Fi Found", { { "crush", 35 }, { "tone", -30 } } },
            { "Kit", "Backwards World", { { "reverse", 1 }, { "attack", 40 } } },
            { "Melodic", "Coin Chimes", { { "mode", 1 }, { "sound", 2 }, { "release", 300 } } },
            { "Melodic", "Glass Keys", { { "mode", 1 }, { "sound", 21 }, { "release", 400 } } },
            { "Melodic", "Anvil Bells", { { "mode", 1 }, { "sound", 86 }, { "pitch", -12 }, { "release", 900 }, { "volume", -6 } } },
            { "Melodic", "Ocean Liner Pad", { { "mode", 1 }, { "sound", 67 }, { "attack", 250 }, { "release", 1500 }, { "gate", 1 }, { "volume", -3 } } },
            { "Melodic", "Sonar Pluck", { { "mode", 1 }, { "sound", 93 }, { "length", 30 }, { "release", 200 }, { "volume", -8 } } },
            { "Melodic", "Kettle Lead", { { "mode", 1 }, { "sound", 28 }, { "start", 30 }, { "gate", 1 }, { "release", 120 } } },
            { "Melodic", "Dusty Rain Bed", { { "mode", 1 }, { "sound", 38 }, { "tone", -45 }, { "crush", 20 }, { "attack", 400 }, { "release", 2000 }, { "volume", 8 } } },
        });
        Library::get().start();
    }
    static param::Layout layout() {
        using namespace param;
        Layout l;
        addChoice(l, "mode", "Mode", { "Kit", "Melodic" }, 0);
        add(l, "sound", "Sound", { 1, (float)kSounds, 1 }, 1, "", 0);
        add(l, "pitch", "Pitch", { -24, 24, 1 }, 0, "st", 0);
        add(l, "fine", "Fine", { -100, 100, 1 }, 0, "ct", 0);
        addPct(l, "start", "Start", 0);
        add(l, "length", "Length", { 1, 100, 0.1f }, 100, "%", 0);
        add(l, "attack", "Attack", skewRange(0, 1000, 60), 1, "ms", 0);
        add(l, "release", "Release", skewRange(5, 5000, 300), 80, "ms", 0);
        add(l, "tone", "Tone", { -100, 100, 1 }, 0, "%", 0);
        addPct(l, "crush", "Crush", 0);
        addBool(l, "reverse", "Reverse", false);
        addBool(l, "gate", "Gate", false);
        add(l, "velsens", "Velocity", { 0, 100, 1 }, 80, "%", 0);
        addDb(l, "volume", "Volume", -24, 12, 0);
        return l;
    }
    bool isBusesLayoutSupported(const BusesLayout& b) const override {
        const auto out = b.getMainOutputChannelSet();
        return b.inputBuses.isEmpty() && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
    }
    bool acceptsMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 5.0; }
    void prepareToPlay(double sr, int block) override { rate = sr; for (auto& v : voices) v.kill(); scratch.resize((size_t)juce::jmax(block, 512) * 2); }
    void reset() override { for (auto& v : voices) v.kill(); }

    PlaySettings settings() const {
        PlaySettings ps;
        ps.start = p("start") / 100.0f; ps.length = p("length") / 100.0f;
        ps.attack = p("attack") / 1000.0f; ps.release = p("release") / 1000.0f;
        ps.reverse = p("reverse") > 0.5f; ps.gate = p("gate") > 0.5f;
        ps.tone = p("tone") / 100.0f; ps.crush = p("crush") / 100.0f;
        return ps;
    }
    void processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) override {
        juce::ScopedNoDenormals nd;
        const int n = buf.getNumSamples();
        buf.clear();
        auto& lib = Library::get();
        const auto ps = settings();
        float* L = buf.getWritePointer(0);
        float* R = buf.getNumChannels() > 1 ? buf.getWritePointer(1) : nullptr;
        if ((int)scratch.size() < n) scratch.resize((size_t)n);
        if (!R) { std::fill(scratch.begin(), scratch.begin() + n, 0.0f); R = scratch.data(); }
        // clicks on the grid
        const int aud = audition.exchange(-1);
        int done = 0;
        auto renderTo = [&](int upTo) { for (auto& v : voices) if (v.active) v.render(L + done, R + done, upTo - done, ps, rate); done = upTo; };
        if (aud >= 0 && lib.ready()) trigger(aud, aud + kFirstKey, 0.85f, 0.0, ps, -2);
        for (const auto m : midi) {
            const auto msg = m.getMessage();
            const int at = juce::jlimit(0, n, m.samplePosition);
            if (at > done) renderTo(at);
            if (msg.isNoteOn() && lib.ready()) {
                const int k = msg.getNoteNumber();
                const float vs = p("velsens") / 100.0f, vel = 1.0f - vs + vs * msg.getFloatVelocity();
                if (p("mode") < 0.5f) { const int s = k - kFirstKey; if (juce::isPositiveAndBelow(s, lib.count())) trigger(s, k, vel, 0.0, ps, k); }
                else { const int s = juce::jlimit(0, lib.count() - 1, (int)p("sound") - 1); trigger(s, k, vel, (double)(k - kRootKey), ps, k); }
            } else if (msg.isNoteOff()) {
                for (auto& v : voices) if (v.active && v.key == msg.getNoteNumber() && v.held) v.release(ps);
            } else if (msg.isAllNotesOff() || msg.isAllSoundOff()) {
                for (auto& v : voices) if (v.active) v.quick();
            }
        }
        if (n > done) renderTo(n);
        if (buf.getNumChannels() == 1) for (int i = 0; i < n; i++) L[i] = 0.5f * (L[i] + scratch[(size_t)i]);
        buf.applyGain(juce::Decibels::decibelsToGain(p("volume")));
        uint64_t lo = 0, hi = 0;
        for (auto& v : voices) if (v.active && v.sound >= 0) { if (v.sound < 64) lo |= 1ull << v.sound; else hi |= 1ull << (v.sound - 64); }
        playingLo.store(lo); playingHi.store(hi);
        meterOutput(buf, n);
    }
    juce::AudioProcessorEditor* createEditor() override;
    // the editor: play a sound from the grid (audio thread picks it up)
    void audit(int sound) { audition.store(sound); }
    std::atomic<uint64_t> playingLo{ 0 }, playingHi{ 0 };
    std::atomic<int> lastSound{ -1 };
private:
    void trigger(int s, int key, float vel, double keySemis, const PlaySettings& ps, int voiceKey) {
        const auto* snd = Library::get().sound(s);
        if (!snd || snd->len < 32) return;
        // a key played again stops its previous sound quickly, as a sampler pad does
        for (auto& v : voices) if (v.active && v.key == voiceKey) v.quick();
        Voice* best = nullptr;
        for (auto& v : voices) if (!v.active) { best = &v; break; }
        if (!best) { best = &voices[0]; for (auto& v : voices) if (v.age < best->age) best = &v; }
        best->start(*snd, s, voiceKey, vel, keySemis + p("pitch") + p("fine") / 100.0, ps, rate, ++stamp);
        lastSound.store(s);
        juce::ignoreUnused(key);
    }
    double rate = 48000;
    std::array<Voice, 24> voices;
    std::vector<float> scratch;
    std::atomic<int> audition{ -1 };
    uint32_t stamp = 0;
};

// ------------------------------------------------------------------ editor
// The 10 x 10 grid of sounds: colour by kind, lit while playing; click to hear and select.
class Grid : public juce::Component {
public:
    explicit Grid(FoundProcessor& p) : proc(p) {}
    std::function<void(int)> onPick;
    int selected = 0; uint64_t lo = 0, hi = 0;
    void paint(juce::Graphics& g) override {
        auto& lib = Library::get();
        const auto r = getLocalBounds().toFloat();
        const float w = r.getWidth() / 10.0f, h = r.getHeight() / 10.0f;
        for (int i = 0; i < kSounds; i++) {
            const auto cell = juce::Rectangle<float>(r.getX() + (i % 10) * w, r.getY() + (i / 10) * h, w, h).reduced(2.5f);
            const auto* s = lib.sound(i);
            const bool on = i < 64 ? (lo >> i & 1) : (hi >> (i - 64) & 1), sel = i == selected;
            const auto c = s ? catColour(s->cat) : faint;
            station::drawPlate(g, cell, 5, 0.6f);
            g.setColour(c.withAlpha(on ? 0.55f : 0.16f)); g.fillRoundedRectangle(cell, 5);
            if (on) station::drawGlow(g, cell, 5, c, 0.8f);
            g.setColour(sel ? kAccent : c.withAlpha(0.6f)); g.drawRoundedRectangle(cell, 5, sel ? 2.0f : 1.0f);
            g.setColour(faint); g.setFont(station::mono(9.5f));
            g.drawText(juce::String(i + 1), cell.reduced(5, 3).removeFromTop(12), juce::Justification::topLeft);
            g.setColour(on || sel ? ink : dim); g.setFont(station::sans(11.0f));
            g.drawFittedText(s ? s->name : juce::String("-"), cell.reduced(4, 2).withTrimmedTop(11).toNearestInt(), juce::Justification::centred, 2, 0.8f);
        }
    }
    void mouseDown(const juce::MouseEvent& e) override {
        const int c = juce::jlimit(0, 9, (int)(e.position.x / (getWidth() / 10.0f))), rr = juce::jlimit(0, 9, (int)(e.position.y / (getHeight() / 10.0f)));
        const int i = rr * 10 + c;
        selected = i; proc.audit(i); if (onPick) onPick(i); repaint();
    }
private:
    FoundProcessor& proc;
};

// The chosen sound: its waveform, the part that plays (start and length), and where it came from.
class SoundView : public juce::Component {
public:
    explicit SoundView(FoundProcessor& p) : proc(p) {}
    int sound = 0;
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        auto& lib = Library::get();
        const auto* s = lib.sound(sound);
        auto head = r.removeFromTop(46);
        if (!s) {
            g.setColour(dim); g.setFont(station::sans(14));
            const auto err = lib.error();
            g.drawFittedText(err.isNotEmpty() ? err : "Loading the sounds... " + juce::String(juce::roundToInt(lib.progress() * 100)) + "%", r.toNearestInt(), juce::Justification::centred, 3);
            return;
        }
        g.setColour(ink); g.setFont(station::sans(20, station::bold));
        g.drawText(juce::String(sound + 1) + "  " + s->name, head.removeFromTop(26), juce::Justification::centredLeft);
        g.setColour(catColour(s->cat)); g.setFont(station::caps(11));
        g.drawText(s->cat + (s->loop ? "  /  texture: loops while held" : "  /  one-shot"), head, juce::Justification::centredLeft);
        auto foot = r.removeFromBottom(36);
        auto wave = r.reduced(0, 6);
        station::drawWell(g, wave, 6);
        const float st = proc.apvts.getRawParameterValue("start")->load() / 100.0f, ln = proc.apvts.getRawParameterValue("length")->load() / 100.0f;
        const float x0 = wave.getX() + wave.getWidth() * st, x1 = x0 + (wave.getRight() - x0) * ln;
        g.setColour(kAccent.withAlpha(0.10f)); g.fillRect(juce::Rectangle<float>(x0, wave.getY(), x1 - x0, wave.getHeight()));
        const auto c = catColour(s->cat);
        juce::Path p; const float mid = wave.getCentreY(), hh = wave.getHeight() * 0.45f;
        for (int i = 0; i < 256; i++) { const float x = wave.getX() + wave.getWidth() * (i + 0.5f) / 256.0f, a = s->overview[(size_t)i]; p.addRectangle(x - 0.8f, mid - a * hh, 1.6f, juce::jmax(1.0f, 2 * a * hh)); }
        g.setColour(c.withAlpha(0.9f)); g.fillPath(p);
        g.setColour(kAccent); g.fillRect(x0 - 1, wave.getY(), 2.0f, wave.getHeight()); g.fillRect(x1 - 1, wave.getY(), 2.0f, wave.getHeight());
        g.setColour(faint); g.setFont(station::sans(11.5f));
        g.drawFittedText(juce::String(s->len / s->sr, 2) + " s  /  " + s->license + "  /  " + s->credit, foot.removeFromTop(18).toNearestInt(), juce::Justification::centredLeft, 1);
        g.drawFittedText(s->source, foot.toNearestInt(), juce::Justification::centredLeft, 1);
    }
private:
    FoundProcessor& proc;
};

class FoundEditor : public Editor {
public:
    explicit FoundEditor(FoundProcessor& p) : Editor(p, "Found", "100 real-world sounds", kAccent, 1240, 800), fp(p), grid(p), view(p),
        mode(p.apvts, "mode", { "Kit", "Melodic" }), soundDial(p.apvts, "sound", "Sound"), pitch(p.apvts, "pitch", "Pitch"), fine(p.apvts, "fine", "Fine"),
        start(p.apvts, "start", "Start"), length(p.apvts, "length", "Length"), attack(p.apvts, "attack", "Attack"), release(p.apvts, "release", "Release"),
        tone(p.apvts, "tone", "Tone"), crush(p.apvts, "crush", "Crush"), vel(p.apvts, "velsens", "Velocity"), volume(p.apvts, "volume", "Volume"),
        reverse(p.apvts, "reverse", "Reverse"), gate(p.apvts, "gate", "Gate") {
        for (juce::Component* c : std::initializer_list<juce::Component*>{ &grid, &view, &mode, &soundDial, &pitch, &fine, &start, &length, &attack, &release, &tone, &crush, &vel, &volume, &reverse, &gate })
            body.addAndMakeVisible(c);
        grid.onPick = [this](int i) {
            view.sound = i; view.repaint();
            if (auto* prm = fp.apvts.getParameter("sound")) { prm->beginChangeGesture(); prm->setValueNotifyingHost(prm->convertTo0to1((float)(i + 1))); prm->endChangeGesture(); }
        };
        const int s = juce::jlimit(0, kSounds - 1, (int)fp.apvts.getRawParameterValue("sound")->load() - 1);
        grid.selected = view.sound = s;
        setReady();
    }
protected:
    void layout(juce::Rectangle<int> r) override {
        auto bottom = r.removeFromBottom(150);
        gridArea = r.removeFromLeft(r.getWidth() * 58 / 100); r.removeFromLeft(10); viewArea = r;
        grid.setBounds(gridArea.reduced(12, 10).withTrimmedTop(station::kModuleTitle - 8));
        view.setBounds(viewArea.reduced(16, 10).withTrimmedTop(station::kModuleTitle - 6));
        knobArea = bottom.withTrimmedTop(10);
        auto a = knobArea.reduced(14, 10).withTrimmedTop(station::kModuleTitle - 10);
        auto left = a.removeFromLeft(180);
        modeLabel = left.removeFromTop(16); mode.setBounds(left.removeFromTop(30)); left.removeFromTop(10);
        auto sw = left.removeFromTop(28); reverse.setBounds(sw.removeFromLeft(98)); gate.setBounds(sw);
        a.removeFromLeft(10);
        const int w = a.getWidth() / 11;
        for (auto* d : { &soundDial, &pitch, &fine, &start, &length, &attack, &release, &tone, &crush, &vel, &volume }) d->setBounds(a.removeFromLeft(w));
    }
    void paintBody(juce::Graphics& g) override {
        module(g, gridArea, "Sounds", "F-01");
        module(g, viewArea, "Selected", "F-02");
        module(g, knobArea, "Play", "F-03");
        station::drawCaps(g, "Mode", modeLabel.toFloat(), juce::Justification::centredLeft, 10.5f, dim);
        g.setColour(faint); g.setFont(station::sans(11.5f));
        const bool melodic = fp.apvts.getRawParameterValue("mode")->load() > 0.5f;
        g.drawFittedText(melodic ? "Melodic: the selected sound on every key, note 60 at its own pitch"
                                 : "Kit: sound 1 on note 24 (C2 in FL), one sound per key up to sound 100",
                         gridArea.withHeight(station::kModuleTitle).reduced(70, 0).translated(0, 2), juce::Justification::centredRight, 1);
    }
    void tick() override {
        const uint64_t lo = fp.playingLo.load(), hi = fp.playingHi.load();
        const int s = juce::jlimit(0, kSounds - 1, (int)fp.apvts.getRawParameterValue("sound")->load() - 1);
        if (s != view.sound && s != grid.selected) { grid.selected = view.sound = s; grid.repaint(); view.repaint(); }
        if (lo != grid.lo || hi != grid.hi) { grid.lo = lo; grid.hi = hi; grid.repaint(); }
        const bool ready = Library::get().ready();
        if (ready != wasReady || !ready) { wasReady = ready; grid.repaint(); view.repaint(); }
        const float st = fp.apvts.getRawParameterValue("start")->load(), ln = fp.apvts.getRawParameterValue("length")->load();
        if (st != lastStart || ln != lastLen) { lastStart = st; lastLen = ln; view.repaint(); }
    }
private:
    FoundProcessor& fp;
    Grid grid; SoundView view;
    Segments mode;
    Dial soundDial, pitch, fine, start, length, attack, release, tone, crush, vel, volume;
    Switch reverse, gate;
    juce::Rectangle<int> gridArea, viewArea, knobArea, modeLabel;
    bool wasReady = false; float lastStart = -1, lastLen = -1;
};

juce::AudioProcessorEditor* FoundProcessor::createEditor() { return new FoundEditor(*this); }
} // namespace

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FoundProcessor(); }
