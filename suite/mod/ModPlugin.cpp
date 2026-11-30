// LGN Mod: chorus, flanger, phaser and vibrato in one, with tempo sync.
#include "../common/Suite.h"
#include "../dsp/Mod.h"

namespace {
#include "Presets.inc"
using namespace lgn;
using station::ink; using station::dim; using station::faint; using station::hairline;

const juce::Colour kAccent{ 0xff2fc9a8 };   // sea green
// tempo divisions, in beats per LFO cycle
const char* const kDivNames[] = { "4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/8", "1/16", "1/2T", "1/4T", "1/8T", "1/2D", "1/4D" };
const double kDivBeats[] = { 16, 8, 4, 2, 1, 0.5, 0.25, 4.0 / 3, 2.0 / 3, 1.0 / 3, 3, 1.5 };

class ModProcessor : public Processor {
public:
    ModProcessor() : Processor("LGNMod", layout()) { setPresets(factoryPresets(), presetKeep()); }
    static param::Layout layout() {
        param::Layout l;
        param::addChoice(l, "mode", "Mode", { "Chorus", "Flanger", "Phaser", "Vibrato" }, 0);
        param::add(l, "rate", "Rate", param::logRange(0.02f, 10.0f), 0.6f, "Hz", 2);
        param::addBool(l, "sync", "Sync", false);
        param::addChoice(l, "div", "Division", juce::StringArray(kDivNames, 12), 2);
        param::addPct(l, "depth", "Depth", 50);
        param::add(l, "feedback", "Feedback", { -95, 95, 1 }, 0, "%", 0);
        param::add(l, "spread", "Spread", { 0, 180, 1 }, 90, "deg", 0);
        param::addChoice(l, "voices", "Voices", { "1", "2", "3", "4" }, 1);
        param::addChoice(l, "stages", "Stages", { "2", "4", "6", "8", "10", "12" }, 2);
        param::addMs(l, "delay", "Delay", 5, 30, 12, 12);
        param::addHz(l, "tone", "Tone", 1000, 20000, 18000);
        param::addPct(l, "mix", "Mix", 50);
        param::addDb(l, "output", "Output", -24, 12, 0);
        return l;
    }
    ModParams params() const {
        ModParams q;
        q.mode = (ModMode)juce::roundToInt(p("mode"));
        q.rateHz = p("rate");
        if (p("sync") > 0.5f) q.rateHz = bpm / 60.0 / kDivBeats[juce::jlimit(0, 11, juce::roundToInt(p("div")))];
        q.depth = p("depth") / 100.0; q.feedback = p("feedback") / 100.0; q.spreadDeg = p("spread");
        q.voices = 1 + juce::roundToInt(p("voices")); q.stages = 2 + 2 * juce::roundToInt(p("stages"));
        q.delayMs = p("delay"); q.toneHz = p("tone"); q.mix = p("mix") / 100.0; q.outputDb = p("output");
        return q;
    }
    void prepareToPlay(double sr, int) override { dsp.set(params()); dsp.prepare(sr); }
    void processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer&) override {
        juce::ScopedNoDenormals nd;
        const int n = buf.getNumSamples(), ch = juce::jmin(2, getTotalNumInputChannels());
        for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); c++) buf.clear(c, 0, n);
        if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) if (auto b = pos->getBpm()) bpm = juce::jlimit(20.0, 400.0, *b);
        meterInput(buf, n);
        dsp.set(params());
        float* ptrs[2] = { buf.getWritePointer(0), ch > 1 ? buf.getWritePointer(1) : nullptr };
        dsp.process(ptrs, ch, n);
        phase.store((float)dsp.lfoPhase());
        meterOutput(buf, n);
    }
    double getTailLengthSeconds() const override { return 1.0; }
    juce::AudioProcessorEditor* createEditor() override;
    std::atomic<float> phase{ 0 };
private:
    ModDsp dsp; double bpm = 120;
};

// One LFO cycle, drawn for the current mode, with the left and right positions marked.
class Lfo : public juce::Component {
public:
    explicit Lfo(ModProcessor& p) : proc(p) {}
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        station::drawWell(g, r, 8);
        r = r.reduced(14, 18);
        const int mode = juce::roundToInt(proc.p("mode"));
        const float depth = proc.p("depth") / 100.0f, spread = proc.p("spread") / 360.0f;
        auto wave = [&](float ph) { ph -= std::floor(ph); return mode == 1 ? (ph < 0.5f ? 4 * ph - 1 : 3 - 4 * ph) : std::sin(juce::MathConstants<float>::twoPi * ph); };
        auto Y = [&](float v) { return r.getCentreY() - v * r.getHeight() * 0.5f * (0.15f + 0.85f * depth); };
        g.setColour(hairline); g.drawHorizontalLine((int)r.getCentreY(), r.getX(), r.getRight());
        auto draw = [&](float off, juce::Colour c, float w) {
            juce::Path pth;
            for (int k = 0; k <= 200; k++) { const float x = r.getX() + r.getWidth() * k / 200.0f, v = wave(k / 200.0f + off); if (k == 0) pth.startNewSubPath(x, Y(v)); else pth.lineTo(x, Y(v)); }
            g.setColour(c); g.strokePath(pth, juce::PathStrokeType(w));
        };
        const int voices = mode == 0 ? 1 + juce::roundToInt(proc.p("voices")) : 1;
        for (int v = 1; v < voices; v++) draw((float)v / voices, kAccent.withAlpha(0.25f), 1.0f);
        draw(0, kAccent, 1.8f);
        const float ph = proc.phase.load();
        for (int c = 0; c < 2; c++) {
            const float pp = ph + (c ? (mode == 0 ? spread / voices : spread) : 0.0f), fx = pp - std::floor(pp);
            const juce::Point<float> dot(r.getX() + r.getWidth() * fx, Y(wave(fx)));
            station::drawGlow(g, juce::Rectangle<float>(10, 10).withCentre(dot), 5, kAccent, 0.8f);
            g.setColour(c ? ink : juce::Colours::white); g.fillEllipse(juce::Rectangle<float>(7, 7).withCentre(dot));
            station::drawCaps(g, c ? "R" : "L", juce::Rectangle<float>(14, 12).withCentre(dot.translated(0, -13)), juce::Justification::centred, 8.0f, dim);
        }
        const juce::String names[] = { "Chorus", "Flanger", "Phaser", "Vibrato" };
        station::drawCaps(g, names[juce::jlimit(0, 3, mode)] + "  LFO", getLocalBounds().toFloat().reduced(14, 6).withHeight(12), juce::Justification::centredLeft, 8.5f, dim);
    }
private:
    ModProcessor& proc;
};

class ModEditor : public Editor {
public:
    explicit ModEditor(ModProcessor& p)
        : Editor(p, "Mod", "Chorus  /  flanger  /  phaser  /  vibrato", kAccent, 1040, 620), mp(p), lfo(p),
          mode(p.apvts, "mode"), rate(p.apvts, "rate", "Rate"), depth(p.apvts, "depth", "Depth"), feedback(p.apvts, "feedback", "Feedback"),
          spread(p.apvts, "spread", "Spread"), delay(p.apvts, "delay", "Delay"), tone(p.apvts, "tone", "Tone"), mix(p.apvts, "mix", "Mix"),
          output(p.apvts, "output", "Output"), sync(p.apvts, "sync", "Tempo sync"), div(p.apvts, "div", "Division"),
          voices(p.apvts, "voices", "Voices"), stages(p.apvts, "stages", "Phaser stages") {
        for (juce::Component* c : std::initializer_list<juce::Component*>{ &lfo, &mode, &rate, &depth, &feedback, &spread, &delay, &tone, &mix, &output, &sync, &div, &voices, &stages })
            body.addAndMakeVisible(c);
        sync.button.setTooltip("Lock the rate to the project tempo");
        feedback.slider.setTooltip("Flanger and phaser: positive and negative feedback give different resonances");
        delay.slider.setTooltip("Chorus centre delay");
        setReady();
    }
protected:
    void layout(juce::Rectangle<int> r) override {
        auto top = r.removeFromTop(280);
        auto left = top.removeFromLeft(300); modeArea = left; top.removeFromLeft(12); lfoArea = top;
        auto m = left.reduced(16, 12).withTrimmedTop(station::kModuleTitle - 8);
        segArea = m.removeFromTop(48); mode.setBounds(segArea.withTrimmedTop(14));
        m.removeFromTop(10);
        sync.setBounds(m.removeFromTop(30)); m.removeFromTop(8);
        div.setBounds(m.removeFromTop(52)); m.removeFromTop(6);
        auto row = m.removeFromTop(52); voices.setBounds(row.removeFromLeft(row.getWidth() / 2 - 4)); row.removeFromLeft(8); stages.setBounds(row);
        lfo.setBounds(lfoArea.reduced(14, 12).withTrimmedTop(station::kModuleTitle - 12));
        r.removeFromTop(12); controlsArea = r;
        auto k = r.reduced(16, 12).withTrimmedTop(station::kModuleTitle - 8);
        const int w = k.getWidth() / 8;
        for (Dial* d : { &rate, &depth, &feedback, &spread, &delay, &tone, &mix, &output }) d->setBounds(k.removeFromLeft(w));
    }
    void paintBody(juce::Graphics& g) override {
        module(g, modeArea, "Mode", "MD-01");
        module(g, lfoArea, "Motion", "MD-02");
        module(g, controlsArea, "Controls", "MD-03");
        station::drawCaps(g, "Effect", segArea.withHeight(12).toFloat().translated(2, 0), juce::Justification::centredLeft, 8.5f, dim);
    }
    void tick() override {
        lfo.repaint();
        const bool synced = mp.p("sync") > 0.5f; rate.setEnabled(!synced); div.setEnabled(synced);
        const int m = juce::roundToInt(mp.p("mode"));
        voices.setEnabled(m == 0); delay.setEnabled(m == 0); stages.setEnabled(m == 2); feedback.setEnabled(m == 1 || m == 2);
    }
private:
    ModProcessor& mp; Lfo lfo; Segments mode;
    Dial rate, depth, feedback, spread, delay, tone, mix, output; Switch sync; Choice div, voices, stages;
    juce::Rectangle<int> modeArea, lfoArea, controlsArea, segArea;
};

juce::AudioProcessorEditor* ModProcessor::createEditor() { return new ModEditor(*this); }
} // namespace

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ModProcessor(); }
