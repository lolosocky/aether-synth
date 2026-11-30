// LGN Clipper: waveshaping clipper with five shapes, up to 16x oversampling, bass split, strict ceiling,
// auto gain, delta and mix. For drums, 808s, buses and the master.
#include "../common/Suite.h"
#include "../dsp/Clip.h"

namespace {
#include "Presets.inc"
using namespace lgn;
using station::ink; using station::dim; using station::faint; using station::hairline;

const juce::Colour kAccent{ 0xfff06414 };   // blaze orange
const double kSplitHz[] = { 0, 60, 90, 120, 180, 250 };

class ClipProcessor : public Processor {
public:
    ClipProcessor() : Processor("LGNClip", layout()) { setPresets(factoryPresets(), presetKeep()); }
    static param::Layout layout() {
        param::Layout l;
        param::addDb(l, "input", "Input", 0, 24, 0);
        param::addDb(l, "ceiling", "Ceiling", -12, 0, -0.1f);
        param::addDb(l, "output", "Output", -24, 12, 0);
        param::addPct(l, "knee", "Knee", 25);
        param::addPct(l, "mix", "Mix", 100);
        param::addChoice(l, "shape", "Shape", { "Hard", "Smooth", "Soft", "Analog", "Tape" }, 0);
        param::addChoice(l, "os", "Oversampling", { "1x", "2x", "4x", "8x", "16x" }, 2);
        param::addChoice(l, "split", "Bass Split", { "Off", "60 Hz", "90 Hz", "120 Hz", "180 Hz", "250 Hz" }, 0);
        param::addBool(l, "strict", "Strict Ceiling", true);
        param::addBool(l, "autogain", "Auto Gain", false);
        param::addBool(l, "delta", "Delta", false);
        return l;
    }
    ClipParams params() const {
        ClipParams q;
        q.inputDb = p("input"); q.ceilingDb = p("ceiling"); q.outputDb = p("output"); q.knee = p("knee") / 100.0; q.mix = p("mix") / 100.0;
        q.shape = (ClipShape)juce::roundToInt(p("shape")); q.os = juce::roundToInt(p("os"));
        q.splitHz = kSplitHz[juce::jlimit(0, 5, juce::roundToInt(p("split")))];
        q.strict = p("strict") > 0.5f; q.autoGain = p("autogain") > 0.5f; q.delta = p("delta") > 0.5f;
        return q;
    }
    void prepareToPlay(double sr, int) override { dsp.set(params()); dsp.prepare(sr); lat = dsp.latency(); setLatencySamples(lat); }
    void processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer&) override {
        juce::ScopedNoDenormals nd;
        const int n = buf.getNumSamples(), ch = juce::jmin(2, getTotalNumInputChannels());
        for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); c++) buf.clear(c, 0, n);
        meterInput(buf, n);
        dsp.set(params());
        if (dsp.latency() != lat) { lat = dsp.latency(); setLatencySamples(lat); }
        // the scope gets one column per 256 samples
        float* ptrs[2] = { buf.getWritePointer(0), ch > 1 ? buf.getWritePointer(1) : nullptr };
        for (int o = 0; o < n; o += 256) {
            const int m = juce::jmin(256, n - o);
            float* part[2] = { ptrs[0] + o, ptrs[1] ? ptrs[1] + o : nullptr };
            dsp.process(part, ch, m);
            pushColumn(dsp.inputPeak(), dsp.outputPeak(), (float)dsp.clipping());
        }
        meterOutput(buf, n);
    }
    double getTailLengthSeconds() const override { return 0.0; }
    juce::AudioProcessorEditor* createEditor() override;

    struct Column { float in, out, over; };
    juce::AbstractFifo fifo{ 2048 }; std::array<Column, 2048> cols{};
    void pushColumn(float in, float out, float over) {
        const auto w = fifo.write(1);
        if (w.blockSize1 > 0) cols[(size_t)w.startIndex1] = { in, out, over };
        else if (w.blockSize2 > 0) cols[(size_t)w.startIndex2] = { in, out, over };
    }
private:
    ClipDsp dsp; int lat = 0;
};

// The transfer curve of the current shape, with the ceiling and the level the input reaches.
class Transfer : public juce::Component {
public:
    explicit Transfer(ClipProcessor& p) : proc(p) {}
    float drive = 0;   // recent input peak, in ceiling units
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        station::drawWell(g, r, 8);
        r = r.reduced(14);
        const float range = 2.0f;   // -2 .. 2 ceilings on both axes
        auto X = [&](double v) { return r.getCentreX() + (float)(v / range) * r.getWidth() / 2; };
        auto Y = [&](double v) { return r.getCentreY() - (float)(v / range) * r.getHeight() / 2; };
        g.setColour(hairline);
        for (double v : { -1.0, 1.0 }) { g.drawHorizontalLine((int)Y(v), r.getX(), r.getRight()); g.drawVerticalLine((int)X(v), r.getY(), r.getBottom()); }
        g.setColour(faint.withAlpha(0.5f)); g.drawLine(X(-range), Y(-range), X(range), Y(range), 1.0f);   // unity
        const auto shape = (ClipShape)juce::roundToInt(proc.p("shape")); const double knee = proc.p("knee") / 100.0;
        juce::Path c;
        for (int i = 0; i <= 200; i++) { const double x = -range + 2 * range * i / 200.0, y = clipCurve(x, shape, knee); if (i == 0) c.startNewSubPath(X(x), Y(y)); else c.lineTo(X(x), Y(y)); }
        g.setColour(kAccent.withAlpha(0.18f)); g.strokePath(c, juce::PathStrokeType(6.0f));
        g.setColour(kAccent); g.strokePath(c, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        if (drive > 0.01f) {
            const double x = juce::jmin((double)drive, (double)range), y = clipCurve(x, shape, knee);
            g.setColour(ink); g.fillEllipse(X(x) - 5, Y(y) - 5, 10, 10);
            g.setColour(juce::Colours::white); g.fillEllipse(X(x) - 2, Y(y) - 2, 4, 4);
        }
        g.setFont(station::mono(9.0f)); g.setColour(dim);
        g.drawText("CEILING", juce::Rectangle<float>(r.getX() + 4, Y(1) - 14, 80, 12), juce::Justification::centredLeft);
        g.drawText("IN", juce::Rectangle<float>(r.getRight() - 30, r.getCentreY() + 4, 26, 12), juce::Justification::centredRight);
    }
private:
    ClipProcessor& proc;
};

// Scrolling waveform: the input envelope faint, the output solid, peaks the clipper caught in the accent.
class Scope : public juce::Component {
public:
    Scope() { in.assign(kLen, 0); out.assign(kLen, 0); over.assign(kLen, 0); }
    float ceiling = 1;
    void push(float i, float o, float ov) { in[(size_t)pos] = i; out[(size_t)pos] = o; over[(size_t)pos] = ov; pos = (pos + 1) % kLen; }
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        station::drawWell(g, r, 8);
        r = r.reduced(10, 10);
        const float mid = r.getCentreY(), h = r.getHeight() / 2 * 0.9f;
        const float scale = 1.0f / juce::jmax(0.05f, ceiling) * 0.55f;   // ceiling at 55% of the height: room to see what goes past
        const float cw = r.getWidth() / kLen;
        g.setColour(kAccent.withAlpha(0.35f));
        g.drawHorizontalLine((int)(mid - ceiling * scale * h), r.getX(), r.getRight());
        g.drawHorizontalLine((int)(mid + ceiling * scale * h), r.getX(), r.getRight());
        for (int k = 0; k < kLen; k++) {
            const int i = (pos + k) % kLen; const float x = r.getX() + k * cw;
            const float a = juce::jmin(1.0f, in[(size_t)i] * scale), b = juce::jmin(1.0f, out[(size_t)i] * scale);
            if (over[(size_t)i] > 0.05f && a > b) {   // only where the clipper actually cut (input and output are not time-aligned)
                g.setColour(kAccent.withAlpha(0.75f)); g.fillRect(x, mid - a * h, cw + 0.5f, (a - b) * h); g.fillRect(x, mid + b * h, cw + 0.5f, (a - b) * h); }
            g.setColour(station::graphite.withAlpha(0.85f)); g.fillRect(x, mid - b * h, cw + 0.5f, 2 * b * h + 0.5f);
        }
        station::drawCaps(g, "Input  /  output  /  clipped", r.withHeight(12), juce::Justification::centredLeft, 8.5f, dim);
    }
private:
    static constexpr int kLen = 520;
    std::vector<float> in, out, over; int pos = 0;
};

class Readout : public juce::Component {
public:
    Readout(const juce::String& l, juce::Colour a) : label(l), accent(a) {}
    void set(const juce::String& v, float bar01) { if (v != value || std::abs(bar01 - bar) > 0.005f) { value = v; bar = bar01; repaint(); } }
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        station::drawCaps(g, label, r.removeFromTop(16), juce::Justification::centredLeft, 9.0f, dim);
        g.setFont(juce::Font(station::mono(32.0f, true))); g.setColour(ink);
        g.drawText(value, r.removeFromTop(42), juce::Justification::centredLeft, false);
        auto b = r.removeFromTop(6);
        station::drawWell(g, b, 3);
        g.setColour(accent); g.fillRoundedRectangle(b.withWidth(b.getWidth() * juce::jlimit(0.0f, 1.0f, bar)), 3);
    }
private:
    juce::String label, value{ "0.0" }; juce::Colour accent; float bar = 0;
};

class ClipEditor : public Editor {
public:
    explicit ClipEditor(ClipProcessor& p)
        : Editor(p, "Clipper", "Drum and master clipper", kAccent, 1060, 640), cp(p), transfer(p),
          clipRead("Clipping  dB", kAccent), outRead("Output peak  dBFS", station::graphite),
          input(p.apvts, "input", "Input"), ceiling(p.apvts, "ceiling", "Ceiling"), output(p.apvts, "output", "Output"),
          knee(p.apvts, "knee", "Knee"), mix(p.apvts, "mix", "Mix"),
          shape(p.apvts, "shape"), os(p.apvts, "os"), split(p.apvts, "split", "Bass split"),
          strict(p.apvts, "strict", "Strict ceiling"), autoGain(p.apvts, "autogain", "Auto gain"), delta(p.apvts, "delta", "Delta") {
        input.maxKnob = 110;
        for (juce::Component* c : std::initializer_list<juce::Component*>{ &transfer, &scope, &clipRead, &outRead, &input, &ceiling, &output, &knee, &mix, &shape, &os, &split, &strict, &autoGain, &delta })
            body.addAndMakeVisible(c);
        strict.button.setTooltip("Clamp the final output to the ceiling, so nothing after oversampling can go past it");
        autoGain.button.setTooltip("Turn the output down by the input drive, so you hear the clipping, not the extra level");
        delta.button.setTooltip("Hear only what the clipper removes");
        split.box.setTooltip("Clip the lows and highs separately: the 808 stops distorting the hats and snares");
        setReady();
    }
protected:
    void layout(juce::Rectangle<int> r) override {
        auto top = r.removeFromTop(290);
        curveArea = top.removeFromLeft(290); top.removeFromLeft(12);
        readArea = top.removeFromRight(230); top.removeFromRight(12);
        scopeArea = top;
        transfer.setBounds(curveArea.reduced(14, 12).withTrimmedTop(station::kModuleTitle - 12));
        scope.setBounds(scopeArea.reduced(14, 12).withTrimmedTop(station::kModuleTitle - 12));
        auto rd = readArea.reduced(18, 12).withTrimmedTop(station::kModuleTitle - 8);
        clipRead.setBounds(rd.removeFromTop(78)); rd.removeFromTop(18); outRead.setBounds(rd.removeFromTop(78));
        r.removeFromTop(12);
        controlsArea = r;
        auto k = r.reduced(16, 12).withTrimmedTop(station::kModuleTitle - 8);
        auto dials = k.removeFromLeft(560);
        input.setBounds(dials.removeFromLeft(150)); dials.removeFromLeft(10);
        const int w = dials.getWidth() / 4;
        ceiling.setBounds(dials.removeFromLeft(w)); knee.setBounds(dials.removeFromLeft(w)); mix.setBounds(dials.removeFromLeft(w)); output.setBounds(dials);
        k.removeFromLeft(20);
        auto row = [&k](int h) { auto a = k.removeFromTop(h); k.removeFromTop(6); return a; };
        shapeArea = row(44); shape.setBounds(shapeArea.withTrimmedTop(14));
        osArea = row(44); os.setBounds(osArea.withTrimmedTop(14));
        auto last = row(54);
        split.setBounds(last.removeFromLeft(140)); last.removeFromLeft(14);
        auto sw = last.withTrimmedTop(16);
        const int s3 = sw.getWidth() / 3;
        strict.setBounds(sw.removeFromLeft(s3)); autoGain.setBounds(sw.removeFromLeft(s3)); delta.setBounds(sw);
    }
    void paintBody(juce::Graphics& g) override {
        module(g, curveArea, "Curve", "CL-01");
        module(g, scopeArea, "Clip scope", "CL-02");
        module(g, readArea, "Readout", "CL-03");
        module(g, controlsArea, "Controls", "CL-04");
        station::drawCaps(g, "Shape", shapeArea.withHeight(12).toFloat().translated(2, 0), juce::Justification::centredLeft, 8.5f, dim);
        station::drawCaps(g, "Oversampling", osArea.withHeight(12).toFloat().translated(2, 0), juce::Justification::centredLeft, 8.5f, dim);
    }
    void tick() override {
        float worstOver = 0, inPk = 0, outPk = 0;
        const int ready = cp.fifo.getNumReady();
        const auto rd = cp.fifo.read(ready);
        auto take = [&](int start, int size) { for (int i = 0; i < size; i++) { const auto& c = cp.cols[(size_t)(start + i)];
            scope.push(c.in, c.out, c.over); worstOver = juce::jmax(worstOver, c.over); inPk = juce::jmax(inPk, c.in); outPk = juce::jmax(outPk, c.out); } };
        take(rd.startIndex1, rd.blockSize1); take(rd.startIndex2, rd.blockSize2);
        const float ceil = (float)dbToGain(cp.p("ceiling"));
        scope.ceiling = ceil; scope.repaint();
        transfer.drive = inPk > 0 ? inPk / ceil : transfer.drive * 0.9f; transfer.repaint();
        overShown = worstOver > overShown ? worstOver : overShown + (worstOver - overShown) * 0.12f;
        clipRead.set(overShown > 0.05f ? juce::String(overShown, 1) : juce::String("0.0"), overShown / 12.0f);
        if (outPk > outHold || ++holdAge > 40) { outHold = outPk; holdAge = 0; }
        outRead.set(outHold > 0 ? juce::String(gainToDb(outHold), 1) : juce::String("-inf"), juce::jlimit(0.0f, 1.0f, ((float)gainToDb(outHold) + 30) / 30));
        knee.setAlpha(juce::roundToInt(cp.p("shape")) == 0 ? 1.0f : 0.4f);
    }
private:
    ClipProcessor& cp; Transfer transfer; Scope scope; Readout clipRead, outRead;
    Dial input, ceiling, output, knee, mix; Segments shape, os; Choice split; Switch strict, autoGain, delta;
    juce::Rectangle<int> curveArea, scopeArea, readArea, controlsArea, shapeArea, osArea;
    float overShown = 0, outHold = 0; int holdAge = 0;
};

juce::AudioProcessorEditor* ClipProcessor::createEditor() { return new ClipEditor(*this); }
} // namespace

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ClipProcessor(); }
