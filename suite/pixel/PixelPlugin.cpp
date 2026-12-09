// LGN Pixel: an 8-bit lead synthesizer (see dsp/Pixel.h for the engine).
// The top of the window is a pixel LCD in console style: the two channels' live waveforms (click to change),
// a pixel scope of the output, the notes playing on a pixel keyboard, and what Chord Lock and the arp are doing.
// Pages: Sound (channels, envelope, console and crush, filter, voice), Motion (chip arpeggio, duty motion,
// frame clock, pitch sweep, vibrato), Play (Chord Lock and the Cascade arpeggiator) and FX.
#include "../common/Suite.h"
#include "../dsp/Pixel.h"
#include <deque>

namespace {
#include "Presets.inc"
using namespace lgn;
using station::ink; using station::dim; using station::faint; using station::hairline;

const juce::Colour kAccent{ 0xffff3fae };   // arcade pink
const juce::Colour kCyan{ 0xff3fd8ff }, kYellow{ 0xffffd23f };

juce::StringArray fromC(const char* const* n, int count) { juce::StringArray a; for (int i = 0; i < count; i++) a.add(n[i]); return a; }
juce::StringArray divNames() { juce::StringArray a; for (auto& d : px::divs()) a.add(d.first); return a; }
juce::StringArray keyNames() { return fromC(noteNames(), 12); }
juce::StringArray scaleNames() { juce::StringArray a; for (int i = 0; i < px::kKeyScales; i++) a.add(scales()[(size_t)i].name); return a; }
const juce::StringArray kDuty{ "Off", "Sweep Up", "Sweep Down", "Ping-Pong", "Random" };
const juce::StringArray kArpModes{ "Off", "Up", "Down", "Up-Down", "Random", "Played" };

void addRate(param::Layout& l, const char* id, const char* name, float lo, float hi, float def) {
    auto attrs = juce::AudioParameterFloatAttributes().withLabel("Hz").withStringFromValueFunction([](float v, int) { return juce::String(v, v < 10 ? 2 : 1) + " Hz"; });
    l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ id, 1 }, name, param::logRange(lo, hi), def, attrs));
}

class PixelProcessor : public Processor {
public:
    PixelProcessor() : Processor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true), "LGNPixel", layout()) {
        setPresets(factoryPresets(), presetKeep());
        for (auto& n : uiNotes) n.store(-1);
    }
    static param::Layout layout() {
        using namespace param;
        Layout l;
        const auto waves = fromC(px::waveNames(), px::waveCount);
        for (int c = 0; c < 2; c++) {
            const std::string pre = c == 0 ? "a" : "b", nm = c == 0 ? "Channel A " : "Channel B ";
            static std::deque<std::string> keep;
            auto id = [&](const char* s) { keep.push_back(pre + s); return keep.back().c_str(); };
            auto name = [&](const char* s) { keep.push_back(nm + s); return keep.back().c_str(); };
            addChoice(l, id("wave"), name("Wave"), waves, c == 0 ? px::pulse50 : px::pulse12);
            addChoice(l, id("oct"), name("Octave"), { "-2", "-1", "0", "+1", "+2" }, 2);
            add(l, id("semi"), name("Semitone"), { -12, 12, 1 }, 0, "st", 0);
            add(l, id("fine"), name("Fine"), { -50, 50, 0.1f }, c == 0 ? 0.0f : 8.0f, "ct", 0);
            addPct(l, id("level"), name("Level"), c == 0 ? 100.0f : 0.0f);
            addChoice(l, id("duty"), name("Duty Motion"), kDuty, 0);
        }
        add(l, "split", "Stereo Split", { -100, 100, 0.1f }, 30, "%", 0);
        // envelope
        add(l, "aa", "Attack", skewRange(0, 5000, 200), 2, "ms", 1);
        add(l, "ad", "Decay", skewRange(1, 10000, 600), 300, "ms", 0);
        addPct(l, "as", "Sustain", 70);
        add(l, "ar", "Release", skewRange(1, 10000, 500), 120, "ms", 0);
        addBool(l, "steps", "4-Bit Volume", true);
        addPct(l, "velamp", "Velocity", 50);
        // motion
        addChoice(l, "tick", "Frame Clock", { "50 Hz", "60 Hz", "120 Hz", "240 Hz" }, 1);
        addBool(l, "framesteps", "Frame Steps", true);
        addChoice(l, "chiparp", "Chip Arp", fromC(px::chipArpNames(), px::kChipArps), 0);
        add(l, "chipspeed", "Chip Arp Speed", { 1, 8, 1 }, 2, "fr", 0);
        addChoice(l, "chipdir", "Chip Arp Direction", { "Up", "Down", "Ping-Pong" }, 0);
        add(l, "dutyspeed", "Duty Speed", { 1, 16, 1 }, 4, "fr", 0);
        add(l, "sweep", "Pitch Sweep", { -48, 48, 0.1f }, 0, "st", 1);
        add(l, "sweeptime", "Sweep Time", skewRange(5, 2000, 150), 80, "ms", 0);
        add(l, "vibdepth", "Vibrato", { 0, 100, 0.1f }, 0, "ct", 0);
        addRate(l, "vibrate", "Vibrato Rate", 0.5f, 14.0f, 5.5f);
        add(l, "vibdelay", "Vibrato Delay", skewRange(0, 2000, 300), 250, "ms", 0);
        // voice
        addChoice(l, "mode", "Voice Mode", { "Poly", "Mono", "Legato" }, 0);
        add(l, "glide", "Glide", skewRange(0, 1000, 150), 60, "ms", 0);
        add(l, "bend", "Bend Range", { 0, 24, 1 }, 2, "st", 0);
        // chord lock and arp
        addChoice(l, "chord", "Chord Lock", fromC(px::chordNames(), px::kChords), 0);
        addChoice(l, "key", "Key", keyNames(), 0);
        addChoice(l, "scale", "Scale", scaleNames(), 1);
        addChoice(l, "voicing", "Voicing", { "Close", "Open", "Wide" }, 0);
        addChoice(l, "arp", "Arp", kArpModes, 0);
        addChoice(l, "arpdiv", "Arp Rate", divNames(), 3);
        addChoice(l, "arpoct", "Arp Octaves", { "1", "2", "3", "4" }, 0);
        add(l, "arpgate", "Arp Gate", skewRange(10, 800, 100), 60, "%", 0);
        addPct(l, "arpswing", "Arp Swing", 0);
        // tone
        addChoice(l, "console", "Console", fromC(px::consoleNames(), 5), 1);
        add(l, "bits", "Bits", { 1, 16, 1 }, 16, "bit", 0);
        addHz(l, "rate", "Sample Rate", 1000, 48000, 48000);
        addChoice(l, "ftype", "Filter", { "Off", "Low", "Band", "High" }, 0);
        addHz(l, "cutoff", "Cutoff", 40, 20000, 8000);
        addPct(l, "res", "Resonance", 15);
        addPct(l, "drive", "Drive", 0);
        // fx
        addPct(l, "twin", "Twin", 0);
        addPct(l, "twindetune", "Twin Detune", 50);
        addPct(l, "echo", "Echo", 0);
        addPct(l, "echofb", "Echo Feedback", 35);
        addChoice(l, "echodiv", "Echo Time", divNames(), 7);
        addBool(l, "echocrush", "Chip Echo", true);
        addBool(l, "pingpong", "Ping-Pong", true);
        addPct(l, "verb", "Reverb", 0);
        addPct(l, "verbsize", "Reverb Size", 40);
        add(l, "width", "Width", { 0, 200, 0.1f }, 100, "%", 0);
        addBool(l, "limiter", "Limiter", true);
        addDb(l, "volume", "Volume", -24, 12, 0);
        return l;
    }
    int ri(const char* id) const { return juce::roundToInt(p(id)); }
    PixelParams params() const {
        PixelParams q;
        auto chan = [&](PxChan& c, const char* pre) {
            const juce::String s(pre);
            c.wave = juce::roundToInt(p((s + "wave").toRawUTF8())); c.octave = juce::roundToInt(p((s + "oct").toRawUTF8())) - 2;
            c.semi = juce::roundToInt(p((s + "semi").toRawUTF8())); c.fine = p((s + "fine").toRawUTF8()); c.level = p((s + "level").toRawUTF8()) / 100.0;
            c.duty = juce::roundToInt(p((s + "duty").toRawUTF8()));
        };
        chan(q.a, "a"); chan(q.b, "b");
        q.split = p("split") / 100.0;
        q.att = p("aa") / 1000.0; q.dec = p("ad") / 1000.0; q.sus = p("as") / 100.0; q.rel = p("ar") / 1000.0; q.steps = p("steps") > 0.5f; q.vel = p("velamp") / 100.0;
        q.tick = ri("tick"); q.frameSteps = p("framesteps") > 0.5f; q.chipArp = ri("chiparp"); q.chipArpSpeed = ri("chipspeed"); q.chipArpDir = ri("chipdir"); q.dutySpeed = ri("dutyspeed");
        q.sweep = p("sweep"); q.sweepTime = p("sweeptime") / 1000.0; q.vibDepth = p("vibdepth") / 100.0; q.vibRate = p("vibrate"); q.vibDelay = p("vibdelay") / 1000.0;
        q.mode = ri("mode"); q.glide = p("glide") / 1000.0; q.bendRange = p("bend");
        q.chord = ri("chord"); q.key = ri("key"); q.scale = ri("scale"); q.voicing = ri("voicing");
        q.arp = ri("arp"); q.arpDiv = ri("arpdiv"); q.arpOct = ri("arpoct") + 1; q.arpGate = p("arpgate") / 100.0; q.arpSwing = p("arpswing") / 100.0;
        q.console = ri("console"); q.bits = p("bits"); q.rateHz = p("rate"); q.fType = ri("ftype"); q.cutoff = p("cutoff"); q.res = p("res") / 100.0; q.drive = p("drive") / 100.0;
        q.twin = p("twin") / 100.0; q.twinDetune = p("twindetune") / 100.0; q.echoMix = p("echo") / 100.0; q.echoFb = p("echofb") / 100.0; q.echoDiv = ri("echodiv");
        q.echoCrush = p("echocrush") > 0.5f; q.pingPong = p("pingpong") > 0.5f; q.verbMix = p("verb") / 100.0; q.verbSize = p("verbsize") / 100.0;
        q.width = p("width") / 100.0; q.limiter = p("limiter") > 0.5f; q.volumeDb = p("volume");
        return q;
    }
    bool isBusesLayoutSupported(const BusesLayout& b) const override {
        const auto out = b.getMainOutputChannelSet();
        return b.inputBuses.isEmpty() && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
    }
    bool acceptsMidi() const override { return true; }
    void prepareToPlay(double sr, int) override { dsp.set(params()); dsp.prepare(sr); }
    void reset() override { dsp.allNotesOff(); }
    void processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) override {
        juce::ScopedNoDenormals nd;
        const int n = buf.getNumSamples();
        buf.clear();
        double bpmNow = 120, ppq = 0; bool playing = false;
        if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) {
            if (auto b = pos->getBpm()) bpmNow = *b;
            playing = pos->getIsPlaying();
            if (auto q = pos->getPpqPosition()) ppq = *q; else playing = false;
        }
        dsp.set(params()); dsp.setTransport(ppq, bpmNow, playing);
        if (buf.getNumChannels() < 2) scratchR.resize((size_t)n);
        float* L = buf.getWritePointer(0); float* R = buf.getNumChannels() > 1 ? buf.getWritePointer(1) : scratchR.data();
        // render between MIDI events so notes land on their sample
        int pos = 0;
        for (const auto m : midi) {
            const int off = juce::jlimit(0, n, m.samplePosition);
            if (off > pos) { dsp.process(L + pos, R + pos, off - pos); pos = off; }
            const auto msg = m.getMessage();
            if (msg.isNoteOn()) { dsp.noteOn(msg.getNoteNumber(), msg.getFloatVelocity()); lastKey.store(msg.getNoteNumber()); }
            else if (msg.isNoteOff()) dsp.noteOff(msg.getNoteNumber());
            else if (msg.isPitchWheel()) dsp.pitchBend((msg.getPitchWheelValue() - 8192) / 8192.0);
            else if (msg.isController() && msg.getControllerNumber() == 1) dsp.modWheel(msg.getControllerValue() / 127.0);
            else if (msg.isAllNotesOff() || msg.isAllSoundOff()) dsp.allNotesOff();
        }
        if (pos < n) dsp.process(L + pos, R + pos, n - pos);
        if (buf.getNumChannels() < 2) for (int i = 0; i < n; i++) L[i] = 0.5f * (L[i] + R[i]);
        for (int i = 0; i < n; i++) { scope[(size_t)scopePos].store(L[i], std::memory_order_relaxed); scopePos = (scopePos + 1) % kScope; }
        scopeHead.store(scopePos);
        const auto v = dsp.view();
        for (int k = 0; k < px::kVoices; k++) uiNotes[(size_t)k].store(k < v.count ? v.notes[k] : -1, std::memory_order_relaxed);
        uiWaveA = v.waveA; uiWaveB = v.waveB; uiEnv = (float)v.env;
        meterOutput(buf, n);
    }
    double getTailLengthSeconds() const override { return 6.0; }
    juce::AudioProcessorEditor* createEditor() override;
    std::vector<int> chordFor(int note) const { PixelDsp d; d.set(params()); return d.expand(note); }

    static constexpr int kScope = 4096;
    std::array<std::atomic<float>, kScope> scope{}; std::atomic<int> scopeHead{ 0 }; int scopePos = 0;
    std::array<std::atomic<int>, px::kVoices> uiNotes{}; std::atomic<int> uiWaveA{ 2 }, uiWaveB{ 0 }, lastKey{ 60 }; std::atomic<float> uiEnv{ 0 };
    int page = 0;
private:
    PixelDsp dsp; std::vector<float> scratchR;
};

// ---------------------------------------------------------------- 5x7 pixel font
const std::map<char, std::array<const char*, 7>>& glyphs() {
    static const std::map<char, std::array<const char*, 7>> g = {
        { 'A', { ".###.", "#...#", "#...#", "#####", "#...#", "#...#", "#...#" } }, { 'B', { "####.", "#...#", "#...#", "####.", "#...#", "#...#", "####." } },
        { 'C', { ".###.", "#...#", "#....", "#....", "#....", "#...#", ".###." } }, { 'D', { "####.", "#...#", "#...#", "#...#", "#...#", "#...#", "####." } },
        { 'E', { "#####", "#....", "#....", "####.", "#....", "#....", "#####" } }, { 'F', { "#####", "#....", "#....", "####.", "#....", "#....", "#...." } },
        { 'G', { ".###.", "#...#", "#....", "#.###", "#...#", "#...#", ".####" } }, { 'H', { "#...#", "#...#", "#...#", "#####", "#...#", "#...#", "#...#" } },
        { 'I', { ".###.", "..#..", "..#..", "..#..", "..#..", "..#..", ".###." } }, { 'J', { "..###", "...#.", "...#.", "...#.", "...#.", "#..#.", ".##.." } },
        { 'K', { "#...#", "#..#.", "#.#..", "##...", "#.#..", "#..#.", "#...#" } }, { 'L', { "#....", "#....", "#....", "#....", "#....", "#....", "#####" } },
        { 'M', { "#...#", "##.##", "#.#.#", "#.#.#", "#...#", "#...#", "#...#" } }, { 'N', { "#...#", "#...#", "##..#", "#.#.#", "#..##", "#...#", "#...#" } },
        { 'O', { ".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###." } }, { 'P', { "####.", "#...#", "#...#", "####.", "#....", "#....", "#...." } },
        { 'Q', { ".###.", "#...#", "#...#", "#...#", "#.#.#", "#..#.", ".##.#" } }, { 'R', { "####.", "#...#", "#...#", "####.", "#.#..", "#..#.", "#...#" } },
        { 'S', { ".####", "#....", "#....", ".###.", "....#", "....#", "####." } }, { 'T', { "#####", "..#..", "..#..", "..#..", "..#..", "..#..", "..#.." } },
        { 'U', { "#...#", "#...#", "#...#", "#...#", "#...#", "#...#", ".###." } }, { 'V', { "#...#", "#...#", "#...#", "#...#", "#...#", ".#.#.", "..#.." } },
        { 'W', { "#...#", "#...#", "#...#", "#.#.#", "#.#.#", "#.#.#", ".#.#." } }, { 'X', { "#...#", "#...#", ".#.#.", "..#..", ".#.#.", "#...#", "#...#" } },
        { 'Y', { "#...#", "#...#", ".#.#.", "..#..", "..#..", "..#..", "..#.." } }, { 'Z', { "#####", "....#", "...#.", "..#..", ".#...", "#....", "#####" } },
        { '0', { ".###.", "#...#", "#..##", "#.#.#", "##..#", "#...#", ".###." } }, { '1', { "..#..", ".##..", "..#..", "..#..", "..#..", "..#..", ".###." } },
        { '2', { ".###.", "#...#", "....#", "...#.", "..#..", ".#...", "#####" } }, { '3', { "####.", "....#", "....#", ".###.", "....#", "....#", "####." } },
        { '4', { "...#.", "..##.", ".#.#.", "#..#.", "#####", "...#.", "...#." } }, { '5', { "#####", "#....", "####.", "....#", "....#", "#...#", ".###." } },
        { '6', { "..##.", ".#...", "#....", "####.", "#...#", "#...#", ".###." } }, { '7', { "#####", "....#", "...#.", "..#..", ".#...", ".#...", ".#..." } },
        { '8', { ".###.", "#...#", "#...#", ".###.", "#...#", "#...#", ".###." } }, { '9', { ".###.", "#...#", "#...#", ".####", "....#", "...#.", ".##.." } },
        { '-', { ".....", ".....", ".....", ".###.", ".....", ".....", "....." } }, { '+', { ".....", "..#..", "..#..", "#####", "..#..", "..#..", "....." } },
        { '/', { "....#", "....#", "...#.", "..#..", ".#...", "#....", "#...." } }, { '.', { ".....", ".....", ".....", ".....", ".....", ".##..", ".##.." } },
        { ':', { ".....", ".##..", ".##..", ".....", ".##..", ".##..", "....." } }, { '#', { ".#.#.", ".#.#.", "#####", ".#.#.", "#####", ".#.#.", ".#.#." } },
        { '%', { "##..#", "##..#", "...#.", "..#..", ".#...", "#..##", "#..##" } }, { '>', { ".#...", "..#..", "...#.", "....#", "...#.", "..#..", ".#..." } },
        { '<', { "...#.", "..#..", ".#...", "#....", ".#...", "..#..", "...#." } }, { '!', { "..#..", "..#..", "..#..", "..#..", "..#..", ".....", "..#.." } },
        { '=', { ".....", ".....", "#####", ".....", "#####", ".....", "....." } },
        { ',', { ".....", ".....", ".....", ".....", ".##..", "..#..", ".#..." } } };
    return g;
}
// Draws text in the pixel font; u is the size of one pixel. Returns the width drawn.
float pixelText(juce::Graphics& g, const juce::String& text, float x, float y, float u, juce::Colour c) {
    const auto& G = glyphs(); float cx = x;
    g.setColour(c);
    for (auto ch : text.toUpperCase()) {
        if (auto it = G.find((char)ch); it != G.end())
            for (int r = 0; r < 7; r++) for (int k = 0; k < 5; k++) if (it->second[(size_t)r][k] == '#') g.fillRect(cx + k * u, y + r * u, u * 0.86f, u * 0.86f);
        cx += 6 * u;
    }
    return cx - x;
}
float pixelWidth(const juce::String& t, float u) { return t.length() * 6 * u; }

// ---------------------------------------------------------------- the pixel LCD
class Screen : public juce::Component, public juce::SettableTooltipClient {
public:
    explicit Screen(PixelProcessor& p) : proc(p) { setTooltip("Click a channel's wave to change it (right-click goes back)"); }
    void paint(juce::Graphics& g) override {
        const auto r = getLocalBounds().toFloat();
        station::drawWell(g, r, 10);
        auto lcd = r.reduced(8);
        g.setColour(juce::Colour(0xff0b0710)); g.fillRoundedRectangle(lcd, 6);
        // the dot grid of an LCD
        g.setColour(juce::Colour(0xff160f1c));
        for (float y = lcd.getY() + 3; y < lcd.getBottom() - 2; y += U) for (float x = lcd.getX() + 3; x < lcd.getRight() - 2; x += U) g.fillRect(x, y, U * 0.86f, U * 0.86f);
        const float x0 = lcd.getX() + 12, y0 = lcd.getY() + 10;
        const float u = 2.0f;
        // channels
        const int wa = proc.uiWaveA.load(), wb = proc.uiWaveB.load();
        chanA = { x0, y0, 250, 70 }; chanB = { x0, y0 + 82, 250, 70 };
        drawChannel(g, chanA, "CH A", wa, proc.p("alevel") > 0.5f, kAccent);
        drawChannel(g, chanB, "CH B", wb, proc.p("blevel") > 0.5f, kCyan);
        // scope
        auto sc = juce::Rectangle<float>(x0 + 272, y0, 290, 152);
        pixelText(g, "OUT", sc.getX(), sc.getY(), u, dimText);
        drawScope(g, sc.withTrimmedTop(20));
        // info column
        const float ix = sc.getRight() + 22;
        float iy = y0;
        auto line = [&](const juce::String& k, const juce::String& v, juce::Colour c) { pixelText(g, k, ix, iy, u, dimText); pixelText(g, v, ix + 76, iy, u, c); iy += 22; };
        const int chord = proc.ri("chord"), arp = proc.ri("arp"), chipA = proc.ri("chiparp"), mode = proc.ri("mode");
        juce::String chordTxt = chord == 0 ? "OFF" : juce::String(px::chordNames()[chord]);
        if (chord >= 12) chordTxt = juce::String(noteNames()[proc.ri("key")]) + " " + juce::String(scales()[(size_t)proc.ri("scale")].name).replace("Pentatonic", "Pent").replace("Harmonic", "Harm") + (chord == 13 ? " 7" : "");
        line("CHORD", chordTxt, chord ? kYellow : dimText);
        line("ARP", arp == 0 ? juce::String("OFF") : kArpModes[arp] + " " + px::divs()[(size_t)proc.ri("arpdiv")].first, arp ? kYellow : dimText);
        line("CHIP", chipA == 0 ? juce::String("OFF") : juce::String(px::chipArpNames()[chipA]), chipA ? kAccent : dimText);
        line("MODE", juce::StringArray{ "POLY", "MONO", "LEGATO" }[juce::jlimit(0, 2, mode)] + (mode > 0 && proc.p("glide") > 1 ? " GLIDE" : ""), kCyan);
        line("CON", juce::String(px::consoleNames()[proc.ri("console")]) + (proc.p("bits") < 15.5f ? " " + juce::String(proc.ri("bits")) + "BIT" : ""), kCyan);
        // pixel keyboard: four octaves from C2
        drawKeys(g, { ix, iy + 4, juce::jmax(80.0f, lcd.getRight() - ix - 14), lcd.getBottom() - iy - 16 });
        // scanlines and a soft glass glare
        g.setColour(juce::Colours::black.withAlpha(0.18f));
        for (float y = lcd.getY(); y < lcd.getBottom(); y += 3) g.fillRect(lcd.getX(), y, lcd.getWidth(), 1.0f);
        g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.05f), lcd.getX(), lcd.getY(), juce::Colours::transparentWhite, lcd.getX(), lcd.getCentreY(), false));
        g.fillRoundedRectangle(lcd, 6);
    }
    void mouseDown(const juce::MouseEvent& e) override {
        const int dir = e.mods.isPopupMenu() || e.mods.isShiftDown() ? -1 : 1;
        for (int c = 0; c < 2; c++) if ((c == 0 ? chanA : chanB).contains(e.position)) {
            auto* prm = proc.apvts.getParameter(c == 0 ? "awave" : "bwave");
            const int cur = proc.ri(c == 0 ? "awave" : "bwave"), next = (cur + dir + px::waveCount) % px::waveCount;
            prm->beginChangeGesture(); prm->setValueNotifyingHost(prm->convertTo0to1((float)next)); prm->endChangeGesture();
            if (c == 1 && proc.p("blevel") < 0.5f) { auto* lv = proc.apvts.getParameter("blevel"); lv->beginChangeGesture(); lv->setValueNotifyingHost(lv->convertTo0to1(60.0f)); lv->endChangeGesture(); }
            repaint();
        }
    }
private:
    void drawChannel(juce::Graphics& g, juce::Rectangle<float> a, const juce::String& name, int wave, bool on, juce::Colour c) {
        const float u = 2.0f;
        const auto col = on ? c : dimText;
        pixelText(g, name, a.getX(), a.getY(), u, col);
        pixelText(g, juce::String(px::waveNames()[juce::jlimit(0, px::waveCount - 1, wave)]), a.getX() + 60, a.getY(), u, on ? juce::Colours::white.withAlpha(0.9f) : dimText);
        auto box = a.withTrimmedTop(22);
        const float cell = 7.0f;   // one wave step is a 7x(rows) pixel column
        const int rows = 6;
        const float bx = box.getX(), by = box.getY(), bh = rows * cell;
        if (px::isNoise(wave)) {
            uint32_t s = 0x5eed + (uint32_t)juce::Time::getMillisecondCounter() / 60;
            for (int k = 0; k < 32; k++) { s = s * 1103515245u + 12345u; const int h = (int)((s >> 16) % rows); g.setColour(col.withAlpha(0.9f)); g.fillRect(bx + k * cell, by + h * cell, cell - 1, cell - 1); }
            return;
        }
        const auto& t = px::tables().t[wave];
        float lo = 9, hi = -9; for (int k = 0; k < 32; k++) { lo = juce::jmin(lo, t[k]); hi = juce::jmax(hi, t[k]); }
        for (int k = 0; k < 32; k++) {
            const int lvl = juce::roundToInt((t[k] - lo) / juce::jmax(0.001f, hi - lo) * (rows - 1));
            const int top = rows - 1 - lvl, mid = rows / 2;
            for (int rr = juce::jmin(top, mid); rr <= juce::jmax(top, mid); rr++) {
                g.setColour(col.withAlpha(rr == top ? 1.0f : 0.35f));
                g.fillRect(bx + k * cell, by + rr * cell, cell - 1, cell - 1);
            }
        }
        g.setColour(col.withAlpha(0.15f)); g.fillRect(bx, by + bh + 3, 32 * cell - 1, 1.0f);
    }
    void drawScope(juce::Graphics& g, juce::Rectangle<float> a) {
        const int head = proc.scopeHead.load(); const int N = PixelProcessor::kScope;
        const int cols = (int)(a.getWidth() / 5), rows = (int)(a.getHeight() / 5);
        const int len = 1024;
        // a rising zero crossing keeps the trace still
        int start = (head - len - 1 + N) % N;
        for (int k = 0; k < 900; k++) { const int i0 = (head - len - 2 - k + 2 * N) % N, i1 = (i0 + 1) % N; if (proc.scope[(size_t)i0].load() < 0 && proc.scope[(size_t)i1].load() >= 0) { start = i1; break; } }
        float pk = 0.05f; for (int k = 0; k < len; k++) pk = juce::jmax(pk, std::abs(proc.scope[(size_t)((start + k) % N)].load()));
        shownPk = juce::jmax(pk, shownPk * 0.9f);
        int prevRow = -1;
        for (int c = 0; c < cols; c++) {
            const float v = proc.scope[(size_t)((start + c * len / cols) % N)].load() / shownPk;
            const int row = juce::jlimit(0, rows - 1, (int)std::round((0.5f - v * 0.45f) * (rows - 1)));
            const int a0 = prevRow < 0 ? row : juce::jmin(row, prevRow), a1 = prevRow < 0 ? row : juce::jmax(row, prevRow);
            for (int rr = a0; rr <= a1; rr++) { g.setColour(kAccent.withAlpha(rr == row ? 1.0f : 0.55f)); g.fillRect(a.getX() + c * 5, a.getY() + rr * 5, 4.0f, 4.0f); }
            prevRow = row;
        }
    }
    void drawKeys(juce::Graphics& g, juce::Rectangle<float> a) {
        bool lit[128] = {};
        for (auto& n : proc.uiNotes) { const int v = n.load(); if (v >= 0 && v < 128) lit[v] = true; }
        const int lo = 36, octs = 4; const int whites = octs * 7 + 1;
        const float w = std::floor(a.getWidth() / whites), h = juce::jmin(a.getHeight() - 22.0f, 40.0f);
        static const int wpc[7] = { 0, 2, 4, 5, 7, 9, 11 };
        juce::StringArray names;
        for (int k = 0; k < whites; k++) {
            const int note = lo + 12 * (k / 7) + wpc[k % 7];
            g.setColour(lit[note] ? kYellow : juce::Colour(0xff3a2f44)); g.fillRect(a.getX() + k * w, a.getY(), w - 2, h);
        }
        for (int k = 0; k < whites - 1; k++) {
            const int pc = wpc[k % 7]; if (pc == 4 || pc == 11) continue;
            const int note = lo + 12 * (k / 7) + pc + 1;
            g.setColour(lit[note] ? kAccent : juce::Colour(0xff0b0710)); g.fillRect(a.getX() + k * w + w * 0.6f, a.getY(), w * 0.8f - 1, h * 0.58f);
        }
        juce::String txt; int count = 0;
        for (int n = 0; n < 128 && count < 6; n++) if (lit[n]) { txt << juce::MidiMessage::getMidiNoteName(n, true, true, 3) << " "; count++; }
        pixelText(g, txt.isEmpty() ? juce::String("PLAY A KEY") : txt.trim(), a.getX(), a.getY() + h + 8, 2.0f, txt.isEmpty() ? dimText : kYellow);
    }
    PixelProcessor& proc; float shownPk = 0.1f; static constexpr float U = 4.0f;
    juce::Colour dimText{ 0xff6b5a78 };
    juce::Rectangle<float> chanA, chanB;
};

// ---------------------------------------------------------------- Chord Lock view: the chord the last key plays
class ChordView : public juce::Component {
public:
    explicit ChordView(PixelProcessor& p) : proc(p) {}
    void paint(juce::Graphics& g) override {
        const auto r = getLocalBounds().toFloat();
        station::drawWell(g, r, 8);
        auto a = r.reduced(12, 10);
        const int key = proc.lastKey.load();
        const auto notes = proc.chordFor(key);
        juce::String t = juce::MidiMessage::getMidiNoteName(key, true, true, 3) + " > ";
        for (int n : notes) t << juce::MidiMessage::getMidiNoteName(n, true, true, 3) << " ";
        pixelText(g, proc.ri("chord") == 0 ? juce::String("CHORD LOCK OFF: ONE KEY, ONE NOTE") : t.trim(), a.getX(), a.getY(), 2.0f, kYellow);
        a.removeFromTop(24);
        a = a.withSizeKeepingCentre(a.getWidth(), juce::jmin(a.getHeight(), 120.0f));
        bool lit[128] = {}; for (int n : notes) if (n >= 0 && n < 128) lit[n] = true;
        int lo = 12 * ((notes.empty() ? key : notes.front()) / 12); lo = juce::jlimit(0, 84, lo);
        const int whites = 22; const float w = a.getWidth() / whites, h = a.getHeight();
        static const int wpc[7] = { 0, 2, 4, 5, 7, 9, 11 };
        for (int k = 0; k < whites; k++) { const int n = lo + 12 * (k / 7) + wpc[k % 7]; g.setColour(lit[n] ? kYellow : juce::Colour(0xff3a2f44)); g.fillRect(a.getX() + k * w, a.getY(), w - 2, h); }
        for (int k = 0; k < whites - 1; k++) { const int pc = wpc[k % 7]; if (pc == 4 || pc == 11) continue; const int n = lo + 12 * (k / 7) + pc + 1;
            g.setColour(lit[n] ? kAccent : juce::Colour(0xff0b0710)); g.fillRect(a.getX() + k * w + w * 0.6f, a.getY(), w * 0.8f - 1, h * 0.58f); }
    }
private:
    PixelProcessor& proc;
};

// ---------------------------------------------------------------- Cascade view: a scrolling pixel roll of what the arp plays
class CascadeView : public juce::Component {
public:
    explicit CascadeView(PixelProcessor& p) : proc(p) { for (auto& c : hist) c.fill(false); }
    void push() {
        auto& col = hist[(size_t)pos]; col.fill(false);
        for (auto& n : proc.uiNotes) { const int v = n.load(); if (v >= 0 && v < 128) col[(size_t)v] = true; }
        pos = (pos + 1) % kLen; repaint();
    }
    void paint(juce::Graphics& g) override {
        const auto r = getLocalBounds().toFloat();
        station::drawWell(g, r, 8);
        auto a = r.reduced(10, 8);
        int lo = 127, hi = 0;
        for (auto& c : hist) for (int n = 0; n < 128; n++) if (c[(size_t)n]) { lo = juce::jmin(lo, n); hi = juce::jmax(hi, n); }
        if (lo > hi) { pixelText(g, "HOLD A CHORD WITH THE ARP ON", a.getX() + 4, a.getCentreY() - 7, 2.0f, juce::Colour(0xff6b5a78)); return; }
        lo = juce::jmax(0, lo - 2); hi = juce::jmin(127, juce::jmax(hi + 2, lo + 12));
        const float cw = a.getWidth() / kLen, rh = a.getHeight() / (hi - lo + 1);
        for (int k = 0; k < kLen; k++) {
            const auto& c = hist[(size_t)((pos + k) % kLen)];
            for (int n = lo; n <= hi; n++) if (c[(size_t)n]) {
                g.setColour((n % 12 == 0 ? kYellow : kAccent).withAlpha(0.45f + 0.55f * k / kLen));
                g.fillRect(a.getX() + k * cw, a.getBottom() - (n - lo + 1) * rh, juce::jmax(1.0f, cw - 1), juce::jmax(1.0f, rh - 1));
            }
        }
    }
private:
    static constexpr int kLen = 120;
    PixelProcessor& proc; std::array<std::array<bool, 128>, kLen> hist{}; int pos = 0;
};

// ---------------------------------------------------------------- page tabs
class Tabs : public juce::Component {
public:
    explicit Tabs(juce::Colour a) : accent(a) {}
    std::function<void(int)> onChange; int current = 0;
    juce::StringArray names{ "Sound", "Motion", "Play", "FX" };
    void paint(juce::Graphics& g) override {
        const auto r = getLocalBounds().toFloat();
        g.setColour(station::well); g.fillRoundedRectangle(r, 8); g.setColour(hairline); g.drawRoundedRectangle(r.reduced(0.5f), 8, 1);
        const float w = r.getWidth() / names.size();
        for (int i = 0; i < names.size(); i++) {
            auto t = juce::Rectangle<float>(r.getX() + i * w, r.getY(), w, r.getHeight()).reduced(3);
            if (i == current) { station::drawPlate(g, t, 6, 0.6f); g.setColour(accent); g.fillRoundedRectangle(t.removeFromBottom(2.5f).reduced(t.getWidth() * 0.3f, 0), 1.2f); }
            station::drawCaps(g, names[i], juce::Rectangle<float>(r.getX() + i * w, r.getY(), w, r.getHeight()), juce::Justification::centred, 10.0f, i == current ? ink : dim);
        }
    }
    void mouseDown(const juce::MouseEvent& e) override {
        const int i = juce::jlimit(0, names.size() - 1, (int)(e.position.x / (getWidth() / (float)names.size())));
        if (i != current) { current = i; repaint(); if (onChange) onChange(i); }
    }
private:
    juce::Colour accent;
};

// ---------------------------------------------------------------- the editor
class PixelEditor : public Editor {
public:
    explicit PixelEditor(PixelProcessor& p) : Editor(p, "Pixel", "8-bit lead synthesizer", kAccent, 1240, 860), pp(p), screen(p), tabs(accent), chordView(p), cascade(p) {
        auto& s = p.apvts;
        auto D = [&](const char* id, const char* label) { dials.push_back(std::make_unique<Dial>(s, id, label, true)); byId[id] = dials.back().get(); return dials.back().get(); };
        auto S = [&](const char* id, juce::StringArray labels = {}) { segs.push_back(std::make_unique<Segments>(s, id, labels)); byId[id] = segs.back().get(); return segs.back().get(); };
        auto C = [&](const char* id, const char* label) { choices.push_back(std::make_unique<Choice>(s, id, label)); byId[id] = choices.back().get(); return choices.back().get(); };
        auto W = [&](const char* id, const char* label) { switches.push_back(std::make_unique<Switch>(s, id, label)); byId[id] = switches.back().get(); return switches.back().get(); };
        // sound
        pageAdd(0, { C("awave", "Wave"), S("aoct"), D("asemi", "Semi"), D("afine", "Fine"), D("alevel", "Level"),
                     C("bwave", "Wave"), S("boct"), D("bsemi", "Semi"), D("bfine", "Fine"), D("blevel", "Level"),
                     D("aa", "Attack"), D("ad", "Decay"), D("as", "Sustain"), D("ar", "Release"), D("velamp", "Velocity"), W("steps", "4-bit volume"),
                     S("console", { "Clean", "NES", "GB", "C64", "Arcade" }), D("bits", "Bits"), D("rate", "Rate"), D("split", "A/B split"),
                     S("ftype"), D("cutoff", "Cutoff"), D("res", "Resonance"), D("drive", "Drive"),
                     S("mode"), D("glide", "Glide"), D("bend", "Bend") });
        // motion
        pageAdd(1, { C("chiparp", "Chord"), S("chipdir"), D("chipspeed", "Speed"),
                     C("aduty", "Channel A"), C("bduty", "Channel B"), D("dutyspeed", "Speed"),
                     S("tick"), W("framesteps", "Step per frame"),
                     D("sweep", "Amount"), D("sweeptime", "Time"),
                     D("vibdepth", "Depth"), D("vibrate", "Rate"), D("vibdelay", "Delay") });
        // play
        pageAdd(2, { C("chord", "Chord"), C("key", "Key"), C("scale", "Scale"), S("voicing"),
                     S("arp"), C("arpdiv", "Rate"), S("arpoct"), D("arpgate", "Gate"), D("arpswing", "Swing") });
        pages[2].push_back(&chordView); body.addChildComponent(chordView);
        pages[2].push_back(&cascade); body.addChildComponent(cascade);
        // fx
        pageAdd(3, { D("twin", "Mix"), D("twindetune", "Detune"),
                     D("echo", "Mix"), D("echofb", "Feedback"), C("echodiv", "Time"), W("echocrush", "Chip echo"), W("pingpong", "Ping-pong"),
                     D("verb", "Mix"), D("verbsize", "Size"), D("width", "Width"), D("volume", "Volume"), W("limiter", "Limiter") });
        body.addAndMakeVisible(screen); body.addAndMakeVisible(tabs);
        mainBits = std::make_unique<Dial>(s, "bits", "Bits"); mainRate = std::make_unique<Dial>(s, "rate", "Rate"); mainGlide = std::make_unique<Dial>(s, "glide", "Glide");
        mainEcho = std::make_unique<Dial>(s, "echo", "Echo"); mainVol = std::make_unique<Dial>(s, "volume", "Volume");
        for (auto* d : mains()) { d->maxKnob = 58; body.addAndMakeVisible(*d); }
        if (auto* e = std::getenv("LGN_PIXEL_PAGE")) pp.page = juce::jlimit(0, 3, juce::String(e).getIntValue());   // for the test snapshots
        tabs.current = pp.page;
        tabs.onChange = [this](int i) { pp.page = i; showPage(); resized(); body.repaint(); };
        showPage();
        setReady();
    }
protected:
    std::array<Dial*, 5> mains() { return { mainBits.get(), mainRate.get(), mainGlide.get(), mainEcho.get(), mainVol.get() }; }
    void pageAdd(int page, std::initializer_list<juce::Component*> cs) { for (auto* c : cs) { pages[(size_t)page].push_back(c); body.addChildComponent(c); } }
    void showPage() { for (int k = 0; k < 4; k++) for (auto* c : pages[(size_t)k]) c->setVisible(k == tabs.current); }
    juce::Component* get(const char* id) { return byId.at(id); }
    void row(juce::Rectangle<int> r, std::initializer_list<const char*> ids) { const int w = r.getWidth() / (int)ids.size(); for (auto* id : ids) get(id)->setBounds(r.removeFromLeft(w)); }
    static juce::Rectangle<int> inner(juce::Rectangle<int> a) { return a.reduced(12, 8).withTrimmedTop(station::kModuleTitle - 10); }
    void label(juce::Rectangle<int>& a, const char* id, const juce::String& text) { labelRects.push_back({ a.removeFromTop(14), text }); get(id)->setBounds(a.removeFromTop(30)); a.removeFromTop(8); }
    void layout(juce::Rectangle<int> r) override {
        mods.clear(); labelRects.clear();
        auto top = r.removeFromTop(196); r.removeFromTop(10);
        auto mainA = top.removeFromRight(330); top.removeFromRight(10);
        screen.setBounds(top); mainArea = mainA;
        {   auto a = mainA.reduced(10, 8).withTrimmedTop(station::kModuleTitle - 8); const int w = a.getWidth() / 5;
            for (auto* d : mains()) d->setBounds(a.removeFromLeft(w)); }
        tabs.setBounds(r.removeFromTop(34).withSizeKeepingCentre(520, 34)); r.removeFromTop(10);
        const int page = tabs.current;
        if (page == 0) {
            auto r1 = r.removeFromTop(r.getHeight() / 2 - 5); r.removeFromTop(10);
            auto ca = r1.removeFromLeft(380); r1.removeFromLeft(10); auto cb = r1.removeFromLeft(380); r1.removeFromLeft(10); auto en = r1;
            for (int c = 0; c < 2; c++) {
                const auto box = c == 0 ? ca : cb; const std::string pre = c == 0 ? "a" : "b";
                mods.push_back({ box, c == 0 ? "Channel A" : "Channel B", c == 0 ? "PX-01" : "PX-02" });
                auto a = inner(box);
                auto t = a.removeFromTop(48); get((pre + "wave").c_str())->setBounds(t.removeFromLeft(170)); t.removeFromLeft(12);
                t.removeFromTop(16); get((pre + "oct").c_str())->setBounds(t.removeFromTop(30));
                a.removeFromTop(6);
                rowS(a, { pre + "semi", pre + "fine", pre + "level" });
            }
            mods.push_back({ en, "Envelope", "PX-03" });
            {   auto a = inner(en); auto sw = a.removeFromTop(24); get("steps")->setBounds(sw.removeFromLeft(150));
                const int h = a.getHeight() / 2; row(a.removeFromTop(h), { "aa", "ad", "velamp" }); row(a.withTrimmedRight(a.getWidth() / 3), { "as", "ar" }); }
            auto co = r.removeFromLeft(470); r.removeFromLeft(10); auto fl = r.removeFromLeft(380); r.removeFromLeft(10); auto vo = r;
            mods.push_back({ co, "Console + Crush", "PX-04" }); mods.push_back({ fl, "Filter", "PX-05" }); mods.push_back({ vo, "Voice", "PX-06" });
            {   auto a = inner(co); label(a, "console", "Console"); row(a, { "bits", "rate", "split" }); }
            {   auto a = inner(fl); label(a, "ftype", "Filter type"); row(a, { "cutoff", "res", "drive" }); }
            {   auto a = inner(vo); label(a, "mode", "Voice mode"); row(a, { "glide", "bend" }); }
        } else if (page == 1) {
            auto r1 = r.removeFromTop(r.getHeight() / 2 - 5); r.removeFromTop(10);
            auto ca = r1.removeFromLeft(440); r1.removeFromLeft(10); auto du = r1.removeFromLeft(440); r1.removeFromLeft(10); auto fr = r1;
            mods.push_back({ ca, "Chip Arpeggio", "PX-07" }); mods.push_back({ du, "Duty Motion", "PX-08" }); mods.push_back({ fr, "Frame Clock", "PX-09" });
            {   auto a = inner(ca); auto t = a.removeFromTop(48); get("chiparp")->setBounds(t.removeFromLeft(180)); t.removeFromLeft(14);
                labelRects.push_back({ t.removeFromTop(16), "Direction" }); get("chipdir")->setBounds(t.removeFromTop(30));
                a.removeFromTop(6); get("chipspeed")->setBounds(a.withSizeKeepingCentre(130, a.getHeight())); }
            {   auto a = inner(du); auto t = a.removeFromTop(48); get("aduty")->setBounds(t.removeFromLeft(t.getWidth() / 2 - 6)); t.removeFromLeft(12); get("bduty")->setBounds(t);
                a.removeFromTop(6); get("dutyspeed")->setBounds(a.withSizeKeepingCentre(130, a.getHeight())); }
            {   auto a = inner(fr); label(a, "tick", "Frames per second"); get("framesteps")->setBounds(a.removeFromTop(26).removeFromLeft(170));
                a.removeFromTop(8); noteRect = a; }
            auto sw = r.removeFromLeft(440); r.removeFromLeft(10); auto vb = r;
            mods.push_back({ sw, "Pitch Sweep", "PX-10" }); mods.push_back({ vb, "Vibrato", "PX-11" });
            row(inner(sw), { "sweep", "sweeptime" });
            {   auto a = inner(vb); row(a.withTrimmedRight(a.getWidth() / 4), { "vibdepth", "vibrate", "vibdelay" }); wheelRect = a.removeFromRight(a.getWidth() / 4); }
        } else if (page == 2) {
            auto r1 = r.removeFromTop(r.getHeight() / 2 - 5); r.removeFromTop(10);
            mods.push_back({ r1, "Chord Lock", "PX-12" });
            {   auto a = inner(r1); auto left = a.removeFromLeft(430); a.removeFromLeft(16);
                auto t = left.removeFromTop(48); get("chord")->setBounds(t.removeFromLeft(200)); t.removeFromLeft(12); get("key")->setBounds(t.removeFromLeft(100)); t.removeFromLeft(12); get("scale")->setBounds(t);
                left.removeFromTop(10); label(left, "voicing", "Voicing");
                chordView.setBounds(a); }
            mods.push_back({ r, "Cascade Arp", "PX-13" });
            {   auto a = inner(r); auto left = a.removeFromLeft(560); a.removeFromLeft(16);
                label(left, "arp", "Arp");
                auto t = left.removeFromTop(48); get("arpdiv")->setBounds(t.removeFromLeft(130)); t.removeFromLeft(14);
                labelRects.push_back({ t.removeFromTop(16), "Octaves" }); get("arpoct")->setBounds(t.removeFromTop(30).withWidth(220));
                left.removeFromTop(4); row(left.withWidth(300), { "arpgate", "arpswing" });
                cascade.setBounds(a); }
        } else {
            auto r1 = r.removeFromTop(r.getHeight() / 2 - 5); r.removeFromTop(10);
            auto tw = r1.removeFromLeft(380); r1.removeFromLeft(10); auto ec = r1;
            mods.push_back({ tw, "Twin", "PX-14" }); mods.push_back({ ec, "Chip Echo", "PX-15" });
            row(inner(tw), { "twin", "twindetune" });
            {   auto a = inner(ec); auto sw = a.removeFromTop(24); get("echocrush")->setBounds(sw.removeFromLeft(140)); sw.removeFromLeft(10); get("pingpong")->setBounds(sw.removeFromLeft(140));
                row(a, { "echo", "echofb", "echodiv" }); get("echodiv")->setBounds(get("echodiv")->getBounds().withSizeKeepingCentre(get("echodiv")->getWidth() - 30, 50)); }
            auto rv = r.removeFromLeft(380); r.removeFromLeft(10); auto out = r;
            mods.push_back({ rv, "Reverb", "PX-16" }); mods.push_back({ out, "Output", "PX-17" });
            row(inner(rv), { "verb", "verbsize" });
            {   auto a = inner(out); auto sw = a.removeFromTop(24); get("limiter")->setBounds(sw.removeFromLeft(120)); row(a, { "width", "volume" }); }
        }
    }
    void rowS(juce::Rectangle<int> r, std::vector<std::string> ids) { const int w = r.getWidth() / (int)ids.size(); for (auto& id : ids) get(id.c_str())->setBounds(r.removeFromLeft(w)); }
    void paintBody(juce::Graphics& g) override {
        module(g, mainArea, "Main", "PX-00");
        for (auto& m : mods) module(g, m.r, m.title, m.code);
        for (auto& l : labelRects) station::drawCaps(g, l.second, l.first.toFloat(), juce::Justification::centredLeft, 8.5f, dim);
        if (tabs.current == 1) {
            auto nr = noteRect.toFloat();
            g.setFont(station::sans(12.0f)); g.setColour(dim);
            g.drawFittedText("Motion moves on this clock, the way console music does: chip arps, duty sweeps and, with steps on, the sweep and vibrato too.", nr.toNearestInt(), juce::Justification::topLeft, 4);
            g.drawFittedText("Mod wheel adds vibrato.", wheelRect.reduced(6, 20), juce::Justification::centred, 3);
        }
    }
    void tick() override {
        screen.repaint();
        if (tabs.current == 2) { chordView.repaint(); cascade.push(); }
        auto fade = [&](const char* id, bool on) { if (auto it = byId.find(id); it != byId.end()) it->second->setAlpha(on ? 1.0f : 0.38f); };
        const int mode = pp.ri("mode");
        fade("glide", mode > 0); mainGlide->setAlpha(mode > 0 ? 1.0f : 0.38f);
        const bool chip = pp.ri("chiparp") > 0; fade("chipdir", chip); fade("chipspeed", chip);
        fade("dutyspeed", (pp.ri("aduty") > 0 && px::isPulse(pp.ri("awave"))) || (pp.ri("bduty") > 0 && px::isPulse(pp.ri("bwave"))));
        fade("aduty", px::isPulse(pp.ri("awave"))); fade("bduty", px::isPulse(pp.ri("bwave")));
        const bool sweep = std::abs(pp.p("sweep")) > 0.05f; fade("sweeptime", sweep);
        const bool vib = pp.p("vibdepth") > 0.5f; fade("vibrate", vib); fade("vibdelay", vib);
        const int chord = pp.ri("chord"); fade("key", chord >= 12); fade("scale", chord >= 12); fade("voicing", chord > 0);
        const bool arp = pp.ri("arp") > 0; for (auto* id : { "arpdiv", "arpoct", "arpgate", "arpswing" }) fade(id, arp);
        const bool flt = pp.ri("ftype") > 0; for (auto* id : { "cutoff", "res" }) fade(id, flt);
        const bool echo = pp.p("echo") > 0.5f; for (auto* id : { "echofb", "echodiv", "echocrush", "pingpong" }) fade(id, echo);
        fade("twindetune", pp.p("twin") > 0.5f); fade("verbsize", pp.p("verb") > 0.5f);
        for (const char* pre : { "a", "b" }) { const bool on = pp.p((juce::String(pre) + "level").toRawUTF8()) > 0.5f; for (auto* s : { "semi", "fine", "oct" }) fade((juce::String(pre) + s).toRawUTF8(), on); }
    }
private:
    struct Mod { juce::Rectangle<int> r; juce::String title, code; };
    PixelProcessor& pp; Screen screen; Tabs tabs; ChordView chordView; CascadeView cascade;
    std::vector<std::unique_ptr<Dial>> dials; std::vector<std::unique_ptr<Segments>> segs; std::vector<std::unique_ptr<Choice>> choices; std::vector<std::unique_ptr<Switch>> switches;
    std::unique_ptr<Dial> mainBits, mainRate, mainGlide, mainEcho, mainVol;
    std::map<std::string, juce::Component*> byId;
    std::array<std::vector<juce::Component*>, 4> pages;
    std::vector<Mod> mods; juce::Rectangle<int> mainArea, noteRect, wheelRect;
    std::vector<std::pair<juce::Rectangle<int>, juce::String>> labelRects;
};

juce::AudioProcessorEditor* PixelProcessor::createEditor() { return new PixelEditor(*this); }
} // namespace

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PixelProcessor(); }
