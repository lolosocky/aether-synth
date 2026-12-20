// LGN Halo: a warm analog-style polysynth for pads, chords and stabs (see dsp/Halo.h for the engine).
// The top of the window shows the output as a glowing scope and the voices that are sounding; under it the
// oscillators, filter, envelopes, LFO, play mode and effects, every control on the panel.
#include "../common/Suite.h"
#include "../dsp/Halo.h"

namespace {
#include "Presets.inc"
using namespace lgn;
using station::ink; using station::dim; using station::faint;

const juce::Colour kAccent{ 0xffb59cf0 };   // soft violet glow

class HaloProcessor : public Processor {
public:
    HaloProcessor() : Processor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true), "LGNHalo", layout()) {
        setPresets(factoryPresets(), presetKeep());
    }
    static param::Layout layout() {
        using namespace param;
        Layout l;
        // oscillators
        add(l, "wave1", "Osc 1 Shape", { 0, 3, 0.01f }, 2, "", 2);
        add(l, "wave2", "Osc 2 Shape", { 0, 3, 0.01f }, 2, "", 2);
        add(l, "pw", "Pulse Width", { 5, 95, 0.1f }, 50, "%", 0);
        addChoice(l, "oct2", "Osc 2 Octave", { "-2", "-1", "0", "+1", "+2" }, 2);
        add(l, "semi2", "Osc 2 Semitones", { -12, 12, 1 }, 0, "st", 0);
        add(l, "detune2", "Osc 2 Detune", { 0, 50, 0.1f }, 7, "ct", 1);
        addPct(l, "mix2", "Osc 2 Level", 50);
        addPct(l, "sub", "Sub", 0);
        addPct(l, "noise", "Noise", 0);
        addChoice(l, "unison", "Unison", { "1", "2", "3", "4" }, 1);
        addPct(l, "spread", "Spread", 35);
        addPct(l, "drift", "Drift", 30);
        // filter
        addChoice(l, "ftype", "Filter Type", { "LP 24", "LP 12", "HP", "BP" }, 0);
        addHz(l, "cutoff", "Cutoff", 40, 18000, 2500);
        addPct(l, "res", "Resonance", 15);
        add(l, "envamt", "Filter Env", { -100, 100, 0.1f }, 30, "%", 0);
        addPct(l, "keytrack", "Key Track", 50);
        addPct(l, "velfilter", "Velocity > Filter", 30);
        addPct(l, "fdrive", "Filter Drive", 20);
        addMs(l, "fa", "Filter Attack", 1, 8000, 5, 300);
        addMs(l, "fd", "Filter Decay", 5, 8000, 600, 600);
        addPct(l, "fs", "Filter Sustain", 40);
        addMs(l, "fr", "Filter Release", 5, 10000, 500, 800);
        // amp
        addMs(l, "aa", "Attack", 1, 8000, 10, 300);
        addMs(l, "ad", "Decay", 5, 8000, 400, 600);
        addPct(l, "as", "Sustain", 85);
        addMs(l, "ar", "Release", 5, 10000, 600, 800);
        addPct(l, "velamp", "Velocity > Level", 50);
        // lfo
        addChoice(l, "lfoshape", "LFO Shape", { "Sine", "Tri", "Saw", "Square", "S&H" }, 0);
        add(l, "lforate", "LFO Rate", { 0.05f, 20, 0.01f, 0.4f }, 4.5f, "Hz", 2);
        addMs(l, "lfodelay", "LFO Delay", 0, 3000, 400, 600);
        addPct(l, "vib", "Vibrato", 0);
        addPct(l, "lfofilter", "LFO > Filter", 0);
        addPct(l, "lfopwm", "LFO > PWM", 0);
        addPct(l, "lfoamp", "LFO > Level", 0);
        // play
        addChoice(l, "mode", "Play Mode", { "Poly", "Mono", "Legato" }, 0);
        addMs(l, "glide", "Glide", 0, 1000, 0, 150);
        add(l, "voices", "Voices", { 1, 16, 1 }, 12, "", 0);
        // fx
        addChoice(l, "chorus", "Chorus", { "Off", "I", "II", "I+II" }, 1);
        addPct(l, "drive", "Drive", 0);
        addPct(l, "delaymix", "Delay", 0);
        addChoice(l, "delaydiv", "Delay Time", { "1/16", "1/8", "1/8 D", "1/4", "1/4 D", "1/2" }, 2);
        addPct(l, "delayfb", "Delay Feedback", 35);
        addPct(l, "verbmix", "Reverb", 15);
        addPct(l, "verbsize", "Reverb Size", 55);
        addPct(l, "width", "Width", 100);
        addDb(l, "volume", "Volume", -30, 12, 0);
        return l;
    }
    bool isBusesLayoutSupported(const BusesLayout& b) const override {
        const auto out = b.getMainOutputChannelSet();
        return b.inputBuses.isEmpty() && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
    }
    bool acceptsMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 8.0; }
    void prepareToPlay(double sr, int maxBlock) override { dsp.set(params(120)); dsp.prepare(sr); scratch.assign((size_t)juce::jmax(4096, maxBlock), 0.0f); }
    void reset() override { dsp.allOff(); }

    HaloParams params(double bpm) const {
        HaloParams h;
        h.wave1 = p("wave1"); h.wave2 = p("wave2"); h.pw = p("pw") / 100.0;
        h.oct2 = juce::roundToInt(p("oct2")) - 2; h.semi2 = p("semi2"); h.detune2 = p("detune2"); h.mix2 = p("mix2") / 100.0;
        h.sub = p("sub") / 100.0; h.noise = p("noise") / 100.0;
        h.unison = juce::roundToInt(p("unison")) + 1; h.spread = p("spread") / 100.0; h.drift = p("drift") / 100.0;
        h.fType = juce::roundToInt(p("ftype")); h.cutoff = p("cutoff"); h.res = p("res") / 100.0; h.envAmt = p("envamt") / 100.0;
        h.keyTrack = p("keytrack") / 100.0; h.velFilter = p("velfilter") / 100.0; h.fDrive = p("fdrive") / 100.0;
        h.fEnv = { p("fa") * 0.001, p("fd") * 0.001, p("fs") / 100.0, p("fr") * 0.001 };
        h.aEnv = { p("aa") * 0.001, p("ad") * 0.001, p("as") / 100.0, p("ar") * 0.001 };
        h.velAmp = p("velamp") / 100.0;
        h.lfoShape = juce::roundToInt(p("lfoshape")); h.lfoHz = p("lforate"); h.lfoDelay = p("lfodelay") * 0.001;
        h.vib = p("vib") / 100.0; h.lfoFilter = p("lfofilter") / 100.0; h.lfoPwm = p("lfopwm") / 100.0; h.lfoAmp = p("lfoamp") / 100.0;
        h.mode = juce::roundToInt(p("mode")); h.glideMs = p("glide"); h.voices = juce::roundToInt(p("voices"));
        h.chorus = juce::roundToInt(p("chorus")); h.drive = p("drive") / 100.0; h.delayMix = p("delaymix") / 100.0 * 0.6; h.delayFb = p("delayfb") / 100.0 * 0.9;
        static const double beats[] = { 0.25, 0.5, 0.75, 1.0, 1.5, 2.0 };
        h.delayMs = 60000.0 / juce::jlimit(40.0, 300.0, bpm) * beats[juce::jlimit(0, 5, juce::roundToInt(p("delaydiv")))];
        h.verbMix = p("verbmix") / 100.0 * 0.5; h.verbSize = p("verbsize") / 100.0; h.width = p("width") / 100.0; h.volumeDb = p("volume");
        return h;
    }

    void processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) override {
        juce::ScopedNoDenormals nd;
        const int n = buf.getNumSamples();
        buf.clear();
        double bpm = 120;
        if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) if (auto b = pos->getBpm()) bpm = *b;
        dsp.set(params(bpm));
        float* L = buf.getWritePointer(0); float* R = buf.getNumChannels() > 1 ? buf.getWritePointer(1) : nullptr;
        if (scratch.size() < (size_t)n) scratch.resize((size_t)n);
        float* RR = R ? R : scratch.data();
        int pos = 0;
        auto render = [&](int upto) { if (upto > pos) { dsp.process(L + pos, RR + pos, upto - pos, bpm); pos = upto; } };
        for (const auto m : midi) {
            const auto msg = m.getMessage();
            render(juce::jlimit(0, n, m.samplePosition));
            if (msg.isNoteOn()) dsp.noteOn(msg.getNoteNumber(), msg.getFloatVelocity());
            else if (msg.isNoteOff()) dsp.noteOff(msg.getNoteNumber());
            else if (msg.isPitchWheel()) dsp.setBend((msg.getPitchWheelValue() - 8192) / 8192.0 * 2.0);
            else if (msg.isController()) {
                const int cc = msg.getControllerNumber(); const double v = msg.getControllerValue() / 127.0;
                if (cc == 1) dsp.setWheel(v);
                else if (cc == 64) dsp.setPedal(v >= 0.5);
                else if (cc == 120 || cc == 123) dsp.allOff();
            } else if (msg.isAllNotesOff() || msg.isAllSoundOff()) dsp.allOff();
        }
        render(n);
        if (!R) for (int i = 0; i < n; i++) L[i] = 0.5f * (L[i] + RR[i]);
        dsp.sounding(keys);
        for (int k = 0; k < 128; k++) uiKeys[(size_t)k].store(keys[(size_t)k], std::memory_order_relaxed);
        uiVoices.store(dsp.activeVoices(), std::memory_order_relaxed);
        meterOutput(buf, n);
    }
    juce::AudioProcessorEditor* createEditor() override;
    std::array<std::atomic<float>, 128> uiKeys{};
    std::atomic<int> uiVoices{ 0 };
private:
    HaloDsp dsp; std::vector<float> scratch; std::array<float, 128> keys{};
};

// ------------------------------------------------------------------ the glow: a scope of the output and the voices
class Glow : public juce::Component {
public:
    explicit Glow(HaloProcessor& p) : proc(p) {}
    void tick() { proc.scopeOut.latest(wave.data(), (int)wave.size()); repaint(); }
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        station::drawWell(g, r, 10);
        r = r.reduced(12, 10);
        auto keysR = r.removeFromBottom(34); r.removeFromBottom(6);
        // a slow trigger: start at a rising zero crossing so a held chord stands still
        int start = 0; for (int i = 1; i < (int)wave.size() - 900; i++) if (wave[(size_t)i - 1] <= 0 && wave[(size_t)i] > 0) { start = i; break; }
        const int len = 900;
        float pk = 0.05f; for (int i = 0; i < len; i++) pk = juce::jmax(pk, std::abs(wave[(size_t)(start + i)]));
        juce::Path path;
        for (int i = 0; i < len; i++) {
            const float x = r.getX() + r.getWidth() * i / (len - 1), y = r.getCentreY() - wave[(size_t)(start + i)] / pk * r.getHeight() * 0.42f;
            if (i == 0) path.startNewSubPath(x, y); else path.lineTo(x, y);
        }
        for (int k = 4; k >= 1; k--) { g.setColour(kAccent.withAlpha(0.06f * (5 - k))); g.strokePath(path, juce::PathStrokeType(2.0f + k * 3.0f, juce::PathStrokeType::curved)); }
        g.setColour(kAccent.brighter(0.4f)); g.strokePath(path, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved));
        g.setFont(station::mono(9.5f)); g.setColour(faint);
        g.drawText(juce::String(proc.uiVoices.load()) + " VOICES", r.removeFromTop(14), juce::Justification::topRight);
        // the keys sounding, as glowing dots along five octaves
        const int lo = 24, hi = 108;
        for (int k = lo; k <= hi; k++) {
            const float x = keysR.getX() + keysR.getWidth() * (k - lo) / (float)(hi - lo), lit = proc.uiKeys[(size_t)k].load();
            const bool blk = (k % 12 == 1 || k % 12 == 3 || k % 12 == 6 || k % 12 == 8 || k % 12 == 10);
            g.setColour((blk ? ink.withAlpha(0.12f) : ink.withAlpha(0.22f)));
            g.fillEllipse(x - 2, keysR.getCentreY() - 2 + (blk ? -6 : 4), 4, 4);
            if (lit > 0.01f) {
                g.setColour(kAccent.withAlpha(0.25f * lit)); g.fillEllipse(x - 9, keysR.getCentreY() - 9 + (blk ? -6 : 4), 18, 18);
                g.setColour(kAccent.withAlpha(0.5f + 0.5f * lit)); g.fillEllipse(x - 4, keysR.getCentreY() - 4 + (blk ? -6 : 4), 8, 8);
            }
        }
    }
private:
    HaloProcessor& proc; std::array<float, 4096> wave{};
};

// ------------------------------------------------------------------ editor
class HaloEditor : public Editor {
public:
    explicit HaloEditor(HaloProcessor& p) : Editor(p, "Halo", "Warm polysynth", kAccent, 1180, 900), glow(p),
        unison(p.apvts, "unison", { "Unison 1", "2", "3", "4" }), oct2(p.apvts, "oct2", { "Osc 2  -2", "-1", "0", "+1", "+2 oct" }), ftype(p.apvts, "ftype"), lfoshape(p.apvts, "lfoshape"), mode(p.apvts, "mode"), chorus(p.apvts, "chorus", { "No chorus", "Chorus I", "II", "I+II" }), delaydiv(p.apvts, "delaydiv") {
        auto mk = [&](std::vector<std::unique_ptr<Dial>>& v, std::initializer_list<std::pair<const char*, const char*>> ids) { for (auto& [id, lab] : ids) { v.push_back(std::make_unique<Dial>(p.apvts, id, lab, true)); body.addAndMakeVisible(*v.back()); } };
        mk(osc, { { "wave1", "Shape 1" }, { "wave2", "Shape 2" }, { "semi2", "Semi 2" }, { "detune2", "Detune" }, { "mix2", "Osc 2" }, { "pw", "Pulse W" }, { "sub", "Sub" }, { "noise", "Noise" }, { "spread", "Spread" }, { "drift", "Drift" } });
        mk(filt, { { "cutoff", "Cutoff" }, { "res", "Reso" }, { "envamt", "Env" }, { "keytrack", "Key" }, { "velfilter", "Vel" }, { "fdrive", "Drive" } });
        mk(fenv, { { "fa", "A" }, { "fd", "D" }, { "fs", "S" }, { "fr", "R" } });
        mk(aenv, { { "aa", "A" }, { "ad", "D" }, { "as", "S" }, { "ar", "R" }, { "velamp", "Vel" } });
        mk(lfo, { { "lforate", "Rate" }, { "lfodelay", "Delay" }, { "vib", "Vibrato" }, { "lfofilter", "Filter" }, { "lfopwm", "PWM" }, { "lfoamp", "Level" } });
        mk(play, { { "glide", "Glide" }, { "voices", "Voices" } });
        mk(fx, { { "drive", "Drive" }, { "delaymix", "Delay" }, { "delayfb", "Feedback" }, { "verbmix", "Reverb" }, { "verbsize", "Size" }, { "width", "Width" }, { "volume", "Volume" } });
        for (juce::Component* c : std::initializer_list<juce::Component*>{ &glow, &unison, &oct2, &ftype, &lfoshape, &mode, &chorus, &delaydiv }) body.addAndMakeVisible(c);
        setReady();
    }
protected:
    void layout(juce::Rectangle<int> r) override {
        const int gap = 12;
        auto top = r.removeFromTop(220);
        glowArea = top.removeFromLeft(top.getWidth() * 34 / 100); top.removeFromLeft(gap); oscArea = top;
        glow.setBounds(glowArea.reduced(12, 10).withTrimmedTop(station::kModuleTitle - 10));
        {
            auto a = oscArea.reduced(14, 10).withTrimmedTop(station::kModuleTitle - 8);
            auto seg = a.removeFromTop(30); oct2.setBounds(seg.removeFromLeft(seg.getWidth() / 2 - 6)); seg.removeFromLeft(12); unison.setBounds(seg);
            a.removeFromTop(4);
            rowOf(a, osc, 2);
        }
        r.removeFromTop(gap);
        auto mid = r.removeFromTop(250);
        filtArea = mid.removeFromLeft(mid.getWidth() * 40 / 100); mid.removeFromLeft(gap);
        fenvArea = mid.removeFromLeft(mid.getWidth() * 45 / 100); mid.removeFromLeft(gap); aenvArea = mid;
        { auto a = filtArea.reduced(14, 10).withTrimmedTop(station::kModuleTitle - 8); ftype.setBounds(a.removeFromTop(30)); a.removeFromTop(4); rowOf(a, filt, 2); }
        { auto a = fenvArea.reduced(14, 10).withTrimmedTop(station::kModuleTitle - 8); a.removeFromTop(34); rowOf(a, fenv, 1); }
        { auto a = aenvArea.reduced(14, 10).withTrimmedTop(station::kModuleTitle - 8); a.removeFromTop(34); rowOf(a, aenv, 1); }
        r.removeFromTop(gap);
        lfoArea = r.removeFromLeft(r.getWidth() * 36 / 100); r.removeFromLeft(gap);
        playArea = r.removeFromLeft(r.getWidth() * 26 / 100); r.removeFromLeft(gap); fxArea = r;
        { auto a = lfoArea.reduced(14, 10).withTrimmedTop(station::kModuleTitle - 8); lfoshape.setBounds(a.removeFromTop(30)); a.removeFromTop(4); rowOf(a, lfo, 2); }
        { auto a = playArea.reduced(14, 10).withTrimmedTop(station::kModuleTitle - 8); mode.setBounds(a.removeFromTop(30)); a.removeFromTop(4); rowOf(a, play, 1); }
        { auto a = fxArea.reduced(14, 10).withTrimmedTop(station::kModuleTitle - 8); auto s = a.removeFromTop(30); chorus.setBounds(s.removeFromLeft(s.getWidth() / 2 - 6)); s.removeFromLeft(12); delaydiv.setBounds(s); a.removeFromTop(4); rowOf(a, fx, 2); }
    }
    void paintBody(juce::Graphics& g) override {
        module(g, glowArea, "Glow", "HL-01");
        module(g, oscArea, "Oscillators", "HL-02");
        module(g, filtArea, "Filter", "HL-03");
        module(g, fenvArea, "Filter envelope", "HL-04");
        module(g, aenvArea, "Amp envelope", "HL-05");
        module(g, lfoArea, "LFO", "HL-06");
        module(g, playArea, "Play", "HL-07");
        module(g, fxArea, "Effects", "HL-08");
        drawEnv(g, fenvArea, "fa", "fd", "fs", "fr");
        drawEnv(g, aenvArea, "aa", "ad", "as", "ar");
    }
    void tick() override { glow.tick(); body.repaint(fenvArea); body.repaint(aenvArea); }
private:
    void rowOf(juce::Rectangle<int> a, std::vector<std::unique_ptr<Dial>>& v, int rows) {
        const int per = ((int)v.size() + rows - 1) / rows;
        const int h = a.getHeight() / rows;
        for (int rr = 0; rr < rows; rr++) {
            auto row = a.removeFromTop(h);
            const int cnt = std::min(per, (int)v.size() - rr * per), w = row.getWidth() / juce::jmax(1, per);
            for (int i = 0; i < cnt; i++) { auto& d = v[(size_t)(rr * per + i)]; d->setBounds(row.removeFromLeft(w)); d->maxKnob = 44; }
        }
    }
    // a small drawing of the envelope's shape above its knobs
    void drawEnv(juce::Graphics& g, juce::Rectangle<int> area, const char* a, const char* d, const char* s, const char* r) {
        auto& pr = static_cast<HaloProcessor&>(processor);
        auto b = area.reduced(18, 10).withTrimmedTop(station::kModuleTitle - 6).removeFromTop(30).toFloat();
        const double A = pr.p(a), D = pr.p(d), S = pr.p(s) / 100.0, R = pr.p(r);
        const double total = A + D + 400 + R; auto X = [&](double t) { return b.getX() + (float)(t / total) * b.getWidth(); };
        juce::Path pth; pth.startNewSubPath(X(0), b.getBottom()); pth.lineTo(X(A), b.getY()); pth.lineTo(X(A + D), b.getBottom() - (float)S * b.getHeight());
        pth.lineTo(X(A + D + 400), b.getBottom() - (float)S * b.getHeight()); pth.lineTo(X(total), b.getBottom());
        g.setColour(kAccent.withAlpha(0.15f)); juce::Path f(pth); f.closeSubPath(); g.fillPath(f);
        g.setColour(kAccent.withAlpha(0.8f)); g.strokePath(pth, juce::PathStrokeType(1.5f));
    }
    Glow glow;
    std::vector<std::unique_ptr<Dial>> osc, filt, fenv, aenv, lfo, play, fx;
    Segments unison, oct2, ftype, lfoshape, mode, chorus, delaydiv;
    juce::Rectangle<int> glowArea, oscArea, filtArea, fenvArea, aenvArea, lfoArea, playArea, fxArea;
};

juce::AudioProcessorEditor* HaloProcessor::createEditor() { return new HaloEditor(*this); }
} // namespace

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HaloProcessor(); }
