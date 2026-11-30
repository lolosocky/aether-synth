// LGN Width: stereo imager and channel utility. Width, mono bass, balance, phase flips, swap, channel modes,
// with a vectorscope and correlation meter to check mono compatibility.
#include "../common/Suite.h"
#include "../dsp/Width.h"

namespace {
#include "Presets.inc"
using namespace lgn;
using station::ink; using station::dim; using station::faint; using station::hairline;

const juce::Colour kAccent{ 0xff9b6cf0 };   // violet

class WidthProcessor : public Processor {
public:
    WidthProcessor() : Processor("LGNWidth", layout()) { setPresets(factoryPresets(), presetKeep()); }
    static param::Layout layout() {
        param::Layout l;
        param::add(l, "width", "Width", { 0, 200, 1 }, 100, "%", 0);
        param::addBool(l, "monobass", "Mono Bass", false);
        param::addHz(l, "monohz", "Mono Below", 40, 500, 120);
        param::add(l, "balance", "Balance", { -100, 100, 1 }, 0, "%", 0);
        param::addDb(l, "gain", "Gain", -24, 12, 0);
        param::addBool(l, "flipl", "Flip L", false);
        param::addBool(l, "flipr", "Flip R", false);
        param::addBool(l, "swap", "Swap L/R", false);
        param::addChoice(l, "mode", "Channels", { "Stereo", "Mono", "Left", "Right", "Side" }, 0);
        return l;
    }
    WidthParams params() const {
        WidthParams q;
        q.width = p("width") / 100.0; q.monoBass = p("monobass") > 0.5f; q.monoHz = p("monohz"); q.balance = p("balance") / 100.0; q.gainDb = p("gain");
        q.flipL = p("flipl") > 0.5f; q.flipR = p("flipr") > 0.5f; q.swap = p("swap") > 0.5f; q.mode = (WidthMode)juce::roundToInt(p("mode"));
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
        dsp.process(ptrs, ch, n);
        corr.store((float)dsp.correlation()); bal.store((float)dsp.balanceReading());
        meterOutput(buf, n);
    }
    double getTailLengthSeconds() const override { return 0.0; }
    juce::AudioProcessorEditor* createEditor() override;
    WidthDsp dsp;
    std::atomic<float> corr{ 1 }, bal{ 0 };
};

// Vectorscope: mid up, side across, as a fading cloud of dots. A vertical line is mono; a wide cloud is wide;
// a horizontal one means the channels cancel in mono.
class Scope : public juce::Component {
public:
    explicit Scope(WidthProcessor& p) : proc(p) {}
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        station::drawWell(g, r, 8);
        r = r.reduced(14);
        const float s = juce::jmin(r.getWidth(), r.getHeight()) * 0.5f;
        const auto c = r.getCentre();
        g.setColour(hairline.withAlpha(0.8f));
        g.drawLine(c.x, c.y - s, c.x, c.y + s, 1); g.drawLine(c.x - s, c.y, c.x + s, c.y, 1);
        g.drawLine(c.x - s * 0.707f, c.y - s * 0.707f, c.x + s * 0.707f, c.y + s * 0.707f, 0.6f);
        g.drawLine(c.x + s * 0.707f, c.y - s * 0.707f, c.x - s * 0.707f, c.y + s * 0.707f, 0.6f);
        station::drawCaps(g, "M", juce::Rectangle<float>(c.x + 4, c.y - s, 20, 12), juce::Justification::centredLeft, 8.5f, faint);
        station::drawCaps(g, "L", juce::Rectangle<float>(c.x - s * 0.707f - 14, c.y - s * 0.707f - 6, 12, 12), juce::Justification::centred, 8.5f, faint);
        station::drawCaps(g, "R", juce::Rectangle<float>(c.x + s * 0.707f + 2, c.y - s * 0.707f - 6, 12, 12), juce::Justification::centred, 8.5f, faint);
        // auto-scale so quiet material still fills the scope
        float pk = 1e-4f;
        for (int k = 0; k < WidthDsp::kScope; k++) pk = juce::jmax(pk, std::abs(proc.dsp.scope[(size_t)(2 * k)].load()), std::abs(proc.dsp.scope[(size_t)(2 * k + 1)].load()));
        zoom += (juce::jlimit(0.05f, 1.0f, pk) - zoom) * 0.15f;
        const int head = proc.dsp.scopePos.load();
        for (int k = 0; k < WidthDsp::kScope; k++) {
            const int idx = (head + k) % WidthDsp::kScope;
            const float sd = proc.dsp.scope[(size_t)(2 * idx)].load(), md = proc.dsp.scope[(size_t)(2 * idx + 1)].load();
            const float x = c.x + juce::jlimit(-1.0f, 1.0f, sd / zoom) * s, y = c.y - juce::jlimit(-1.0f, 1.0f, md / zoom) * s;
            g.setColour(kAccent.withAlpha(0.08f + 0.55f * k / WidthDsp::kScope));
            g.fillRect(x - 0.9f, y - 0.9f, 1.8f, 1.8f);
        }
    }
private:
    WidthProcessor& proc; float zoom = 0.5f;
};

// Horizontal bar from -1 to +1 with a marker; red-tinted on the negative side.
class Bar : public juce::Component {
public:
    Bar(juce::String l, juce::String a, juce::String b) : label(std::move(l)), left(std::move(a)), right(std::move(b)) {}
    float value = 0; bool warnNegative = false;
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        station::drawCaps(g, label, r.removeFromTop(14), juce::Justification::centredLeft, 8.5f, dim);
        auto ends = r.removeFromBottom(12);
        station::drawWell(g, r, 5);
        auto in = r.reduced(4);
        const float cx = in.getCentreX(), x = cx + in.getWidth() * 0.5f * juce::jlimit(-1.0f, 1.0f, shown);
        const bool bad = warnNegative && shown < -0.05f;
        const auto col = bad ? juce::Colour(0xffe0503c) : kAccent;
        g.setColour(col.withAlpha(0.5f)); g.fillRect(juce::Rectangle<float>(juce::jmin(cx, x), in.getY(), std::abs(x - cx), in.getHeight()));
        g.setColour(col); g.fillRect(x - 1.5f, in.getY() - 2, 3.0f, in.getHeight() + 4);
        g.setColour(hairline); g.drawVerticalLine((int)cx, in.getY(), in.getBottom());
        g.setFont(station::mono(9.0f)); g.setColour(faint);
        g.drawText(left, ends, juce::Justification::centredLeft); g.drawText(right, ends, juce::Justification::centredRight);
        g.setColour(ink); g.drawText(juce::String(shown, 2), ends, juce::Justification::centred);
    }
    void update() { shown += (value - shown) * 0.25f; repaint(); }
private:
    juce::String label, left, right; float shown = 0;
};

class WidthEditor : public Editor {
public:
    explicit WidthEditor(WidthProcessor& p)
        : Editor(p, "Width", "Stereo imager", kAccent, 980, 620), wp(p), scope(p),
          corr("Correlation", "-1", "+1"), bal("Balance", "L", "R"),
          width(p.apvts, "width", "Width"), monohz(p.apvts, "monohz", "Mono below"), balance(p.apvts, "balance", "Balance"), gain(p.apvts, "gain", "Gain"),
          monobass(p.apvts, "monobass", "Mono bass"), flipl(p.apvts, "flipl", "Flip L"), flipr(p.apvts, "flipr", "Flip R"), swap(p.apvts, "swap", "Swap L/R"),
          mode(p.apvts, "mode") {
        for (juce::Component* c : std::initializer_list<juce::Component*>{ &scope, &corr, &bal, &width, &monohz, &balance, &gain, &monobass, &flipl, &flipr, &swap, &mode })
            body.addAndMakeVisible(c);
        corr.warnNegative = true;
        width.maxKnob = 104;
        monobass.button.setTooltip("Keep everything below the Mono-below frequency centred (808s and kicks stay solid in mono)");
        setReady();
    }
protected:
    void layout(juce::Rectangle<int> r) override {
        auto left = r.removeFromLeft(380);
        scopeArea = left;
        auto s = left.reduced(14, 12).withTrimmedTop(station::kModuleTitle - 12);
        auto bars = s.removeFromBottom(100);
        scope.setBounds(s.withSizeKeepingCentre(juce::jmin(s.getWidth(), s.getHeight()), juce::jmin(s.getWidth(), s.getHeight())));
        bars.removeFromTop(8);
        corr.setBounds(bars.removeFromTop(44)); bars.removeFromTop(4); bal.setBounds(bars.removeFromTop(44));
        r.removeFromLeft(12);
        auto top = r.removeFromTop(250); imageArea = top;
        auto t = top.reduced(16, 12).withTrimmedTop(station::kModuleTitle - 8);
        width.setBounds(t.removeFromLeft(200));
        t.removeFromLeft(12);
        auto mb = t.removeFromLeft(200);
        monobass.setBounds(mb.removeFromTop(30).reduced(10, 0)); mb.removeFromTop(6); monohz.setBounds(mb);
        r.removeFromTop(12); chanArea = r;
        auto k = r.reduced(16, 12).withTrimmedTop(station::kModuleTitle - 8);
        modeArea = k.removeFromTop(48); mode.setBounds(modeArea.withTrimmedTop(14));
        k.removeFromTop(10);
        auto sw = k.removeFromRight(150);
        for (Switch* b : { &flipl, &flipr, &swap }) { b->setBounds(sw.removeFromTop(30)); sw.removeFromTop(8); }
        balance.setBounds(k.removeFromLeft(k.getWidth() / 2)); gain.setBounds(k);
    }
    void paintBody(juce::Graphics& g) override {
        module(g, scopeArea, "Vectorscope", "WD-01");
        module(g, imageArea, "Image", "WD-02");
        module(g, chanArea, "Channels", "WD-03");
        station::drawCaps(g, "Mode", modeArea.withHeight(12).toFloat().translated(2, 0), juce::Justification::centredLeft, 8.5f, dim);
    }
    void tick() override { scope.repaint(); corr.value = wp.corr.load(); bal.value = wp.bal.load(); corr.update(); bal.update(); }
private:
    WidthProcessor& wp; Scope scope; Bar corr, bal;
    Dial width, monohz, balance, gain; Switch monobass, flipl, flipr, swap; Segments mode;
    juce::Rectangle<int> scopeArea, imageArea, chanArea, modeArea;
};

juce::AudioProcessorEditor* WidthProcessor::createEditor() { return new WidthEditor(*this); }
} // namespace

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new WidthProcessor(); }
