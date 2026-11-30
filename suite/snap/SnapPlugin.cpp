// LGN Snap: transient shaper. Attack brings hits forward or pushes them back; Sustain lengthens or tightens
// what rings after. Level independent, so it reacts the same to quiet and loud hits.
#include "../common/Suite.h"
#include "../dsp/Snap.h"

namespace {
#include "Presets.inc"
using namespace lgn;
using station::ink; using station::dim; using station::faint; using station::hairline;

const juce::Colour kAccent{ 0xffe8c21f };   // brass yellow

class SnapProcessor : public Processor {
public:
    SnapProcessor() : Processor("LGNSnap", layout()) { setPresets(factoryPresets(), presetKeep()); }
    static param::Layout layout() {
        param::Layout l;
        param::add(l, "attack", "Attack", { -100, 100, 1 }, 0, "%", 0);
        param::add(l, "sustain", "Sustain", { -100, 100, 1 }, 0, "%", 0);
        param::addMs(l, "speed", "Speed", 1, 50, 15, 12);
        param::addMs(l, "length", "Length", 40, 1000, 250, 220);
        param::addHz(l, "focus", "Focus", 20, 1000, 20);
        param::addPct(l, "mix", "Mix", 100);
        param::addDb(l, "output", "Output", -24, 12, 0);
        param::addBool(l, "guard", "Clip Guard", true);
        param::addBool(l, "delta", "Delta", false);
        return l;
    }
    SnapParams params() const {
        SnapParams q;
        q.attack = p("attack") / 100.0; q.sustain = p("sustain") / 100.0; q.speedMs = p("speed"); q.lengthMs = p("length");
        q.focusHz = p("focus"); q.mix = p("mix") / 100.0; q.outputDb = p("output"); q.clipGuard = p("guard") > 0.5f; q.delta = p("delta") > 0.5f;
        return q;
    }
    void prepareToPlay(double sr, int) override { dsp.set(params()); dsp.prepare(sr); }
    void processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer&) override {
        juce::ScopedNoDenormals nd;
        const int n = buf.getNumSamples(), ch = juce::jmin(2, getTotalNumInputChannels());
        for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); c++) buf.clear(c, 0, n);
        meterInput(buf, n);
        dsp.set(params());
        float* ptrs[2] = { buf.getWritePointer(0), ch > 1 ? buf.getWritePointer(1) : nullptr };
        for (int o = 0; o < n; o += 64) {   // short slices so the display catches the gain's shape
            const int m = juce::jmin(64, n - o);
            float pk = 0; for (int c = 0; c < ch; c++) pk = juce::jmax(pk, buf.getMagnitude(c, o, m));
            float* part[2] = { ptrs[0] + o, ptrs[1] ? ptrs[1] + o : nullptr };
            dsp.process(part, ch, m);
            const float g = (float)dsp.gainNowDb();
            raise(uiIn, pk); raise(uiUp, g); raise(uiDown, -g);
        }
        meterOutput(buf, n);
    }
    double getTailLengthSeconds() const override { return 0.0; }
    juce::AudioProcessorEditor* createEditor() override;
    std::atomic<float> uiIn{ 0 }, uiUp{ 0 }, uiDown{ 0 };
private:
    static void raise(std::atomic<float>& a, float v) { float o = a.load(); while (v > o && !a.compare_exchange_weak(o, v)) {} }
    SnapDsp dsp;
};

// Scrolling view: the input level in graphite, the gain Snap applies as an accent band around a centre line
// (boosts rise above it, cuts hang below it).
class Shape : public juce::Component {
public:
    static constexpr int kLen = 240;
    Shape() { lvl.fill(-90); up.fill(0); dn.fill(0); }
    void push(float levelDb, float upDb, float downDb) { lvl[(size_t)pos] = levelDb; up[(size_t)pos] = upDb; dn[(size_t)pos] = downDb; pos = (pos + 1) % kLen; repaint(); }
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        station::drawWell(g, r, 8);
        r = r.reduced(12, 12);
        auto top = r.removeFromTop(r.getHeight() * 0.5f); auto bot = r;
        // level, top half
        const float x0 = top.getX(), dx = top.getWidth() / (kLen - 1);
        juce::Path lp; lp.startNewSubPath(x0, top.getBottom());
        for (int k = 0; k < kLen; k++) { const float v = lvl[(size_t)((pos + k) % kLen)]; lp.lineTo(x0 + k * dx, top.getBottom() - top.getHeight() * juce::jlimit(0.0f, 1.0f, (v + 60) / 60)); }
        lp.lineTo(top.getRight(), top.getBottom()); lp.closeSubPath();
        g.setColour(ink.withAlpha(0.16f)); g.fillPath(lp);
        g.setColour(ink.withAlpha(0.45f)); g.strokePath(lp, juce::PathStrokeType(1.0f));
        // gain, bottom half: centre line is 0 dB, +-12 dB to the edges
        const float cy = bot.getCentreY(), half = bot.getHeight() * 0.5f - 2;
        g.setColour(hairline); g.drawHorizontalLine((int)cy, bot.getX(), bot.getRight());
        juce::Path gp; gp.startNewSubPath(x0, cy);
        for (int k = 0; k < kLen; k++) gp.lineTo(x0 + k * dx, cy - half * juce::jlimit(0.0f, 1.0f, up[(size_t)((pos + k) % kLen)] / 12));
        for (int k = kLen - 1; k >= 0; k--) gp.lineTo(x0 + k * dx, cy + half * juce::jlimit(0.0f, 1.0f, dn[(size_t)((pos + k) % kLen)] / 12));
        gp.closeSubPath();
        g.setColour(kAccent.withAlpha(0.45f)); g.fillPath(gp);
        g.setColour(kAccent); g.strokePath(gp, juce::PathStrokeType(1.2f));
        g.setFont(station::mono(9.0f)); g.setColour(faint);
        g.drawText("+12", juce::Rectangle<float>(bot.getRight() - 30, bot.getY(), 30, 12), juce::Justification::centredRight);
        g.drawText("-12", juce::Rectangle<float>(bot.getRight() - 30, bot.getBottom() - 12, 30, 12), juce::Justification::centredRight);
        station::drawCaps(g, "Input", top.withHeight(12), juce::Justification::centredLeft, 8.5f, dim);
        station::drawCaps(g, "Gain applied", bot.withHeight(12), juce::Justification::centredLeft, 8.5f, dim);
    }
private:
    std::array<float, kLen> lvl{}, up{}, dn{}; int pos = 0;
};

class SnapEditor : public Editor {
public:
    explicit SnapEditor(SnapProcessor& p)
        : Editor(p, "Snap", "Transient shaper", kAccent, 960, 600), sp(p),
          attack(p.apvts, "attack", "Attack"), sustain(p.apvts, "sustain", "Sustain"),
          speed(p.apvts, "speed", "Speed"), length(p.apvts, "length", "Length"), focus(p.apvts, "focus", "Focus"),
          mix(p.apvts, "mix", "Mix"), output(p.apvts, "output", "Output"), guard(p.apvts, "guard", "Clip guard"), delta(p.apvts, "delta", "Delta") {
        for (juce::Component* c : std::initializer_list<juce::Component*>{ &shape, &attack, &sustain, &speed, &length, &focus, &mix, &output, &guard, &delta })
            body.addAndMakeVisible(c);
        attack.maxKnob = sustain.maxKnob = 104;
        guard.button.setTooltip("Soft-limits boosted hits so they never pass 0 dBFS");
        delta.button.setTooltip("Hear only what Snap adds or removes");
        focus.slider.setTooltip("Ignore lows when detecting hits: raise it so a sub or 808 doesn't trigger the shaping");
        setReady();
    }
protected:
    void layout(juce::Rectangle<int> r) override {
        auto top = r.removeFromTop(290);
        mainArea = top.removeFromLeft(330); top.removeFromLeft(12); shapeArea = top;
        auto m = mainArea.reduced(14, 12).withTrimmedTop(station::kModuleTitle - 8);
        attack.setBounds(m.removeFromLeft(m.getWidth() / 2)); sustain.setBounds(m);
        shape.setBounds(shapeArea.reduced(14, 12).withTrimmedTop(station::kModuleTitle - 12));
        r.removeFromTop(12); controlsArea = r;
        auto k = r.reduced(16, 12).withTrimmedTop(station::kModuleTitle - 8);
        auto right = k.removeFromRight(180).reduced(0, 20);
        guard.setBounds(right.removeFromTop(30)); right.removeFromTop(14); delta.setBounds(right.removeFromTop(30));
        k.removeFromRight(16);
        const int w = k.getWidth() / 5;
        for (Dial* d : { &speed, &length, &focus, &mix, &output }) d->setBounds(k.removeFromLeft(w));
    }
    void paintBody(juce::Graphics& g) override {
        module(g, mainArea, "Shape", "SN-01");
        module(g, shapeArea, "Envelope", "SN-02");
        module(g, controlsArea, "Detector  /  output", "SN-03");
    }
    void tick() override { shape.push((float)gainToDb(sp.uiIn.exchange(0) + 1e-9), juce::jmax(0.0f, sp.uiUp.exchange(-100)), juce::jmax(0.0f, sp.uiDown.exchange(-100))); }
private:
    SnapProcessor& sp; Shape shape;
    Dial attack, sustain, speed, length, focus, mix, output; Switch guard, delta;
    juce::Rectangle<int> mainArea, shapeArea, controlsArea;
};

juce::AudioProcessorEditor* SnapProcessor::createEditor() { return new SnapEditor(*this); }
} // namespace

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SnapProcessor(); }
