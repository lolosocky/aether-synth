// LGN Gagaku: Japanese court-music instruments played on a photoreal 3D stage. First instrument: the shō.
//
// Sound: every note plays its own recording, loaded from a folder on the computer (Music/LGN Gagaku/<instrument>):
// an SFZ or Decent Sampler (.dspreset) instrument, or plain audio files named by note ("A4.wav", "sho_C#6_rr2.wav").
// A recording plays only notes within two semitones of its own pitch; anything further is played by the
// modeled reed in dsp/Gagaku.h until a recording for it is added.
//
// Play: keys play single pipes (the shō has 15 pitches, a key between two plays the nearer), notes 36-46 (the MPK
// mini's pads in bank A, plus three more) play the 11 aitake chords, the mod wheel is breath pressure. Each time
// the shō is lifted the breath turns (blown, then drawn), and the reeds sound slightly different each way.
#include "../common/Suite.h"
#include "../dsp/GagakuFlute.h"
#include "../dsp/GagakuPluck.h"
#include "../dsp/GagakuDrum.h"
#include "GagakuData.h"

namespace {
using namespace lgn;

const juce::Colour kInk{ 0xfff0e2c4 }, kGold{ 0xffe7c98a }, kDim{ 0xffb39d76 }, kFaint{ 0xff8f7a58 }, kLine{ 0xff5a4126 };
const juce::Colour kLac{ 0xff7a1f16 }, kLacHi{ 0xffa8352a }, kOrange{ 0xffff8c28 }, kAmber{ 0xffc9852f };
constexpr int kW = 1200, kH = 750;          // design size; the scene art is 2x this
constexpr int kChordNote = 36;              // notes 36..46 play the aitake
constexpr int kKeyLo = 65, kKeyHi = 95;     // on-screen keyboard: F4..B6

juce::Font serif(float h, bool bold = false) { return juce::Font(juce::FontOptions("Georgia", h, bold ? juce::Font::bold : juce::Font::plain)); }
juce::Font sans(float h, bool bold = false) { return juce::Font(juce::FontOptions(h, bold ? juce::Font::bold : juce::Font::plain)); }
juce::String utf(const char* s) { return juce::String::fromUTF8(s); }
juce::String noteName(int m) { static const char* n[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; return juce::String(n[m % 12]) + juce::String(m / 12 - 1); }

// ------------------------------------------------------------------ where recordings live
juce::File samplesRoot() {
    const auto env = juce::SystemStats::getEnvironmentVariable("LGN_GAGAKU_SAMPLES", {});
    if (env.isNotEmpty()) return juce::File(env);
    return juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("LGN Gagaku");
}
juce::File shoDir() { return samplesRoot().getChildFile("Sho"); }

void writeReadme(const juce::File& dir) {
    dir.createDirectory();
    auto f = dir.getChildFile("PUT SHO RECORDINGS HERE.txt");
    if (f.existsAsFile()) return;
    f.replaceWithText(
        "LGN Gagaku plays the recordings in this folder, one recording per note.\n\n"
        "Any of these works:\n"
        "  - an SFZ instrument (.sfz file plus its samples)\n"
        "  - a Decent Sampler instrument (.dspreset file plus its samples)\n"
        "  - audio files named by their note: A4.wav, C#6.wav, sho_E5_rr2.wav ...\n"
        "      _rr2 / _take2   another take of the same note (they rotate)\n"
        "      _v1, _v2        velocity layers, soft to loud\n"
        "      _in / _out      the in-breath or out-breath version (the shō turns its breath between chords)\n\n"
        "A recording plays notes up to 2 semitones from its own pitch. Notes with no recording that close are played\n"
        "by the built-in modeled reed until you add one. After adding files, press Reload in the plugin.\n"
        "The shō's pipes: A4 B4 C#5 D5 E5 F#5 G5 G#5 A5 B5 C6 C#6 D6 E6 F#6 (gagaku pitch, A = 430 Hz).\n");
}

// ------------------------------------------------------------------ loading recordings
class Loader {
public:
    Loader() { fm.registerBasicFormats(); }
    std::shared_ptr<gk::Bank> load(const juce::File& dir) {
        auto bank = std::make_shared<gk::Bank>();
        if (!dir.isDirectory()) { bank->name = "none"; return bank; }
        auto sfz = dir.findChildFiles(juce::File::findFiles, true, "*.sfz");
        auto ds = dir.findChildFiles(juce::File::findFiles, true, "*.dspreset");
        if (!sfz.isEmpty()) { sfz.sort(); parseSfz(sfz[0], *bank); bank->name = sfz[0].getFileName().toStdString(); }
        else if (!ds.isEmpty()) { ds.sort(); parseDs(ds[0], *bank); bank->name = ds[0].getFileName().toStdString(); }
        else { scanFiles(dir, *bank); bank->name = "files"; }
        bank->finish();
        return bank;
    }
private:
    juce::AudioFormatManager fm;
    static constexpr double kMaxSeconds = 40;

    bool read(const juce::File& f, gk::Zone& z) {
        std::unique_ptr<juce::AudioFormatReader> r(fm.createReaderFor(f));
        if (!r || r->lengthInSamples <= 0) return false;
        const auto len = (int)std::min<juce::int64>(r->lengthInSamples, (juce::int64)(kMaxSeconds * r->sampleRate));
        juce::AudioBuffer<float> b((int)juce::jmin(2u, r->numChannels), len);
        r->read(&b, 0, len, 0, true, b.getNumChannels() > 1);
        z.rate = r->sampleRate;
        z.l.assign(b.getReadPointer(0), b.getReadPointer(0) + len);
        if (b.getNumChannels() > 1) z.r.assign(b.getReadPointer(1), b.getReadPointer(1) + len);
        for (int i = 0; i < 3; i++) { z.l.push_back(0); if (!z.r.empty()) z.r.push_back(0); }
        return true;
    }
    static int key(const juce::String& v) {
        const auto t = v.trim();
        if (t.containsOnly("0123456789-")) return t.getIntValue();
        return gk::noteFromName(t.toStdString());
    }

    void scanFiles(const juce::File& dir, gk::Bank& bank) {
        auto files = dir.findChildFiles(juce::File::findFiles, true, fm.getWildcardForAllFormats());
        files.sort();
        for (auto& f : files) {
            const auto stem = f.getFileNameWithoutExtension().toStdString();
            const int n = gk::noteFromName(stem);
            if (n < 0) continue;
            gk::Zone z;
            if (!read(f, z)) continue;
            z.root = n;
            z.rr = gk::tagNumber(stem, "rr"); if (z.rr == 0) z.rr = gk::tagNumber(stem, "take");
            z.breath = gk::breathTag(stem);
            bank.zones.push_back(std::move(z));
            const int layer = juce::jmax(gk::tagNumber(stem, "v"), gk::tagNumber(stem, "vel"));
            bank.zones.back().loVel = layer;   // resolved below
        }
        // velocity layers: _v1.._vN split 1..127 evenly among the layers present for each note
        std::map<int, std::vector<int>> layers;
        for (auto& z : bank.zones) layers[z.root].push_back(z.loVel);
        for (auto& z : bank.zones) {
            auto ls = layers[z.root]; std::sort(ls.begin(), ls.end()); ls.erase(std::unique(ls.begin(), ls.end()), ls.end());
            const int count = (int)ls.size(), at = (int)(std::find(ls.begin(), ls.end(), z.loVel) - ls.begin());
            z.loVel = count > 1 ? 1 + 127 * at / count : 0;
            z.hiVel = count > 1 ? 127 * (at + 1) / count : 127;
        }
    }

    // SFZ: the opcodes that matter for a melodic instrument, with <global>/<group>/<region> inheritance.
    void parseSfz(const juce::File& file, gk::Bank& bank) {
        auto text = file.loadFileAsString();
        juce::String clean;
        for (auto& line : juce::StringArray::fromLines(text)) { const int c = line.indexOf("//"); clean << (c >= 0 ? line.substring(0, c) : line) << "\n"; }
        juce::StringPairArray global, group, region, control;
        juce::String header;
        auto flush = [&] {
            if (header != "region") return;
            juce::StringPairArray o = global; o.addArray(group); o.addArray(region);
            auto sample = o["sample"].replaceCharacter('\\', '/');
            if (sample.isEmpty()) return;
            auto f = file.getParentDirectory().getChildFile(control["default_path"].replaceCharacter('\\', '/') + sample);
            gk::Zone z;
            if (!read(f, z)) return;
            const int k = o["key"].isNotEmpty() ? key(o["key"]) : -1;
            z.root = o["pitch_keycenter"].isNotEmpty() ? key(o["pitch_keycenter"]) : (k >= 0 ? k : gk::noteFromName(sample.toStdString()));
            if (z.root < 0) return;
            z.lo = o["lokey"].isNotEmpty() ? key(o["lokey"]) : k;
            z.hi = o["hikey"].isNotEmpty() ? key(o["hikey"]) : k;
            if (o["lovel"].isNotEmpty()) z.loVel = o["lovel"].getIntValue();
            if (o["hivel"].isNotEmpty()) z.hiVel = o["hivel"].getIntValue();
            if (o["seq_position"].isNotEmpty()) z.rr = o["seq_position"].getIntValue();
            z.tuneCents = o["tune"].getDoubleValue() + 100.0 * o["transpose"].getDoubleValue();
            z.gain = juce::Decibels::decibelsToGain(o["volume"].getFloatValue());
            if (o["loop_mode"].startsWith("loop_") && o["loop_end"].isNotEmpty()) { z.loopStart = o["loop_start"].getLargeIntValue(); z.loopEnd = o["loop_end"].getLargeIntValue(); }
            z.breath = gk::breathTag(sample.toStdString());
            bank.zones.push_back(std::move(z));
        };
        int i = 0; const int n = clean.length();
        while (i < n) {
            while (i < n && juce::CharacterFunctions::isWhitespace(clean[i])) i++;
            if (i >= n) break;
            if (clean[i] == '<') {
                const int e = clean.indexOfChar(i, '>'); if (e < 0) break;
                flush();
                header = clean.substring(i + 1, e).trim();
                if (header == "global") { global.clear(); group.clear(); }
                if (header == "group" || header == "master") group.clear();
                region.clear();
                i = e + 1; continue;
            }
            // opcode=value; a value runs to the next opcode or header (sample paths may hold spaces)
            const int eq = clean.indexOfChar(i, '='); if (eq < 0) break;
            const auto name = clean.substring(i, eq).trim();
            int j = eq + 1, end = n;
            for (int k2 = j; k2 < n; k2++) {
                if (clean[k2] == '<' || clean[k2] == '\n') { end = k2; break; }
                if (juce::CharacterFunctions::isWhitespace(clean[k2])) {
                    int a = k2; while (a < n && juce::CharacterFunctions::isWhitespace(clean[a]) && clean[a] != '\n') a++;
                    int b = a; while (b < n && (juce::CharacterFunctions::isLetterOrDigit(clean[b]) || clean[b] == '_')) b++;
                    if (b < n && clean[b] == '=' && b > a) { end = k2; break; }
                }
            }
            const auto value = clean.substring(j, end).trim();
            auto& target = header == "region" ? region : header == "group" || header == "master" ? group : header == "control" ? control : global;
            target.set(name, value);
            i = end;
        }
        flush();
    }

    // Decent Sampler: <groups><group ...><sample path rootNote loNote hiNote .../></group></groups>
    void parseDs(const juce::File& file, gk::Bank& bank) {
        auto xml = juce::parseXML(file);
        if (!xml) return;
        auto groups = xml->getChildByName("groups");
        if (!groups) return;
        for (auto* g : groups->getChildWithTagNameIterator("group"))
            for (auto* s : g->getChildWithTagNameIterator("sample")) {
                auto attr = [&](const char* a) { return s->hasAttribute(a) ? s->getStringAttribute(a) : g->hasAttribute(a) ? g->getStringAttribute(a) : groups->getStringAttribute(a); };
                auto path = attr("path").replaceCharacter('\\', '/');
                if (path.isEmpty()) continue;
                gk::Zone z;
                if (!read(file.getParentDirectory().getChildFile(path), z)) continue;
                z.root = attr("rootNote").isNotEmpty() ? key(attr("rootNote")) : gk::noteFromName(path.toStdString());
                if (z.root < 0) continue;
                if (attr("loNote").isNotEmpty()) z.lo = key(attr("loNote"));
                if (attr("hiNote").isNotEmpty()) z.hi = key(attr("hiNote"));
                if (attr("loVel").isNotEmpty()) z.loVel = attr("loVel").getIntValue();
                if (attr("hiVel").isNotEmpty()) z.hiVel = attr("hiVel").getIntValue();
                if (attr("seqPosition").isNotEmpty()) z.rr = attr("seqPosition").getIntValue();
                z.tuneCents = attr("tuning").getDoubleValue() * 100.0;
                auto vol = attr("volume");
                z.gain = vol.endsWithIgnoreCase("dB") ? juce::Decibels::decibelsToGain(vol.dropLastCharacters(2).getFloatValue()) : vol.isNotEmpty() ? vol.getFloatValue() : 1.0f;
                if (attr("loopEnabled") == "true" && attr("loopEnd").isNotEmpty()) { z.loopStart = attr("loopStart").getLargeIntValue(); z.loopEnd = attr("loopEnd").getLargeIntValue(); }
                z.breath = gk::breathTag(path.toStdString());
                bank.zones.push_back(std::move(z));
            }
    }
};

// ------------------------------------------------------------------ processor
std::vector<Processor::Preset> factoryPresets() {
    return {
        { "Hall", "Imperial Court Hall", { { "hall", 38 }, { "distance", 35 }, { "air", 30 }, { "buzz", 55 } } },
        { "Hall", "Distant Shrine", { { "hall", 62 }, { "distance", 78 }, { "air", 22 }, { "buzz", 45 }, { "speak", 90 }, { "roll", 80 } } },
        { "Close", "Close and Dry", { { "hall", 8 }, { "distance", 5 }, { "air", 42 }, { "buzz", 60 } } },
        { "Close", "Tight Chords (no roll)", { { "hall", 20 }, { "distance", 20 }, { "roll", 0 }, { "speak", 30 } } },
        { "Close", "Breath Forward", { { "hall", 20 }, { "distance", 15 }, { "air", 75 }, { "buzz", 50 }, { "speak", 70 } } },
        { "Colour", "Bright Reeds", { { "hall", 30 }, { "distance", 25 }, { "air", 25 }, { "buzz", 85 }, { "speak", 28 }, { "roll", 35 } } },
        { "Colour", "Soft Glow", { { "hall", 45 }, { "distance", 50 }, { "air", 18 }, { "buzz", 25 }, { "speak", 120 }, { "roll", 90 } } },
        { "Tuning", "Concert Pitch 440", { { "tune", 440 }, { "pure", 0 } } },
        { "Tuning", "Equal Temperament 430", { { "tune", 430 }, { "pure", 0 } } },
    };
}

class GagakuProcessor : public Processor {
public:
    GagakuProcessor() : Processor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true), "LGNGagaku", layout()) {
        setPresets(factoryPresets());
        reload();
    }
    static param::Layout layout() {
        using namespace param;
        Layout l;
        addPct(l, "air", "Air", 30);
        addPct(l, "buzz", "Reed Buzz", 55);
        add(l, "speak", "Speak", skewRange(10, 600, 80), 45, "ms", 0);
        addPct(l, "roll", "Chord Roll", 60);
        addPct(l, "hall", "Temple Hall", 38);
        addPct(l, "distance", "Distance", 35);
        add(l, "tune", "Tuning", { 415, 445, 0.1f }, 430, "Hz", 1);
        addDb(l, "level", "Level", -24, 6, 0);
        addBool(l, "turn", "Turn Breath", true);
        addBool(l, "pure", "Pure Sho Tuning", true);
        addChoice(l, "inst", "Instrument", { "Sho", "Ryuteki", "Komabue", "Hichiriki", "Shakuhachi", "Koto", "Gakuso", "Biwa", "Shamisen", "Court Drums", "Taiko", "Temple" }, 0);
        // the flutes
        add(l, "fswell", "Flute Swell", skewRange(10, 800, 160), 180, "ms", 0);
        add(l, "glide", "Flute Slide", skewRange(10, 600, 120), 120, "ms", 0);
        add(l, "wander", "Pitch Wander", { 0, 200, 1 }, 100, "%", 0);
        addPct(l, "vib", "Vibrato", 0);
        add(l, "embai", "Hichiriki Embai", { 0, 400, 1 }, 220, "cents", 0);
        // the plucked strings
        addPct(l, "ring", "String Ring", 75);
        add(l, "ptone", "Pluck Tone", { -6, 6, 0.1f }, 0, "dB/oct", 1);
        addPct(l, "click", "Pick Click", 100);
        // the drums
        add(l, "dtone", "Drum Tone", { -6, 6, 0.1f }, 0, "dB/oct", 1);
        add(l, "rollspd", "Roll Speed", { 50, 200, 1 }, 100, "%", 0);
        return l;
    }
    bool acceptsMidi() const override { return true; }
    bool isBusesLayoutSupported(const BusesLayout& b) const override {
        const auto out = b.getMainOutputChannelSet();
        return b.inputBuses.isEmpty() && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
    }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4; }

    void prepareToPlay(double sr, int block) override {
        rate = sr;
        sho.prepare(sr);
        ryu.prepare(sr, gk::ryuteki()); kom.prepare(sr, gk::komabue()); hich.prepare(sr, gk::hichiriki()); shaku.prepare(sr, gk::shakuhachi()); koto.prepare(sr, gk::koto()); gaku.prepare(sr, gk::gakuso()); biwa.prepare(sr, gk::biwa()); sham.prepare(sr, gk::shamisen()); court.prepare(sr, gk::courtKit()); taiko.prepare(sr, gk::taikoKit()); temple.prepare(sr, gk::templeKit());
        juce::dsp::ProcessSpec spec{ sr, (juce::uint32)juce::jmax(1, block), 2 };
        verb.prepare(spec); verb.reset();
        wet.setSize(2, juce::jmax(1024, block * 2)); hpState.fill(0.0f);
        lpL = lpR = 0;
        keyPipe.fill(-1); pipeKeys.fill(0);
    }

    void processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) override {
        juce::ScopedNoDenormals nd;
        const int n = buf.getNumSamples();
        buf.clear();
        {   // pick up newly loaded recordings: stop everything (voices point into the old bank), then switch
            const juce::SpinLock::ScopedTryLockType lock(bankLock);
            if (lock.isLocked() && pending) { sho.prepare(rate); keyPipe.fill(-1); pipeKeys.fill(0); sho.bank = std::move(pending); pending.reset(); }
        }
        sho.set.air = p("air") / 100.0f;
        sho.set.buzz = p("buzz") / 100.0f;
        sho.set.attack = p("speak") / 1000.0f;
        sho.set.roll = p("roll") / 100.0f;
        sho.set.pythagorean = p("pure") > 0.5f;
        sho.set.tune = p("tune");
        sho.flipBreath = p("turn") > 0.5f;
        const int inst = juce::jlimit(0, 11, (int)p("inst"));
        for (auto* d : { &court, &taiko, &temple }) { d->set.bright = p("dtone"); d->set.rollSpeed = p("rollspd") / 100.0f; }
        for (auto* k : { &koto, &gaku, &biwa, &sham }) { k->set.tune = p("tune"); k->set.ring = p("ring") / 100.0f; k->set.bright = p("ptone"); k->set.click = p("click") / 100.0f; }
        if (inst != instNow) { sho.allOff(); ryu.allOff(); kom.allOff(); hich.allOff(); shaku.allOff(); koto.allOff(); gaku.allOff(); biwa.allOff(); sham.allOff(); court.allOff(); taiko.allOff(); temple.allOff(); koto.set.bend = gaku.set.bend = biwa.set.bend = sham.set.bend = 0; keyPipe.fill(-1); pipeKeys.fill(0); instNow = inst; instShown.store(inst); }
        hich.set.scoop = p("embai");
        for (auto* f : { &ryu, &kom, &hich, &shaku }) {
            f->set.tune = p("tune");
            f->set.air = p("air") / 100.0f * (0.5f / 0.3f);     // the default 30% is the measured breath
            f->set.attack = p("fswell") / 1000.0f;
            f->set.glide = p("glide") / 1000.0f;
            f->set.wander = p("wander") / 100.0f;
            f->set.vibrato = p("vib") / 100.0f;
        }
        // on-screen presses
        UiEvent e;
        while (uiQueue.pop(e)) {
            if (e.kind == 0) e.on ? sho.pipeOn(e.index, 0.8f) : sho.pipeOff(e.index);
            else if (e.kind == 1) e.on ? sho.chordOn(e.index, 0.8f) : sho.chordOff(e.index);
            else if (auto* dr = drums()) e.on ? dr->noteOn(e.index, 0.8f) : dr->noteOff(e.index);
            else if (auto* pk = plucker()) e.on ? pk->noteOn(e.index, 0.75f) : pk->noteOff(e.index);
            else if (auto* f = flute()) e.on ? f->noteOn(e.index, 0.8f) : f->noteOff(e.index);
        }
        auto* L = buf.getWritePointer(0); auto* R = buf.getNumChannels() > 1 ? buf.getWritePointer(1) : nullptr;
        int done = 0;
        for (const auto m : midi) {
            const int at = juce::jlimit(0, n, m.samplePosition);
            if (at > done) { render(L, R, done, at - done); done = at; }
            handle(m.getMessage());
        }
        if (n > done) render(L, R, done, n - done);
        midi.clear();
        post(buf, n);
        meterOutput(buf, n);
        breathNow.store(sho.breathNow());
        pressureNow.store(sho.set.pressure);
    }
    // the flute that's playing, or nullptr when the shō is
    gk::Flute* flute() { return instNow == 1 ? &ryu : instNow == 2 ? &kom : instNow == 3 ? &hich : instNow == 4 ? &shaku : nullptr; }

    juce::AudioProcessorEditor* createEditor() override;

    // UI -> audio: pipe or chord presses from the screen
    void press(int kind, int index, bool on) { uiQueue.push({ kind, index, on }); }

    // Reads the recordings folder again (message thread).
    void reload() {
        auto b = loader.load(shoDir());
        int covered = 0;
        for (auto& pp : gk::pipes()) if (pp.midi >= 0 && b->covers(pp.midi)) covered++;
        sampledPipes = covered; zoneCount = (int)b->zones.size();
        keep.push_back(b); if (keep.size() > 3) keep.erase(keep.begin());   // the audio thread may still hold the previous one
        const juce::SpinLock::ScopedLockType lock(bankLock);
        pending = b;
        shown = b;
    }
    std::shared_ptr<gk::Bank> shownBank() const { return shown; }
    int sampledPipes = 0, zoneCount = 0;

    gk::Sho sho;
    gk::Flute ryu, kom, hich, shaku;
    gk::Pluck koto, gaku, biwa, sham;
    gk::Drums court, taiko, temple;
    gk::Drums* drums() { return instNow == 9 ? &court : instNow == 10 ? &taiko : instNow == 11 ? &temple : nullptr; }
    gk::Pluck* plucker() { return instNow == 5 ? &koto : instNow == 6 ? &gaku : instNow == 7 ? &biwa : instNow == 8 ? &sham : nullptr; }
    std::atomic<int> instShown{ 0 };
    std::atomic<int> breathNow{ 1 };
    std::atomic<float> pressureNow{ 1 };

private:
    struct UiEvent { int kind = 0, index = 0; bool on = false; };
    struct Queue {
        static constexpr int kSize = 256;
        juce::AbstractFifo fifo{ kSize }; std::array<UiEvent, kSize> data;
        void push(UiEvent e) { const auto w = fifo.write(1); if (w.blockSize1 > 0) data[(size_t)w.startIndex1] = e; }
        bool pop(UiEvent& e) { const auto r = fifo.read(1); if (r.blockSize1 == 0) return false; e = data[(size_t)r.startIndex1]; return true; }
    } uiQueue;

    void handle(const juce::MidiMessage& m) {
        if (auto* dr = drums()) {   // drums: each key (repeating every octave) is a stroke or a roll; rolls run while held
            if (m.isNoteOn()) dr->noteOn(m.getNoteNumber(), m.getFloatVelocity());
            else if (m.isNoteOff()) dr->noteOff(m.getNoteNumber());
            else if (m.isAllNotesOff() || m.isAllSoundOff()) dr->allOff();
            return;
        }
        if (auto* pk = plucker()) {   // zithers: every key is a string; the pitch wheel presses behind the bridge (oshide), up to 2 semitones
            if (m.isNoteOn()) pk->noteOn(m.getNoteNumber(), m.getFloatVelocity());
            else if (m.isNoteOff()) pk->noteOff(m.getNoteNumber());
            else if (m.isPitchWheel()) pk->set.bend = (m.getPitchWheelValue() - 8192) / 8192.0f * 2.0f;
            else if (m.isAllNotesOff() || m.isAllSoundOff()) pk->allOff();
            return;
        }
        if (auto* f = flute()) {
            if (m.isNoteOn()) f->noteOn(m.getNoteNumber(), m.getFloatVelocity());
            else if (m.isNoteOff()) f->noteOff(m.getNoteNumber());
            else if (m.isController() && m.getControllerNumber() == 1) { const float v = juce::jmax(0.05f, m.getControllerValue() / 127.0f); ryu.set.pressure = kom.set.pressure = hich.set.pressure = shaku.set.pressure = v; sho.set.pressure = v; }
            else if (m.isAllNotesOff() || m.isAllSoundOff()) f->allOff();
            return;
        }
        if (m.isNoteOn()) {
            const int k = m.getNoteNumber(); const float v = m.getFloatVelocity();
            if (k >= kChordNote && k < kChordNote + gk::kChords) { sho.chordOn(k - kChordNote, v); return; }
            const int pipe = gk::nearestPipe(k);
            if (keyPipe[(size_t)k] >= 0) return;
            keyPipe[(size_t)k] = pipe;
            if (pipeKeys[(size_t)pipe]++ == 0) sho.pipeOn(pipe, v);
        } else if (m.isNoteOff()) {
            const int k = m.getNoteNumber();
            if (k >= kChordNote && k < kChordNote + gk::kChords) { sho.chordOff(k - kChordNote); return; }
            const int pipe = keyPipe[(size_t)k];
            if (pipe < 0) return;
            keyPipe[(size_t)k] = -1;
            if (--pipeKeys[(size_t)pipe] <= 0) { pipeKeys[(size_t)pipe] = 0; sho.pipeOff(pipe); }
        } else if (m.isController() && m.getControllerNumber() == 1) {
            sho.set.pressure = juce::jmax(0.05f, m.getControllerValue() / 127.0f);
        } else if (m.isAllNotesOff() || m.isAllSoundOff()) {
            sho.allOff(); keyPipe.fill(-1); pipeKeys.fill(0);
        }
    }
    void renderAll(float* L, float* R, int len) { sho.render(L, R, len); ryu.render(L, R, len); kom.render(L, R, len); hich.render(L, R, len); shaku.render(L, R, len); koto.render(L, R, len); gaku.render(L, R, len); biwa.render(L, R, len); sham.render(L, R, len); court.render(L, R, len); taiko.render(L, R, len); temple.render(L, R, len); }
    void render(float* L, float* R, int at, int len) {
        if (R) { renderAll(L + at, R + at, len); return; }
        // mono: render the right side into scratch and fold it in
        for (int done = 0; done < len;) {
            const int c = juce::jmin(len - done, (int)scratch.size());
            std::fill(scratch.begin(), scratch.begin() + c, 0.0f);
            renderAll(L + at + done, scratch.data(), c);
            for (int i = 0; i < c; i++) L[at + done + i] = 0.5f * (L[at + done + i] + scratch[(size_t)i]);
            done += c;
        }
    }
    void post(juce::AudioBuffer<float>& buf, int n) {
        const float hall = p("hall") / 100.0f, dist = p("distance") / 100.0f;
        // distance: the far end of the hall loses its top end and its directness
        const float fc = 18000.0f * std::pow(0.22f, dist);
        const float a = 1.0f - std::exp(-2.0f * juce::MathConstants<float>::pi * fc / (float)rate);
        auto* L = buf.getWritePointer(0); auto* R = buf.getNumChannels() > 1 ? buf.getWritePointer(1) : nullptr;
        for (int i = 0; i < n; i++) { lpL += a * (L[i] - lpL); L[i] = lpL; if (R) { lpR += a * (R[i] - lpR); R[i] = lpR; } }
        juce::dsp::Reverb::Parameters vp;
        vp.roomSize = 0.86f; vp.damping = 0.38f + 0.3f * dist; vp.width = 1.0f;
        vp.wetLevel = juce::jlimit(0.0f, 1.0f, hall * (0.5f + 0.6f * dist));
        vp.dryLevel = juce::jlimit(0.0f, 1.0f, 1.0f - 0.35f * hall - 0.4f * dist);
        // the hall is fed above ~150 Hz: a big drum's or bell's boom stays direct instead of piling up in the reverb
        const float dry = vp.dryLevel; vp.dryLevel = 0.0f;
        verb.setParameters(vp);
        if (R) {
            if (wet.getNumSamples() < n) wet.setSize(2, n, false, false, true);
            const float h = std::exp(-2.0f * juce::MathConstants<float>::pi * 150.0f / (float)rate);
            for (int c = 0; c < 2; c++) {
                const float* in = buf.getReadPointer(c); float* w = wet.getWritePointer(c); float& st = hpState[(size_t)c];
                for (int i = 0; i < n; i++) { st = h * st + (1 - h) * in[i]; w[i] = in[i] - st; }   // one-pole high-pass
            }
            juce::dsp::AudioBlock<float> blk(wet); auto sub = blk.getSubBlock(0, (size_t)n); verb.process(juce::dsp::ProcessContextReplacing<float>(sub));
            for (int c = 0; c < 2; c++) { auto* o = buf.getWritePointer(c); const auto* w = wet.getReadPointer(c); for (int i = 0; i < n; i++) o[i] = o[i] * dry + w[i]; }
        }
        buf.applyGain(0, n, juce::Decibels::decibelsToGain(p("level")));
    }

    double rate = 48000;
    juce::AudioBuffer<float> wet{ 2, 1024 }; std::array<float, 2> hpState{};
    int instNow = 0;
    juce::dsp::Reverb verb;
    float lpL = 0, lpR = 0;
    std::vector<float> scratch = std::vector<float>(1024);
    std::array<int, 128> keyPipe{}; std::array<int, gk::kPipes> pipeKeys{};
    Loader loader;
    juce::SpinLock bankLock;
    std::shared_ptr<gk::Bank> pending, shown;
    std::vector<std::shared_ptr<gk::Bank>> keep;
};

// ------------------------------------------------------------------ the 3D stage art
// The rendered scene, plus a lit overlay per pipe (brighter bamboo, a warm glow and an orange outline) cut out
// of the render's pipe map. Built once and shared by every open window.
struct StageArt {
    juce::Image scene;
    struct PipeArt { juce::Image overlay; juce::Rectangle<int> area; std::vector<uint8_t> hit; juce::Rectangle<int> hitArea; };
    std::array<PipeArt, gk::kPipes> pipe;
    StageArt(const void* sceneData, int sceneSize, const void* idData, int idSize, int parts) {
        scene = juce::ImageFileFormat::loadFrom(sceneData, (size_t)sceneSize);
        auto ids = juce::ImageFileFormat::loadFrom(idData, (size_t)idSize);
        if (!scene.isValid() || !ids.isValid()) return;
        const int W = ids.getWidth(), H = ids.getHeight();
        std::vector<uint8_t> id((size_t)W * H);
        {
            const juce::Image::BitmapData d(ids, juce::Image::BitmapData::readOnly);
            for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) id[(size_t)y * W + x] = (uint8_t)d.getPixelColour(x, y).getRed();
        }
        const juce::Image::BitmapData sd(scene, juce::Image::BitmapData::readOnly);
        for (int p = 0; p < parts; p++) {
            const uint8_t want = (uint8_t)(p + 1);
            int x0 = W, y0 = H, x1 = -1, y1 = -1;
            for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (id[(size_t)y * W + x] == want) { x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); }
            if (x1 < 0) continue;
            const int pad = 30;
            auto area = juce::Rectangle<int>(x0, y0, x1 - x0 + 1, y1 - y0 + 1).expanded(pad).getIntersection({ 0, 0, W, H });
            const int w = area.getWidth(), h = area.getHeight();
            std::vector<float> mask((size_t)w * h), glow, dil((size_t)w * h);
            for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) mask[(size_t)y * w + x] = id[(size_t)(y + area.getY()) * W + x + area.getX()] == want ? 1.0f : 0.0f;
            glow = blur(mask, w, h, 12); glow = blur(glow, w, h, 12);
            const int r = 4;
            for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
                float m = 0;
                for (int dy = -r; dy <= r && m == 0; dy++) for (int dx = -r; dx <= r; dx++) {
                    const int xx = x + dx, yy = y + dy;
                    if (dx * dx + dy * dy <= r * r && xx >= 0 && yy >= 0 && xx < w && yy < h && mask[(size_t)yy * w + xx] > 0) { m = 1; break; }
                }
                dil[(size_t)y * w + x] = m;
            }
            juce::Image ov(juce::Image::ARGB, w, h, true);
            juce::Image::BitmapData od(ov, juce::Image::BitmapData::writeOnly);
            const juce::Colour warm(255, 190, 110);
            for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
                const size_t i = (size_t)y * w + x;
                const float g = juce::jmin(1.0f, glow[i] * 0.55f);
                juce::Colour c = juce::Colours::transparentBlack;
                if (mask[i] > 0) {
                    const auto s = sd.getPixelColour(x + area.getX(), y + area.getY());
                    auto screen = [](juce::uint8 a, int b) { return (juce::uint8)(255 - (255 - a) * (255 - b) / 255); };
                    const juce::Colour lit(screen(s.getRed(), 70), screen(s.getGreen(), 45), screen(s.getBlue(), 15));
                    c = lit.interpolatedWith(warm, g * 0.6f);
                } else if (dil[i] > 0) c = kOrange;
                else if (g > 0.004f) c = warm.withAlpha(g * 0.8f);
                od.setPixelColour(x, y, c);
            }
            pipe[(size_t)p].overlay = ov;
            pipe[(size_t)p].area = area;
            // hit map for clicks: the pipe's own pixels, a little fattened so thin back pipes can be caught
            pipe[(size_t)p].hitArea = area;
            pipe[(size_t)p].hit.resize((size_t)w * h);
            for (size_t i = 0; i < dil.size(); i++) pipe[(size_t)p].hit[i] = dil[i] > 0 ? 1 : 0;
        }
    }
    // which pipe is at a point in art coordinates (frontmost: the render's own pixel wins)
    int pipeAt(juce::Point<int> pt) const {
        for (int p = 0; p < gk::kPipes; p++) {
            const auto& a = pipe[(size_t)p];
            if (!a.area.contains(pt)) continue;
            const auto l = pt - a.area.getPosition();
            if (a.hit[(size_t)l.y * a.area.getWidth() + l.x]) return p;
        }
        return -1;
    }
private:
    static std::vector<float> blur(const std::vector<float>& in, int w, int h, int r) {
        std::vector<float> tmp(in.size()), out(in.size());
        for (int y = 0; y < h; y++) { float acc = 0; for (int x = -r; x < w + r; x++) {
            if (x + r < w && x + r >= 0) acc += in[(size_t)y * w + x + r];
            if (x - r - 1 >= 0 && x - r - 1 < w) acc -= in[(size_t)y * w + x - r - 1];
            if (x >= 0 && x < w) tmp[(size_t)y * w + x] = acc / (2 * r + 1); } }
        for (int x = 0; x < w; x++) { float acc = 0; for (int y = -r; y < h + r; y++) {
            if (y + r < h && y + r >= 0) acc += tmp[(size_t)(y + r) * w + x];
            if (y - r - 1 >= 0 && y - r - 1 < h) acc -= tmp[(size_t)(y - r - 1) * w + x];
            if (y >= 0 && y < h) out[(size_t)y * w + x] = acc / (2 * r + 1); } }
        return out;
    }
};

// The shō, and the flutes lying on their stands (parts: finger holes from the head end, then the mouth hole)
struct ShoArt : StageArt { ShoArt() : StageArt(GagakuData::sho_scene_jpg, GagakuData::sho_scene_jpgSize, GagakuData::sho_ids_png, GagakuData::sho_ids_pngSize, gk::kPipes) {} };
struct RyutekiArt : StageArt { RyutekiArt() : StageArt(GagakuData::ryuteki_scene_jpg, GagakuData::ryuteki_scene_jpgSize, GagakuData::ryuteki_ids_png, GagakuData::ryuteki_ids_pngSize, 8) {} };
struct HichirikiArt : StageArt { HichirikiArt() : StageArt(GagakuData::hichiriki_scene_jpg, GagakuData::hichiriki_scene_jpgSize, GagakuData::hichiriki_ids_png, GagakuData::hichiriki_ids_pngSize, 8) {} };
struct ShakuhachiArt : StageArt { ShakuhachiArt() : StageArt(GagakuData::shakuhachi_scene_jpg, GagakuData::shakuhachi_scene_jpgSize, GagakuData::shakuhachi_ids_png, GagakuData::shakuhachi_ids_pngSize, 5) {} };
struct ShamisenArt : StageArt { ShamisenArt() : StageArt(GagakuData::shamisen_scene_jpg, GagakuData::shamisen_scene_jpgSize, GagakuData::shamisen_ids_png, GagakuData::shamisen_ids_pngSize, 3) {} };
struct BiwaArt : StageArt { BiwaArt() : StageArt(GagakuData::biwa_scene_jpg, GagakuData::biwa_scene_jpgSize, GagakuData::biwa_ids_png, GagakuData::biwa_ids_pngSize, 4) {} };
struct GakusoArt : StageArt { GakusoArt() : StageArt(GagakuData::gakuso_scene_jpg, GagakuData::gakuso_scene_jpgSize, GagakuData::gakuso_ids_png, GagakuData::gakuso_ids_pngSize, 13) {} };
struct DrumArt : StageArt { DrumArt() : StageArt(GagakuData::drums_scene_jpg, GagakuData::drums_scene_jpgSize, GagakuData::drums_ids_png, GagakuData::drums_ids_pngSize, 5) {} };
struct TaikoArt : StageArt { TaikoArt() : StageArt(GagakuData::taiko_scene_jpg, GagakuData::taiko_scene_jpgSize, GagakuData::taiko_ids_png, GagakuData::taiko_ids_pngSize, 3) {} };
struct TempleArt : StageArt { TempleArt() : StageArt(GagakuData::temple_scene_jpg, GagakuData::temple_scene_jpgSize, GagakuData::temple_ids_png, GagakuData::temple_ids_pngSize, 2) {} };
struct KotoArt : StageArt { KotoArt() : StageArt(GagakuData::koto_scene_jpg, GagakuData::koto_scene_jpgSize, GagakuData::koto_ids_png, GagakuData::koto_ids_pngSize, 13) {} };
// The koto's 13 strings in hirajōshi on D (the tuning Rokudan is played in), string 1 farthest from the player.
inline const std::array<int, 13>& kotoTuning() { static const std::array<int, 13> t{ 62, 55, 57, 58, 62, 63, 67, 69, 70, 74, 75, 79, 81 }; return t; }
// The gakusō in hyōjō (the E mode Etenraku is in): E, F#, A, B, C# across the strings, string 2 the lowest.
inline const std::array<int, 13>& gakusoTuning() { static const std::array<int, 13> t{ 64, 59, 64, 66, 69, 71, 73, 76, 78, 81, 83, 85, 88 }; return t; }
// the string a note sounds on: the nearest string at or below it (a note above a string is pressed up from it, oshide)
template <size_t N> int zitherString(const std::array<int, N>& tun, int midi) {
    int best = -1, bestD = 99, low = 0;
    for (int i = (int)N - 1; i >= 0; i--) { const int d = midi - tun[(size_t)i]; if (d >= 0 && d < bestD) { bestD = d; best = i; } if (tun[(size_t)i] < tun[(size_t)low]) low = i; }
    return best < 0 ? low : best;   // below the lowest string: the lowest
}
// The biwa's four strings (lowest first as they lie, nearest the player last); notes above a string are stopped at its frets.
inline const std::array<int, 4>& biwaTuning() { static const std::array<int, 4> t{ 45, 52, 57, 59 }; return t; }
// The shamisen's three strings in honchōshi (a fourth, then a fifth); every other note is stopped on the fretless neck.
inline const std::array<int, 3>& shamisenTuning() { static const std::array<int, 3> t{ 48, 53, 60 }; return t; }
struct BiwaArt;
struct KomabueArt : StageArt { KomabueArt() : StageArt(GagakuData::komabue_scene_jpg, GagakuData::komabue_scene_jpgSize, GagakuData::komabue_ids_png, GagakuData::komabue_ids_pngSize, 7) {} };

// How many finger holes stand open for a note: they open from the foot end as the scale climbs (the simple
// pattern; real gagaku fingerings add cross-fingerings and half-holes this picture doesn't show).
int openHoles(int midi, int lowest, int holes) {
    // shakuhachi (4 front holes): ro, tsu, re, chi, ri - the minor-pentatonic steps of its basic fingering
    static const int ryu[] = { 0, 2, 4, 6, 7, 9, 11 }, koma[] = { 0, 2, 4, 5, 7, 9 }, shaku[] = { 0, 3, 5, 7, 10 };
    const int* deg = holes == 7 ? ryu : holes == 6 ? koma : shaku; const int n = holes == 7 ? 7 : holes == 6 ? 6 : 5;
    const int off = ((midi - lowest) % 12 + 12) % 12;
    int open = 0; for (int i = 0; i < n; i++) if (deg[i] <= off) open = i;
    return open;
}

// ------------------------------------------------------------------ look
class GagakuLook : public juce::LookAndFeel_V4 {
public:
    GagakuLook() {
        setColour(juce::TooltipWindow::backgroundColourId, juce::Colour(0xf0140b06));
        setColour(juce::TooltipWindow::textColourId, kInk);
        setColour(juce::TooltipWindow::outlineColourId, kLine);
    }
    void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override {
        const auto r = juce::Rectangle<float>((float)x, (float)y, (float)w, (float)h).reduced(4);
        const float d = juce::jmin(r.getWidth(), r.getHeight()), cx = r.getCentreX(), cy = r.getCentreY(), rad = d * 0.5f;
        // lacquered knob with a gold rim
        juce::ColourGradient body(juce::Colour(0xff3a2414), cx - rad * 0.4f, cy - rad * 0.6f, juce::Colour(0xff0e0805), cx + rad * 0.5f, cy + rad * 0.7f, true);
        g.setGradientFill(body); g.fillEllipse(cx - rad * 0.78f, cy - rad * 0.78f, rad * 1.56f, rad * 1.56f);
        g.setColour(kLine); g.drawEllipse(cx - rad * 0.78f, cy - rad * 0.78f, rad * 1.56f, rad * 1.56f, 1.2f);
        juce::Path track; track.addCentredArc(cx, cy, rad * 0.95f, rad * 0.95f, 0, a0, a1, true);
        g.setColour(juce::Colour(0x40e7c98a)); g.strokePath(track, juce::PathStrokeType(2.0f));
        juce::Path arc; const float a = a0 + pos * (a1 - a0); arc.addCentredArc(cx, cy, rad * 0.95f, rad * 0.95f, 0, a0, a, true);
        g.setColour(kAmber); g.strokePath(arc, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(kInk);
        g.drawLine(cx + std::sin(a) * rad * 0.18f, cy - std::cos(a) * rad * 0.18f, cx + std::sin(a) * rad * 0.66f, cy - std::cos(a) * rad * 0.66f, 2.6f);
    }
};

// ------------------------------------------------------------------ widgets
class Knob : public juce::Component {
public:
    Knob(juce::AudioProcessorValueTreeState& s, const char* id, const juce::String& name) : label(name) {
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        slider.setPopupDisplayEnabled(true, true, nullptr);
        addAndMakeVisible(slider);
        att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(s, id, slider);
        slider.onValueChange = [this] { repaint(); };
    }
    void resized() override { slider.setBounds(getLocalBounds().removeFromTop(getHeight() - 34).withSizeKeepingCentre(54, 54)); }
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().removeFromBottom(34);
        g.setColour(kInk.withAlpha(0.9f)); g.setFont(sans(12.5f)); g.drawText(label, r.removeFromTop(17), juce::Justification::centred);
        g.setColour(kFaint); g.setFont(sans(11.5f)); g.drawText(slider.getTextFromValue(slider.getValue()), r, juce::Justification::centred);
    }
    juce::Slider slider; juce::String label;
private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

void card(juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title) {
    g.setColour(juce::Colour(0xc4120a06)); g.fillRoundedRectangle(r, 7);
    g.setColour(kLine); g.drawRoundedRectangle(r.reduced(0.5f), 7, 1);
    g.setColour(kGold); g.setFont(serif(17.5f, true));
    g.drawText(title, r.reduced(16, 0).withHeight(40).translated(0, 6), juce::Justification::centredLeft);
}

class ChordPad : public juce::Component {
public:
    std::function<void(bool)> onPress;
    int index = 0; bool lit = false, down = false;
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat().reduced(1);
        const auto& c = gk::chords()[(size_t)index];
        g.setColour(lit ? kLac : juce::Colour(0xe0221409)); g.fillRoundedRectangle(r, 5);
        if (lit) { g.setColour(kOrange.withAlpha(0.25f)); g.drawRoundedRectangle(r.expanded(1.5f), 6, 3); }
        g.setColour(lit ? juce::Colour(0xffd0a050) : kLine); g.drawRoundedRectangle(r, 5, 1);
        g.setColour(lit ? juce::Colour(0xffffe1a0) : kInk); g.setFont(sans(21, true));
        g.drawText(utf(c.kanji), r.withTrimmedBottom(14), juce::Justification::centred);
        g.setColour(lit ? kInk : kDim); g.setFont(sans(10.5f));
        g.drawText(juce::String(c.name) == "soju" ? utf(u8"sōjō") : juce::String(c.name).replace("bo", utf(u8"bō")).replace("gyo", utf(u8"gyō")).replace("ju", utf(u8"jū")),
                   r.removeFromBottom(17).translated(0, -4), juce::Justification::centred);
    }
    void mouseDown(const juce::MouseEvent&) override { down = true; if (onPress) onPress(true); }
    void mouseUp(const juce::MouseEvent&) override { if (down && onPress) onPress(false); down = false; }
};

class Keys : public juce::Component {
public:
    std::function<void(int pipe, bool on)> onPress;   // shō: a pipe; flute: a MIDI note
    uint32_t held = 0;
    std::function<bool(int)> sampled;
    bool flute = false; int fluteNote = -1, rangeLo = 0, rangeHi = 127;
    int kKeyLo = 65, kKeyHi = 95;
    void setFlute(bool on, int lo, int hi) {
        flute = on; rangeLo = lo; rangeHi = hi;
        if (on) { kKeyLo = juce::jmax(lo / 12 * 12, hi - 31); kKeyHi = kKeyLo + 31; } else { kKeyLo = 65; kKeyHi = 95; }
        repaint();
    }
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        g.setGradientFill(juce::ColourGradient(juce::Colour(0x99140b06), 0, 0, juce::Colour(0xf20e0805), 0, r.getHeight(), false));
        g.fillRect(r);
        g.setColour(kLine); g.drawHorizontalLine(0, 0, r.getRight());
        const auto kr = keyArea();
        for (int pass = 0; pass < 2; pass++)
            for (int m = kKeyLo; m <= kKeyHi; m++) {
                if (isBlack(m) != (pass == 1)) continue;
                auto k = keyRect(m, kr);
                const int pipe = flute ? (m >= rangeLo && m <= rangeHi ? 0 : -1) : gk::pipeForMidi(m);
                const bool on = flute ? m == fluteNote : pipe >= 0 && (held >> pipe & 1);
                juce::Colour top, bottom;
                if (pass == 0) { top = on ? juce::Colour(0xffffe1a0) : juce::Colour(0xfff3ead6); bottom = on ? juce::Colour(0xffe2b25a) : juce::Colour(0xffd8ccb2); }
                else { top = on ? juce::Colour(0xffb0461f) : juce::Colour(0xff2a1a10); bottom = on ? juce::Colour(0xff6a1e10) : juce::Colour(0xff0d0805); }
                if (pipe < 0 && !on) { top = top.interpolatedWith(juce::Colour(0xff201510), 0.55f); bottom = bottom.interpolatedWith(juce::Colour(0xff201510), 0.55f); }
                g.setGradientFill(juce::ColourGradient(top, 0, k.getY(), bottom, 0, k.getBottom(), false));
                g.fillRoundedRectangle(k, 3);
                g.setColour(juce::Colour(0x60000000)); g.drawRoundedRectangle(k, 3, 1);
                if (flute) {
                    if (m % 12 == 0) { g.setColour(juce::Colour(0xff6a4a28)); g.setFont(sans(12)); g.drawText(noteName(m), k.removeFromBottom(22), juce::Justification::centred); }
                } else if (pipe >= 0) {
                    g.setColour(pass == 0 ? juce::Colour(0xff6a4a28) : kGold.withAlpha(0.8f)); g.setFont(sans(13));
                    g.drawText(utf(gk::pipes()[(size_t)pipe].kanji), k.removeFromBottom(22), juce::Justification::centred);
                    if (sampled && sampled(m)) { g.setColour(juce::Colour(0xff3a8a5a)); g.fillEllipse(k.getCentreX() - 3, k.getBottom() - 8, 6, 6); }
                }
            }
    }
    void mouseDown(const juce::MouseEvent& e) override { pressAt(e.position); }
    void mouseDrag(const juce::MouseEvent& e) override { const int p = pipeAt(e.position); if (p != current) { release(); pressAt(e.position); } }
    void mouseUp(const juce::MouseEvent&) override { release(); }
private:
    int current = -1;
    void pressAt(juce::Point<float> pt) { current = pipeAt(pt); if (current >= 0 && onPress) onPress(current, true); }
    void release() { if (current >= 0 && onPress) onPress(current, false); current = -1; }
    static bool isBlack(int m) { const int k = m % 12; return k == 1 || k == 3 || k == 6 || k == 8 || k == 10; }
    juce::Rectangle<float> keyArea() const { return getLocalBounds().toFloat().reduced(24, 0).withTrimmedTop(12).withTrimmedBottom(16); }
    int whiteCount() const { int c = 0; for (int m = kKeyLo; m <= kKeyHi; m++) if (!isBlack(m)) c++; return c; }
    juce::Rectangle<float> keyRect(int m, juce::Rectangle<float> kr) const {
        const float ww = kr.getWidth() / whiteCount();
        int wi = 0; for (int k = kKeyLo; k < m; k++) if (!isBlack(k)) wi++;
        if (!isBlack(m)) return { kr.getX() + wi * ww + 1, kr.getY(), ww - 2, kr.getHeight() };
        return { kr.getX() + wi * ww - ww * 0.31f, kr.getY(), ww * 0.62f, kr.getHeight() * 0.62f };
    }
    int pipeAt(juce::Point<float> pt) const {
        const auto kr = keyArea();
        for (int pass = 1; pass >= 0; pass--)
            for (int m = kKeyLo; m <= kKeyHi; m++)
                if (isBlack(m) == (pass == 1) && keyRect(m, kr).contains(pt)) return flute ? m : gk::nearestPipe(m);
        return -1;
    }
};

// ------------------------------------------------------------------ editor
class GagakuEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit GagakuEditor(GagakuProcessor& p) : AudioProcessorEditor(p), proc(p) {
        setLookAndFeel(&look);
        addAndMakeVisible(content);
        content.ed = this;
        const char* tabNames[] = { "Ryuteki", "Komabue", "Kagurabue", "Hichiriki", "Sho", "Gakuso", "Biwa", "Wagon", "Court Drums",
                                   "Shakuhachi", "Koto", "Shamisen", "Taiko", "Temple" };
        const char* tabLabels[] = { u8"Ryūteki", u8"Komabue", u8"Kagurabue", u8"Hichiriki", u8"Shō 笙", u8"Gakusō", u8"Biwa", u8"Wagon", u8"Court Drums",
                                    u8"Shakuhachi", u8"Koto", u8"Shamisen", u8"Taiko", u8"Temple" };
        for (int i = 0; i < 14; i++) {
            auto* b = tabs.add(new juce::TextButton(utf(tabLabels[i])));
            const juce::String nm(tabNames[i]);
            const int inst = nm == "Sho" ? 0 : nm == "Ryuteki" ? 1 : nm == "Komabue" ? 2 : nm == "Hichiriki" ? 3 : nm == "Shakuhachi" ? 4 : nm == "Koto" ? 5 : nm == "Gakuso" ? 6 : nm == "Biwa" ? 7 : nm == "Shamisen" ? 8 : nm == "Court Drums" ? 9 : nm == "Taiko" ? 10 : nm == "Temple" ? 11 : -1;
            tabInst.push_back(inst);
            b->setEnabled(inst >= 0);
            b->setTooltip(inst >= 0 ? juce::String() : juce::String("Being built: modeled from real recordings, one instrument at a time"));
            if (inst >= 0) b->onClick = [this, inst] {
                if (auto* prm = proc.apvts.getParameter("inst")) { prm->beginChangeGesture(); prm->setValueNotifyingHost(prm->convertTo0to1((float)inst)); prm->endChangeGesture(); }
            };
            content.addAndMakeVisible(b);
        }
        styleTabs(0);
        for (int i = 0; i < gk::kChords; i++) {
            auto* c = pads.add(new ChordPad());
            c->index = i;
            c->onPress = [this, i](bool on) { proc.press(1, i, on); };
            content.addAndMakeVisible(c);
        }
        keys.onPress = [this](int x, bool on) { proc.press(mode == 0 ? 0 : 2, x, on); };
        keys.sampled = [this](int m) { auto b = proc.shownBank(); return b && b->covers(m); };
        content.addAndMakeVisible(keys);
        const std::pair<const char*, const char*> knobs[] = { { "air", "Air" }, { "buzz", "Buzz" }, { "speak", "Speak" }, { "roll", "Roll" }, { "hall", "Hall" }, { "distance", "Distance" }, { "tune", "Tuning" } };
        for (auto& [id, name] : knobs) content.addAndMakeVisible(dials.add(new Knob(proc.apvts, id, name)));
        const std::pair<const char*, const char*> fk[] = { { "air", "Air" }, { "fswell", "Swell" }, { "glide", "Slide" }, { "wander", "Wander" }, { "vib", "Vibrato" } };
        for (auto& [id, name] : fk) content.addChildComponent(fluteDials.add(new Knob(proc.apvts, id, name)));
        const std::pair<const char*, const char*> sk[] = { { "ring", "Ring" }, { "ptone", "Tone" }, { "click", "Pick" } };
        for (auto& [id, name] : sk) content.addChildComponent(stringDials.add(new Knob(proc.apvts, id, name)));
        const std::pair<const char*, const char*> dk[] = { { "dtone", "Tone" }, { "rollspd", "Roll speed" } };
        for (auto& [id, name] : dk) content.addChildComponent(drumDials.add(new Knob(proc.apvts, id, name)));
        embaiDial = std::make_unique<Knob>(proc.apvts, "embai", "Embai");
        content.addChildComponent(*embaiDial);
        const std::pair<const char*, const char*> rk[] = { { "hall", "Hall" }, { "distance", "Distance" }, { "tune", "Tuning" } };
        for (auto& [id, name] : rk) content.addChildComponent(roomDials.add(new Knob(proc.apvts, id, name)));
        turn.setButtonText("Turn breath between chords");
        turn.setColour(juce::ToggleButton::textColourId, kDim);
        turn.setColour(juce::ToggleButton::tickColourId, kGold);
        turnAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(proc.apvts, "turn", turn);
        content.addAndMakeVisible(turn);
        for (auto* b : { &openBtn, &reloadBtn }) {
            b->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2a1a0e));
            b->setColour(juce::TextButton::textColourOffId, kInk);
            content.addAndMakeVisible(b);
        }
        openBtn.onClick = [] { writeReadme(shoDir()); shoDir().startAsProcess(); };
        reloadBtn.onClick = [this] { proc.reload(); repaint(); };
        openBtn.setTooltip("Opens Music/LGN Gagaku/Sho. Put the recordings there: an SFZ or Decent Sampler instrument, or files named by note.");
        reloadBtn.setTooltip("Reads the recordings folder again");
        setResizable(true, true);
        getConstrainer()->setFixedAspectRatio((double)kW / kH);
        setResizeLimits(kW * 2 / 3, kH * 2 / 3, kW * 2, kH * 2);
        setSize(kW, kH);
        startTimerHz(30);
    }
    ~GagakuEditor() override { setLookAndFeel(nullptr); }

    void resized() override {
        const float s = getWidth() / (float)kW;
        content.setBounds(0, 0, kW, kH);
        content.setTransform(juce::AffineTransform::scale(s));
        // top bar tabs, right aligned
        // instrument strip under the title bar, one tab per instrument
        const float tw = (kW - 48) / (float)tabs.size();
        for (int i = 0; i < tabs.size(); i++) tabs[i]->setBounds(24 + juce::roundToInt(i * tw), 68, juce::roundToInt(tw) - 4, 26);
        // right column
        const int cx = 836, cw = 340;
        chordCard = { (float)cx, 108, (float)cw, 200 };
        for (int i = 0; i < gk::kChords; i++) pads[i]->setBounds(cx + 16 + (i % 6) * 51, 108 + 44 + (i / 6) * 60, 48, 56);
        breathCard = { (float)cx, 316, (float)cw, 96 };
        turn.setBounds(cx + 14, 316 + 66, cw - 28, 24);
        toneCard = { (float)cx, 420, (float)cw, 164 };
        for (int i = 0; i < dials.size(); i++) dials[i]->setBounds(cx + 9 + i * 46, 420 + 46, 46, 100);
        // flute mode: articulation card where the chords are, room card below
        playCard = { (float)cx, 108, (float)cw, 176 };
        for (int i = 0; i < fluteDials.size(); i++) fluteDials[i]->setBounds(cx + 12 + i * 63, 108 + 50, 63, 100);
        embaiDial->setBounds(fluteDials[4]->getBounds());   // the hichiriki's swoop sits where the flutes' vibrato does
        for (int i = 0; i < stringDials.size(); i++) stringDials[i]->setBounds(cx + 30 + i * 96, 108 + 50, 90, 100);
        for (int i = 0; i < drumDials.size(); i++) drumDials[i]->setBounds(cx + 60 + i * 130, 108 + 50, 90, 100);
        legendCard = { (float)cx, 464, (float)cw, 126 };
        roomCard = { (float)cx, 292, (float)cw, 164 };
        for (int i = 0; i < roomDials.size(); i++) roomDials[i]->setBounds(cx + 30 + i * 96, 292 + 46, 90, 100);
        soundCard = { 24, 476, 380, 106 };
        openBtn.setBounds(40, 476 + 70, 96, 24);
        reloadBtn.setBounds(144, 476 + 70, 70, 24);
        keys.setBounds(0, kH - 152, kW, 152);
    }

    struct Content : juce::Component {
        GagakuEditor* ed = nullptr;
        void paint(juce::Graphics& g) override { ed->paintContent(g); }
        void mouseDown(const juce::MouseEvent& e) override { ed->sceneDown(e); }
        void mouseUp(const juce::MouseEvent&) override { ed->sceneUp(); }
        void mouseMove(const juce::MouseEvent& e) override { ed->sceneHover(e); }
        void mouseExit(const juce::MouseEvent&) override { ed->hover = -1; repaint(); }
    } content;

private:
    const StageArt& stage() const { return mode == 1 ? (const StageArt&)*ryuArt : mode == 2 ? (const StageArt&)*komaArt : mode == 3 ? (const StageArt&)*hichArt : mode == 4 ? (const StageArt&)*shakuArt : mode == 5 ? (const StageArt&)*kotoArt : mode == 6 ? (const StageArt&)*gakuArt : mode == 7 ? (const StageArt&)*biwaArt : mode == 8 ? (const StageArt&)*shamArt : mode == 9 ? (const StageArt&)*drumArt : mode == 10 ? (const StageArt&)*taikoArt : mode == 11 ? (const StageArt&)*templeArt : (const StageArt&)*art; }
    static const gk::FluteSpec& specFor(int m) { return m == 1 ? gk::ryuteki() : m == 2 ? gk::komabue() : m == 3 ? gk::hichiriki() : gk::shakuhachi(); }
    void paintContent(juce::Graphics& g) {
        const auto& a = stage();
        if (a.scene.isValid()) g.drawImage(a.scene, juce::Rectangle<float>(0, 0, kW, kH), juce::RectanglePlacement::stretchToFit);
        else g.fillAll(juce::Colour(0xff1c110a));
        const float sx = (float)kW / juce::jmax(1, a.scene.getWidth());
        if (mode >= 9) { paintDrums(g, a, sx); return; }
        if (mode >= 5 && mode <= 8) { paintKoto(g, a, sx); return; }
        if (mode != 0) { paintFlute(g, a, sx); return; }
        // lit pipes
        for (int p = 0; p < gk::kPipes; p++) {
            const bool on = held >> p & 1, ringing = sounding >> p & 1, hov = hover == p;
            if (!(on || ringing || hov) || !a.pipe[(size_t)p].overlay.isValid()) continue;
            g.setOpacity(on ? 1.0f : ringing ? 0.45f : 0.35f);
            const auto& pa = a.pipe[(size_t)p];
            g.drawImage(pa.overlay, pa.area.toFloat() * sx, juce::RectanglePlacement::stretchToFit);
            g.setOpacity(1);
        }
        paintTopBar(g);
        // status, top left
        auto shadowText = [&](const juce::String& t, juce::Font f, juce::Colour c, juce::Rectangle<int> r) {
            g.setFont(f); g.setColour(juce::Colour(0x99000000)); g.drawText(t, r.translated(0, 2), juce::Justification::centredLeft);
            g.setColour(c); g.drawText(t, r, juce::Justification::centredLeft);
        };
        const int chord = proc.sho.chordNow.load();
        juce::String big, small;
        if (chord >= 0) { big = utf(gk::chords()[(size_t)chord].kanji); small = juce::String(gk::chords()[(size_t)chord].name) + juce::String::fromUTF8(u8" · aitake"); }
        else if (held) {
            juce::StringArray ks, ns;
            for (int p = 0; p < gk::kPipes; p++) if (held >> p & 1) { ks.add(utf(gk::pipes()[(size_t)p].kanji)); ns.add(noteName(gk::pipes()[(size_t)p].midi)); }
            big = ks.joinIntoString(" "); small = ns.joinIntoString("  ");
        } else { big = utf(u8"笙"); small = "Play a key or a chord pad"; }
        shadowText("Now sounding", sans(13), kDim, { 32, 116, 300, 18 });
        shadowText(big, sans(big.length() > 3 ? 30.0f : 44.0f, true), juce::Colour(0xffffd98a), { 30, 134, 560, 52 });
        shadowText(small.substring(0, 1).toUpperCase() + small.substring(1), serif(21), kInk, { 32, 186, 560, 28 });
        int count = 0; for (int p = 0; p < gk::kPipes; p++) count += held >> p & 1;
        shadowText(juce::String(count) + (count == 1 ? " reed" : " reeds") + juce::String::fromUTF8(u8" · A = ") + juce::String(proc.apvts.getRawParameterValue("tune")->load(), 1)
                       + juce::String::fromUTF8(u8" Hz · ") + (proc.breathNow.load() == 2 ? "breathing in" : "breathing out"),
                   sans(13), kDim, { 32, 216, 560, 18 });
        // hover label
        if (hover >= 0) {
            const auto& pp = gk::pipes()[(size_t)hover];
            const auto txt = utf(pp.kanji) + "  " + juce::String(pp.name) + (pp.midi >= 0 ? "  " + noteName(pp.midi) : juce::String("  (silent pipe)"));
            const auto box = juce::Rectangle<float>((float)hoverPt.x + 14, (float)hoverPt.y - 30, 170, 26);
            g.setColour(juce::Colour(0xe6120a06)); g.fillRoundedRectangle(box, 4);
            g.setColour(kLine); g.drawRoundedRectangle(box, 4, 1);
            g.setColour(kInk); g.setFont(sans(13)); g.drawText(txt, box, juce::Justification::centred);
        }
        // cards
        card(g, chordCard, "Aitake, the eleven chords");
        card(g, breathCard, "Breath");
        card(g, toneCard, "Room and tone");
        card(g, soundCard, "Recordings");
        // breath bar: centre = still, right = blowing out, left = drawing in
        auto bar = juce::Rectangle<float>(breathCard.getX() + 46, breathCard.getY() + 50, breathCard.getWidth() - 92, 12);
        g.setColour(juce::Colour(0xff24160c)); g.fillRoundedRectangle(bar, 6);
        g.setColour(kLine); g.drawRoundedRectangle(bar, 6, 1);
        const float amt = held ? juce::jlimit(0.05f, 1.0f, breathShown) : 0.0f, half = bar.getWidth() / 2;
        auto fill = proc.breathNow.load() == 2 ? juce::Rectangle<float>(bar.getCentreX() - half * amt, bar.getY(), half * amt, bar.getHeight())
                                               : juce::Rectangle<float>(bar.getCentreX(), bar.getY(), half * amt, bar.getHeight());
        g.setGradientFill(juce::ColourGradient(kAmber, fill.getX(), 0, juce::Colour(0xffffd98a), fill.getRight(), 0, false));
        g.fillRoundedRectangle(fill, 6);
        g.setColour(kInk); g.fillRect(bar.getCentreX() - 1, bar.getY() - 3, 2.0f, bar.getHeight() + 6);
        g.setFont(sans(13)); g.setColour(kDim);
        g.drawText("In", juce::Rectangle<float>(breathCard.getX() + 14, bar.getY() - 4, 30, 20), juce::Justification::centredLeft);
        g.drawText("Out", juce::Rectangle<float>(bar.getRight() + 6, bar.getY() - 4, 34, 20), juce::Justification::centredLeft);
        // recordings status
        g.setFont(sans(12.5f)); g.setColour(proc.sampledPipes > 0 ? juce::Colour(0xff8fd0a0) : kDim);
        const auto status = proc.sampledPipes > 0
            ? juce::String(proc.sampledPipes) + " of 15 pipes play recordings (" + juce::String(proc.zoneCount) + " files)" + (proc.sampledPipes < 15 ? ", modeled reeds play the rest" : juce::String())
            : juce::String("No recordings yet: modeled reeds are playing");
        g.drawText(status, juce::Rectangle<float>(soundCard.getX() + 16, soundCard.getY() + 42, soundCard.getWidth() - 30, 20), juce::Justification::centredLeft);
        g.setColour(kFaint); g.setFont(sans(11));
        g.drawText("Music / LGN Gagaku / Sho", juce::Rectangle<float>(soundCard.getX() + 200, soundCard.getY() + 70, soundCard.getWidth() - 214, 24), juce::Justification::centredRight);
        g.setColour(kFaint); g.setFont(sans(11.5f));
        g.drawFittedText("Pads 1-11 (notes 36-46) play the chords. Keys play single pipes.", juce::Rectangle<int>((int)chordCard.getX() + 16, (int)chordCard.getBottom() - 28, (int)chordCard.getWidth() - 30, 20), juce::Justification::centredLeft, 1);
    }
    // ---- flute mode
    void paintFlute(juce::Graphics& g, const StageArt& a, float sx) {
        const auto& spec = specFor(mode);
        const int holes = mode == 2 ? 6 : mode == 4 ? 4 : 7, note = fluteNote;
        // open holes glow (they open from the foot end, the right as drawn); the mouth hole glows while it sounds
        if (note >= 0) {
            const int open = openHoles(note, spec.lo, holes);
            for (int k = 0; k < open; k++) {
                const auto& pa = a.pipe[(size_t)(holes - 1 - k)];
                if (pa.overlay.isValid()) g.drawImage(pa.overlay, pa.area.toFloat() * sx, juce::RectanglePlacement::stretchToFit);
            }
            const auto& mouth = a.pipe[(size_t)holes];
            if (mouth.overlay.isValid()) { g.setOpacity(0.55f + 0.45f * breathShown); g.drawImage(mouth.overlay, mouth.area.toFloat() * sx, juce::RectanglePlacement::stretchToFit); g.setOpacity(1); }
        }
        paintTopBar(g);
        auto shadowText = [&](const juce::String& t, juce::Font f, juce::Colour c, juce::Rectangle<int> r) {
            g.setFont(f); g.setColour(juce::Colour(0x99000000)); g.drawText(t, r.translated(0, 2), juce::Justification::centredLeft);
            g.setColour(c); g.drawText(t, r, juce::Justification::centredLeft);
        };
        const bool ryu = mode == 1, hichi = mode == 3, shak = mode == 4;
        const juce::String name = shak ? utf(u8"Shakuhachi 尺八") : hichi ? utf(u8"Hichiriki 篳篥") : ryu ? utf(u8"Ryūteki 龍笛") : utf(u8"Komabue 高麗笛");
        shadowText("Now sounding", sans(13), kDim, { 32, 116, 300, 18 });
        if (note >= 0) {
            shadowText(noteName(note), sans(44, true), juce::Colour(0xffffd98a), { 30, 134, 560, 52 });
            const bool high = note >= (ryu ? 86 : 88);
            const juce::String reg = shak ? (note >= spec.overblowFrom ? "upper register (kan)" : "low register (otsu)") : hichi ? "double reed" : high ? "high register (seme)" : "low register (fukura)";
            shadowText(name + juce::String::fromUTF8(u8" · ") + reg, serif(21), kInk, { 32, 186, 560, 28 });
        } else {
            shadowText(utf(shak ? u8"尺八" : hichi ? u8"篳篥" : ryu ? u8"龍笛" : u8"高麗笛"), sans(44, true), juce::Colour(0xffffd98a), { 30, 134, 560, 52 });
            shadowText(name, serif(21), kInk, { 32, 186, 560, 28 });
        }
        shadowText(juce::String::fromUTF8(u8"One voice · hold a key and play the next to slide · A = ") + juce::String(proc.apvts.getRawParameterValue("tune")->load(), 1) + " Hz",
                   sans(13), kDim, { 32, 216, 560, 18 });
        card(g, playCard, "Breath and slides");
        card(g, roomCard, "Room and tone");
        card(g, soundCard, hichi ? "How this reed is made" : "How this flute is made");
        g.setColour(kDim); g.setFont(sans(12));
        g.drawFittedText(juce::String::fromUTF8(shak
            ? u8"Modeled from Goro Yamaguchi's solo honkyoku Kokū Reibo, 480 notes measured: overtones by register, breath, yuri vibrato and the faint lower octave under high notes. Holes show the basic ro-tsu-re-chi-ri fingering."
            : hichi
            ? u8"Modeled from the hichiriki's solo in the prelude of a recorded Etenraku, measured around the shō's held notes: the reed's resonances, its breath and the embai swoop into each note."
            : ryu
            ? u8"Modeled from the ryūteki's solo opening of a recorded Ryōō: overtones, breath and pitch wander measured note by note. Holes show the simple open-as-you-climb pattern."
            : u8"Modeled from the komabue's solo opening of a recorded Nasori: overtones, breath and pitch wander measured note by note. Holes show the simple open-as-you-climb pattern."),
            juce::Rectangle<int>((int)soundCard.getX() + 16, (int)soundCard.getY() + 40, (int)soundCard.getWidth() - 30, 58), juce::Justification::topLeft, 4);
        g.setColour(kFaint); g.setFont(sans(11.5f));
        g.drawFittedText(juce::String::fromUTF8(u8"Mod wheel is breath. Range ") + noteName(spec.lo) + juce::String::fromUTF8(u8"–") + noteName(spec.hi) + ", keys outside fold in by octaves.",
            juce::Rectangle<int>((int)playCard.getX() + 16, (int)playCard.getBottom() - 26, (int)playCard.getWidth() - 30, 18), juce::Justification::centredLeft, 1);
    }
    // ---- koto
    int stringFor(int midi) const { return mode == 8 ? zitherString(shamisenTuning(), midi) : mode == 7 ? zitherString(biwaTuning(), midi) : zitherString(mode == 6 ? gakusoTuning() : kotoTuning(), midi); }
    int stringPitch(int st) const { return mode == 8 ? shamisenTuning()[(size_t)st] : mode == 7 ? biwaTuning()[(size_t)st] : (mode == 6 ? gakusoTuning() : kotoTuning())[(size_t)st]; }
    void paintKoto(juce::Graphics& g, const StageArt& a, float sx) {
        const bool gak = mode == 6, bw = mode == 7, sm = mode == 8;
        const auto& spec = sm ? gk::shamisen() : bw ? gk::biwa() : gak ? gk::gakuso() : gk::koto();
        // every ringing string glows; the newest pluck brightest
        for (int b = 0; b < 64; b++) {
            if (!((b < 32 ? kotoLo >> b : kotoHi >> (b - 32)) & 1)) continue;
            const int st = stringFor(b + 40);
            const auto& pa = a.pipe[(size_t)st];
            if (!pa.overlay.isValid()) continue;
            g.setOpacity(b + 40 == fluteNote ? 1.0f : 0.5f);
            g.drawImage(pa.overlay, pa.area.toFloat() * sx, juce::RectanglePlacement::stretchToFit);
            g.setOpacity(1);
        }
        paintTopBar(g);
        auto shadowText = [&](const juce::String& t, juce::Font f, juce::Colour c, juce::Rectangle<int> r) {
            g.setFont(f); g.setColour(juce::Colour(0x99000000)); g.drawText(t, r.translated(0, 2), juce::Justification::centredLeft);
            g.setColour(c); g.drawText(t, r, juce::Justification::centredLeft);
        };
        shadowText("Now sounding", sans(13), kDim, { 32, 116, 300, 18 });
        if (fluteNote >= 0) {
            const int st = stringFor(fluteNote), up = fluteNote - stringPitch(st);
            shadowText(noteName(fluteNote), sans(44, true), juce::Colour(0xffffd98a), { 30, 134, 560, 52 });
            shadowText(utf(sm ? u8"Shamisen 三味線 · string " : bw ? u8"Biwa 琵琶 · string " : gak ? u8"Gakusō 楽箏 · string " : u8"Koto 箏 · string ") + juce::String(st + 1)
                       + (up > 0 ? ((bw || sm) ? juce::String(", stopped ") + juce::String(up) + (up == 1 ? " semitone up" : " semitones up")
                                       : juce::String::fromUTF8(u8" pressed up ") + juce::String(up) + (up == 1 ? " semitone (oshide)" : " semitones (oshide)")) : juce::String()),
                       serif(21), kInk, { 32, 186, 640, 28 });
        } else {
            shadowText(utf(sm ? u8"三味線" : bw ? u8"琵琶" : gak ? u8"楽箏" : u8"箏"), sans(44, true), juce::Colour(0xffffd98a), { 30, 134, 560, 52 });
            shadowText(utf(sm ? u8"Shamisen 三味線" : bw ? u8"Biwa 琵琶" : gak ? u8"Gakusō 楽箏" : u8"Koto 箏"), serif(21), kInk, { 32, 186, 560, 28 });
        }
        shadowText(juce::String::fromUTF8(sm ? u8"3 strings on a fretless neck, struck with the bachi · the sawari buzz · pitch wheel slides the note · A = " : bw ? u8"4 strings struck with the bachi · the sawari buzz on its tall frets · pitch wheel presses between frets · A = " : gak ? u8"13 silk strings in hyōjō · pitch wheel presses a string up (oshide) · A = " : u8"13 strings in hirajōshi · pitch wheel presses a string up (oshide) · A = ") + juce::String(proc.apvts.getRawParameterValue("tune")->load(), 1) + " Hz",
                   sans(13), kDim, { 32, 216, 640, 18 });
        card(g, playCard, "Strings");
        card(g, roomCard, "Room and tone");
        card(g, soundCard, sm ? juce::String("How this shamisen is made") : bw ? juce::String("How this biwa is made") : gak ? juce::String::fromUTF8(u8"How this gakusō is made") : juce::String("How this koto is made"));
        g.setColour(kDim); g.setFont(sans(12));
        g.drawFittedText(juce::String::fromUTF8(sm
            ? u8"Rebuilt from 516 strokes of Takahashi Chikuzan's solo Tsugaru Jongara: a weak fundamental under strong 2nd and 3rd partials, the sawari lifting the top, and a fast, dry snap."
            : bw
            ? u8"Rebuilt from 360 bachi strikes in a recorded biwa chant and Etenraku's prelude: a weak fundamental, bright partials, highs that ring on (the sawari buzz) and the bachi's loud strike."
            : gak
            ? u8"Rebuilt from its prelude in a recorded Etenraku (9 plucks, told apart from the biwa by their quieter pick): silk strings, faster-dying partials than the koto, a softer pick."
            : u8"Rebuilt from 479 plucks of a recorded Rokudan: each partial starts at its measured level and dies at the rate measured for its pitch, a little sharp up high like a real string, with the pick's click."),
            juce::Rectangle<int>((int)soundCard.getX() + 16, (int)soundCard.getY() + 40, (int)soundCard.getWidth() - 30, 58), juce::Justification::topLeft, 4);
        g.setColour(kFaint); g.setFont(sans(11.5f));
        g.drawFittedText(juce::String::fromUTF8(u8"Range ") + noteName(spec.lo) + juce::String::fromUTF8(u8"–") + noteName(spec.hi) + ". Ring: how long strings sound after you let go.",
            juce::Rectangle<int>((int)playCard.getX() + 16, (int)playCard.getBottom() - 26, (int)playCard.getWidth() - 30, 18), juce::Justification::centredLeft, 1);
    }
    // ---- court drums
    const std::array<gk::DrumKey, 12>& kit() const { return mode == 10 ? gk::taikoKit() : mode == 11 ? gk::templeKit() : gk::courtKit(); }
    int drumParts() const { return mode == 10 ? 3 : mode == 11 ? 2 : 5; }
    int drumPart(int key) const {
        static const int court[12] = { 0, 0, 1, 1, 1, 2, 2, 3, 4, 3, 1, 2 }, taikoP[12] = { 0, 0, 1, 1, 2, 2, 2, 0, 1, 1, 1, 2 }, templeP[12] = { 0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 1 };
        return (mode == 10 ? taikoP : mode == 11 ? templeP : court)[key % 12];
    }
    void paintDrums(juce::Graphics& g, const StageArt& a, float sx) {
        // every sounding instrument glows; the one just struck brightest
        bool lit[5] = {};
        for (int k = 0; k < 12; k++) if (drumMask >> k & 1) lit[drumPart(k)] = true;
        const int lastPart = drumKey >= 0 ? drumPart(drumKey) : -1;
        for (int p = 0; p < drumParts(); p++) {
            const auto& pa = a.pipe[(size_t)p];
            if (!lit[p] || !pa.overlay.isValid()) continue;
            g.setOpacity(p == lastPart ? 1.0f : 0.5f);
            g.drawImage(pa.overlay, pa.area.toFloat() * sx, juce::RectanglePlacement::stretchToFit);
            g.setOpacity(1);
        }
        paintTopBar(g);
        auto shadowText = [&](const juce::String& t, juce::Font f, juce::Colour c, juce::Rectangle<int> r) {
            g.setFont(f); g.setColour(juce::Colour(0x99000000)); g.drawText(t, r.translated(0, 2), juce::Justification::centredLeft);
            g.setColour(c); g.drawText(t, r, juce::Justification::centredLeft);
        };
        static const char* kanjiCourt[5] = { u8"釣太鼓", u8"鞨鼓", u8"鉦鼓", u8"三ノ鼓", u8"笏拍子" };
        static const char* kanjiTaiko[3] = { u8"大太鼓", u8"長胴太鼓", u8"締太鼓" };
        static const char* kanjiTemple[2] = { u8"梵鐘", u8"りん" };
        const char* const* kanji = mode == 10 ? kanjiTaiko : mode == 11 ? kanjiTemple : kanjiCourt;
        shadowText("Now sounding", sans(13), kDim, { 32, 116, 300, 18 });
        if (drumKey >= 0 && drumMask) {
            shadowText(utf(kanji[lastPart]), sans(44, true), juce::Colour(0xffffd98a), { 30, 134, 560, 52 });
            shadowText(juce::String(kit()[(size_t)drumKey].label), serif(21), kInk, { 32, 186, 640, 28 });
        } else {
            shadowText(utf(mode == 10 ? u8"和太鼓" : mode == 11 ? u8"梵鐘" : u8"打物"), sans(44, true), juce::Colour(0xffffd98a), { 30, 134, 560, 52 });
            shadowText(mode == 10 ? "Festival taiko (wadaiko)" : mode == 11 ? "Temple bells" : "The court drums (uchimono)", serif(21), kInk, { 32, 186, 560, 28 });
        }
        shadowText(juce::String::fromUTF8(u8"Each key is a stroke · keys repeat every octave · hold a roll key to keep it rolling"), sans(13), kDim, { 32, 216, 640, 18 });
        card(g, playCard, mode == 11 ? "Bells" : "Drums");
        card(g, roomCard, "Room and tone");
        card(g, legendCard, "Keys (MPK pads 1-8 = the first eight)");
        g.setFont(sans(11.5f));
        for (int k = 0; k < 12; k++) {
            const auto r = juce::Rectangle<float>(legendCard.getX() + 14 + (k / 6) * 165, legendCard.getY() + 36 + (k % 6) * 14.5f, 162, 14);
            g.setColour(k == drumKey && drumMask ? juce::Colour(0xffffd98a) : kDim);
            g.drawFittedText(noteName(36 + k).dropLastCharacters(1) + "  " + juce::String(kit()[(size_t)k].label), r.toNearestInt(), juce::Justification::centredLeft, 1, 0.65f);
        }
        card(g, soundCard, mode == 11 ? "How these bells are made" : "How these drums are made");
        g.setColour(kDim); g.setFont(sans(12));
        if (mode == 10) g.drawFittedText(juce::String::fromUTF8(u8"The ōdaiko from clean strokes in a live Tampa Taiko recording (band envelopes within 4.7 dB), the shime from its roll there. The nagadō is the ōdaiko's stroke on a smaller drum and the ka a wooden click: no clean recordings of those yet."),
            juce::Rectangle<int>((int)soundCard.getX() + 16, (int)soundCard.getY() + 40, (int)soundCard.getWidth() - 30, 58), juce::Justification::topLeft, 4);
        else if (mode == 11) g.drawFittedText(juce::String::fromUTF8(u8"Three great bells measured stroke by stroke (Tōdai-ji, Kenchō-ji, Sensō-ji): their partials, how fast each dies and how the main ones beat (uneri). The rin from a struck meditation bowl."),
            juce::Rectangle<int>((int)soundCard.getX() + 16, (int)soundCard.getY() + 40, (int)soundCard.getWidth() - 30, 58), juce::Justification::topLeft, 4);
        else g.drawFittedText(juce::String::fromUTF8(u8"Rebuilt from real strokes: the big drum from Ryōō and Nasori (modes that slide down after a hard hit), the shōko from 32 strokes in Nasori, the kakko from Ryōō, the clappers from Kiriake. The san-no-tsuzumi has no clean recording yet: modeled after the kakko."),
            juce::Rectangle<int>((int)soundCard.getX() + 16, (int)soundCard.getY() + 40, (int)soundCard.getWidth() - 30, 58), juce::Justification::topLeft, 4);
        g.setColour(kFaint); g.setFont(sans(11.5f));
        g.drawFittedText("Velocity sets how hard each stroke is: harder is brighter and, on the big drum, slides further.",
            juce::Rectangle<int>((int)playCard.getX() + 16, (int)playCard.getBottom() - 26, (int)playCard.getWidth() - 30, 18), juce::Justification::centredLeft, 1);
    }
    void paintTopBar(juce::Graphics& g) {
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xf00e0805), 0, 0, juce::Colour(0xc00e0805), 0, 100, false));
        g.fillRect(0, 0, kW, 100);
        g.setColour(kLine); g.drawHorizontalLine(100, 0, kW);
        g.setColour(kInk); g.setFont(serif(25));
        g.drawText("GAGAKU ENSEMBLE", 26, 0, 280, 62, juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xffc9a35a)); g.setFont(sans(21));
        g.drawText(utf(u8"雅楽"), 286, 0, 60, 62, juce::Justification::centredLeft);
    }
    void styleTabs(int inst) {
        for (int i = 0; i < tabs.size(); i++) {
            const int t = tabInst[(size_t)i]; auto* b = tabs[i];
            const bool sel = t == inst, live = t >= 0;
            b->setColour(juce::TextButton::buttonColourId, sel ? kLac : live ? juce::Colour(0xee2a1a0e) : juce::Colour(0xcc1a0f08));
            b->setColour(juce::TextButton::textColourOffId, sel ? juce::Colour(0xfffbe9c8) : live ? kInk : kFaint);
            b->repaint();
        }
    }
    void applyMode(int m) {
        mode = m; styleTabs(m);
        const bool sho = m == 0;
        for (auto* c : pads) c->setVisible(sho);
        for (auto* d : dials) d->setVisible(sho);
        const bool strings = m >= 5 && m <= 8, drums = m >= 9;
        for (auto* d : fluteDials) d->setVisible(!sho && !strings && !drums);
        fluteDials[4]->setVisible(!sho && !strings && !drums && m != 3); embaiDial->setVisible(m == 3);
        for (auto* d : stringDials) d->setVisible(strings);
        for (auto* d : drumDials) d->setVisible(drums);
        for (auto* d : roomDials) d->setVisible(!sho);
        turn.setVisible(sho); openBtn.setVisible(sho); reloadBtn.setVisible(sho);
        if (sho) keys.setFlute(false, 0, 127);
        else if (drums) keys.setFlute(true, 36, 47);
        else if (strings) keys.setFlute(true, m == 8 ? gk::shamisen().lo : m == 7 ? gk::biwa().lo : 48, m == 8 ? gk::shamisen().hi : m == 7 ? gk::biwa().hi : m == 6 ? gk::gakuso().hi : gk::koto().hi);
        else { const auto& sp = specFor(m); keys.setFlute(true, sp.lo, sp.hi); }
        hover = -1; content.repaint();
    }
    void sceneDown(const juce::MouseEvent& e) {
        if (mode != 0) return;
        const int p = pipeAtScreen(e.position);
        if (p >= 0 && gk::pipes()[(size_t)p].midi >= 0) { clicked = p; proc.press(0, p, true); }
    }
    void sceneUp() { if (clicked >= 0) proc.press(0, clicked, false); clicked = -1; }
    void sceneHover(const juce::MouseEvent& e) {
        if (mode != 0) return;
        const int p = pipeAtScreen(e.position);
        hoverPt = e.position.toInt();
        if (p != hover) { hover = p; content.setMouseCursor(p >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
        content.repaint();
    }
    int pipeAtScreen(juce::Point<float> pt) const {
        if (pt.x > 820 || pt.y < 100 || pt.y > kH - 152) return -1;
        const float s = art->scene.getWidth() / (float)kW;
        return art->pipeAt((pt * s).toInt());
    }
    void timerCallback() override {
        const int m = proc.instShown.load();
        if (m != mode) applyMode(m);
        breathShown += (proc.pressureNow.load() - breathShown) * 0.3f;
        if (mode >= 9) {
            auto& dr = mode == 10 ? proc.taiko : mode == 11 ? proc.temple : proc.court;
            const uint32_t m2 = dr.soundingMask.load(); const int k = dr.lastKey.load();
            if (m2 != drumMask || k != drumKey) { drumMask = m2; drumKey = k; keys.fluteNote = m2 ? 36 + k : -1; keys.repaint(); content.repaint(); }
            return;
        }
        if (mode >= 5 && mode <= 8) {
            auto& pk = mode == 5 ? proc.koto : mode == 6 ? proc.gaku : mode == 7 ? proc.biwa : proc.sham;
            const uint32_t lo = pk.ringingLo.load(), hi = pk.ringingHi.load(); const int n = pk.lastNote.load();
            if (lo != kotoLo || hi != kotoHi || n != fluteNote) { kotoLo = lo; kotoHi = hi; fluteNote = n; keys.fluteNote = (lo | hi) ? n : -1; keys.repaint(); content.repaint(); }
            return;
        }
        if (mode != 0) {
            const int n = (mode == 1 ? proc.ryu : mode == 2 ? proc.kom : mode == 3 ? proc.hich : proc.shaku).soundingNote.load();
            if (n != fluteNote) { fluteNote = n; keys.fluteNote = n; keys.repaint(); content.repaint(); }
            return;
        }
        const auto h = proc.sho.heldMask.load(), s = proc.sho.soundingMask.load();
        const int c = proc.sho.chordNow.load();
        if (h != held || s != sounding || c != chordShown) {
            held = h; sounding = s; chordShown = c;
            for (auto* pd : pads) { const bool l = pd->index == c; if (l != pd->lit) { pd->lit = l; pd->repaint(); } }
            keys.held = h; keys.repaint();
            content.repaint();
        }
    }

    GagakuProcessor& proc;
    GagakuLook look;
    juce::SharedResourcePointer<ShoArt> art;
    juce::SharedResourcePointer<RyutekiArt> ryuArt;
    juce::SharedResourcePointer<KomabueArt> komaArt;
    juce::SharedResourcePointer<HichirikiArt> hichArt;
    juce::SharedResourcePointer<ShakuhachiArt> shakuArt;
    juce::SharedResourcePointer<KotoArt> kotoArt;
    juce::SharedResourcePointer<GakusoArt> gakuArt;
    juce::SharedResourcePointer<BiwaArt> biwaArt;
    juce::SharedResourcePointer<ShamisenArt> shamArt;
    juce::SharedResourcePointer<DrumArt> drumArt;
    juce::SharedResourcePointer<TaikoArt> taikoArt;
    juce::SharedResourcePointer<TempleArt> templeArt;
    juce::OwnedArray<Knob> drumDials;
    juce::Rectangle<float> legendCard;
    uint32_t drumMask = 0; int drumKey = -1;
    juce::OwnedArray<Knob> stringDials;
    uint32_t kotoLo = 0, kotoHi = 0;
    std::unique_ptr<Knob> embaiDial;
    juce::OwnedArray<Knob> fluteDials, roomDials;
    juce::Rectangle<float> playCard, roomCard;
    std::vector<int> tabInst;
    int mode = 0, fluteNote = -1;
    juce::OwnedArray<juce::TextButton> tabs;
    juce::OwnedArray<ChordPad> pads;
    juce::OwnedArray<Knob> dials;
    Keys keys;
    juce::ToggleButton turn;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> turnAtt;
    juce::TextButton openBtn{ "Open folder" }, reloadBtn{ "Reload" };
    juce::Rectangle<float> chordCard, breathCard, toneCard, soundCard;
    juce::TooltipWindow tips{ this, 500 };
    uint32_t held = 0, sounding = 0; int chordShown = -2;
    int hover = -1, clicked = -1; juce::Point<int> hoverPt;
    float breathShown = 1;
};

juce::AudioProcessorEditor* GagakuProcessor::createEditor() { return new GagakuEditor(*this); }
} // namespace

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GagakuProcessor(); }
