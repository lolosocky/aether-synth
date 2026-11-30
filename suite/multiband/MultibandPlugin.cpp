// LGN Multiband: three-band compressor. Drag the crossovers on the display, pick a band, set its compressor.
#include "../common/Suite.h"
#include "../dsp/Multiband.h"

namespace {
#include "Presets.inc"
using namespace lgn;
using station::ink; using station::dim; using station::faint; using station::hairline;

const juce::Colour kAccent{ 0xffe8456b };   // rose
const char* const kBandNames[] = { "Low", "Mid", "High" };

juce::String bid(const char* base, int b) { return juce::String(base) + juce::String(b); }

class MultibandProcessor : public Processor {
public:
    MultibandProcessor() : Processor("LGNMultiband", layout()) { setPresets(factoryPresets(), presetKeep()); }
    static param::Layout layout() {
        param::Layout l;
        param::addHz(l, "lowhz", "Low / Mid", 40, 1000, 150);
        param::addHz(l, "highhz", "Mid / High", 600, 12000, 2500);
        param::addDb(l, "input", "Input", -12, 12, 0);
        param::addDb(l, "output", "Output", -18, 12, 0);
        param::addPct(l, "mix", "Mix", 100);
        param::addChoice(l, "view", "Band", { "Low", "Mid", "High" }, 0);
        static const float defThresh[] = { -18, -20, -22 }, defRatio[] = { 3, 2.5f, 2 }, defAtt[] = { 30, 15, 5 }, defRel[] = { 200, 120, 80 };
        for (int b = 0; b < 3; b++) {
            auto id = [&](const char* base) { return bid(base, b).toStdString(); };
            auto nm = [&](const char* n) { return std::string(kBandNames[b]) + " " + n; };
            param::addDb(l, id("thresh").c_str(), nm("Threshold").c_str(), -60, 0, defThresh[b]);
            param::add(l, id("ratio").c_str(), nm("Ratio").c_str(), param::skewRange(1, 20, 4), defRatio[b], ":1", 1);
            param::addMs(l, id("attack").c_str(), nm("Attack").c_str(), 0.1f, 200, defAtt[b], 20);
            param::addMs(l, id("release").c_str(), nm("Release").c_str(), 10, 2000, defRel[b], 200);
            param::addDb(l, id("makeup").c_str(), nm("Makeup").c_str(), -12, 12, 0);
            param::addBool(l, id("solo").c_str(), nm("Solo").c_str(), false);
            param::addBool(l, id("bypass").c_str(), nm("Bypass").c_str(), false);
        }
        return l;
    }
    float pb(const char* base, int b) const { return p(bid(base, b).toRawUTF8()); }
    MultibandParams params() const {
        MultibandParams q;
        q.lowHz = p("lowhz"); q.highHz = p("highhz"); q.inputDb = p("input"); q.outputDb = p("output"); q.mix = p("mix") / 100.0;
        for (int b = 0; b < 3; b++) {
            auto& B = q.band[(size_t)b];
            B.thresh = pb("thresh", b); B.ratio = pb("ratio", b); B.attackMs = pb("attack", b); B.releaseMs = pb("release", b); B.makeupDb = pb("makeup", b);
            B.solo = pb("solo", b) > 0.5f; B.bypass = pb("bypass", b) > 0.5f;
        }
        return q;
    }
    void prepareToPlay(double sr, int) override { dsp->set(params()); dsp->prepare(sr); dsp->set(params()); }   // smoothers start from the current settings
    void processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer&) override {
        juce::ScopedNoDenormals nd;
        const int n = buf.getNumSamples(), ch = juce::jmin(2, getTotalNumInputChannels());
        for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); c++) buf.clear(c, 0, n);
        meterInput(buf, n);
        dsp->set(params());
        float* ptrs[2] = { buf.getWritePointer(0), ch > 1 ? buf.getWritePointer(1) : nullptr };
        for (int o = 0; o < n; o += 256) {
            const int m = juce::jmin(256, n - o);
            float* part[2] = { ptrs[0] + o, ptrs[1] ? ptrs[1] + o : nullptr };
            dsp->process(part, ch, m);
            for (int b = 0; b < 3; b++) { raise(gr[b], (float)dsp->reductionDb(b)); raise(lvl[b], (float)dsp->bandLevelDb(b)); }
        }
        meterOutput(buf, n);
    }
    double getTailLengthSeconds() const override { return 0.0; }
    juce::AudioProcessorEditor* createEditor() override;
    std::atomic<float> gr[3]{ { 0 }, { 0 }, { 0 } }, lvl[3]{ { -120 }, { -120 }, { -120 } };
private:
    static void raise(std::atomic<float>& a, float v) { float o = a.load(); while (v > o && !a.compare_exchange_weak(o, v)) {} }
    std::unique_ptr<MultibandDsp> dsp = std::make_unique<MultibandDsp>();
};

// The spectrum split into three bands. Each band shows its level rising from the floor and its gain reduction
// hanging from the top; the crossovers drag left and right; clicking a band selects it.
class Bands : public juce::Component {
public:
    explicit Bands(MultibandProcessor& p) : proc(p) {}
    float level[3] = { -120, -120, -120 }, reduction[3] = { 0, 0, 0 };
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        station::drawWell(g, r, 8);
        plot = r.reduced(14, 14);
        const float xs[4] = { plot.getX(), X(proc.p("lowhz")), X(proc.p("highhz")), plot.getRight() };
        const int sel = juce::roundToInt(proc.p("view"));
        bool anySolo = false; for (int b = 0; b < 3; b++) anySolo = anySolo || proc.pb("solo", b) > 0.5f;
        g.setColour(hairline.withAlpha(0.6f));
        for (double f : { 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0 }) g.drawVerticalLine((int)X((float)f), plot.getY(), plot.getBottom());
        g.setFont(station::mono(9.0f)); g.setColour(faint);
        for (auto [f, t] : { std::pair<float, const char*>{ 100, "100" }, { 1000, "1k" }, { 10000, "10k" } })
            g.drawText(t, juce::Rectangle<float>(X(f) + 3, plot.getBottom() - 12, 30, 12), juce::Justification::centredLeft);
        for (int b = 0; b < 3; b++) {
            auto band = juce::Rectangle<float>(xs[b], plot.getY(), xs[b + 1] - xs[b], plot.getHeight());
            const bool muted = (anySolo && proc.pb("solo", b) < 0.5f), byp = proc.pb("bypass", b) > 0.5f;
            if (b == sel) { g.setColour(kAccent.withAlpha(0.07f)); g.fillRect(band); }
            // level from the floor (-60..0 dB) and reduction from the top (0..24 dB)
            auto inner = band.reduced(juce::jmin(18.0f, band.getWidth() * 0.2f), 22);
            const float lv = juce::jlimit(0.0f, 1.0f, (level[b] + 60) / 60), rd = juce::jlimit(0.0f, 1.0f, reduction[b] / 24);
            g.setColour(ink.withAlpha(muted ? 0.05f : 0.14f)); g.fillRect(inner.withTop(inner.getBottom() - inner.getHeight() * lv));
            g.setColour(kAccent.withAlpha(byp || muted ? 0.2f : 0.8f)); g.fillRect(inner.withHeight(inner.getHeight() * rd));
            // threshold line
            const float th = proc.pb("thresh", b), ty = inner.getBottom() - inner.getHeight() * juce::jlimit(0.0f, 1.0f, (th + 60) / 60);
            g.setColour(ink.withAlpha(byp ? 0.2f : 0.6f)); g.drawLine(inner.getX(), ty, inner.getRight(), ty, 1.2f);
            station::drawCaps(g, kBandNames[b], band.withHeight(16).translated(0, 2), juce::Justification::centred, 9.0f, b == sel ? kAccent : dim, station::bold);
            g.setFont(station::mono(10.0f)); g.setColour(byp ? faint : ink);
            g.drawText(byp ? "BYPASS" : muted ? "MUTED" : "-" + juce::String(reduction[b], 1) + " dB", band.withTop(band.getBottom() - 20), juce::Justification::centred);
        }
        for (int k = 1; k <= 2; k++) {
            const bool hot = drag == k;
            station::drawGlow(g, juce::Rectangle<float>(xs[k] - 2, plot.getY(), 4, plot.getHeight()), 2, kAccent, hot ? 0.9f : 0.0f);
            g.setColour(hot ? kAccent : ink.withAlpha(0.7f)); g.fillRect(xs[k] - 1.0f, plot.getY(), 2.0f, plot.getHeight());
            g.setColour(ink); g.setFont(station::mono(9.5f));
            const float f = proc.p(k == 1 ? "lowhz" : "highhz");
            g.drawText(f >= 1000 ? juce::String(f / 1000, 2) + "k" : juce::String((int)f), juce::Rectangle<float>(xs[k] + 6, plot.getY() + 22, 60, 12), juce::Justification::centredLeft);
        }
    }
    void mouseDown(const juce::MouseEvent& e) override {
        drag = 0;
        for (int k = 1; k <= 2; k++) if (std::abs(e.position.x - X(proc.p(k == 1 ? "lowhz" : "highhz"))) < 8) drag = k;
        if (drag) { if (auto* q = param(drag)) q->beginChangeGesture(); return; }
        const float x = e.position.x;
        const int b = x < X(proc.p("lowhz")) ? 0 : x < X(proc.p("highhz")) ? 1 : 2;
        if (auto* q = proc.apvts.getParameter("view")) q->setValueNotifyingHost(q->convertTo0to1((float)b));
    }
    void mouseDrag(const juce::MouseEvent& e) override {
        if (!drag) return;
        if (auto* q = param(drag)) q->setValueNotifyingHost(q->convertTo0to1(F(e.position.x)));
        repaint();
    }
    void mouseUp(const juce::MouseEvent&) override { if (drag) if (auto* q = param(drag)) q->endChangeGesture(); drag = 0; repaint(); }
    void mouseMove(const juce::MouseEvent& e) override {
        bool near = false; for (int k = 1; k <= 2; k++) near = near || std::abs(e.position.x - X(proc.p(k == 1 ? "lowhz" : "highhz"))) < 8;
        setMouseCursor(near ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::PointingHandCursor);
    }
private:
    juce::RangedAudioParameter* param(int k) { return proc.apvts.getParameter(k == 1 ? "lowhz" : "highhz"); }
    float X(float f) const { return plot.getX() + plot.getWidth() * (float)(std::log(f / 20.0) / std::log(1000.0)); }
    float F(float x) const { return 20.0f * std::pow(1000.0f, juce::jlimit(0.0f, 1.0f, (x - plot.getX()) / plot.getWidth())); }
    MultibandProcessor& proc; juce::Rectangle<float> plot{ 0, 0, 1, 1 }; int drag = 0;
};

struct BandControls {
    BandControls(juce::AudioProcessorValueTreeState& s, int b)
        : thresh(s, bid("thresh", b).toRawUTF8(), "Threshold"), ratio(s, bid("ratio", b).toRawUTF8(), "Ratio"),
          attack(s, bid("attack", b).toRawUTF8(), "Attack"), release(s, bid("release", b).toRawUTF8(), "Release"),
          makeup(s, bid("makeup", b).toRawUTF8(), "Makeup"), solo(s, bid("solo", b).toRawUTF8(), "Solo"), bypass(s, bid("bypass", b).toRawUTF8(), "Bypass") {}
    Dial thresh, ratio, attack, release, makeup; Switch solo, bypass;
    std::vector<juce::Component*> all() { return { &thresh, &ratio, &attack, &release, &makeup, &solo, &bypass }; }
};

class MultibandEditor : public Editor {
public:
    explicit MultibandEditor(MultibandProcessor& p)
        : Editor(p, "Multiband", "Three-band compressor", kAccent, 1100, 660), mp(p), bands(p), view(p.apvts, "view"),
          lowhz(p.apvts, "lowhz", "Low / mid"), highhz(p.apvts, "highhz", "Mid / high"), input(p.apvts, "input", "Input"),
          output(p.apvts, "output", "Output"), mix(p.apvts, "mix", "Mix") {
        for (int b = 0; b < 3; b++) { ctl[(size_t)b] = std::make_unique<BandControls>(p.apvts, b); for (auto* c : ctl[(size_t)b]->all()) body.addChildComponent(c); }
        for (juce::Component* c : std::initializer_list<juce::Component*>{ &bands, &view, &lowhz, &highhz, &input, &output, &mix }) body.addAndMakeVisible(c);
        setReady();
    }
protected:
    void layout(juce::Rectangle<int> r) override {
        auto top = r.removeFromTop(270); displayArea = top;
        bands.setBounds(top.reduced(14, 12).withTrimmedTop(station::kModuleTitle - 12));
        r.removeFromTop(12);
        auto right = r.removeFromRight(330); globalArea = right; r.removeFromRight(12);
        bandArea = r;
        auto k = r.reduced(16, 12).withTrimmedTop(station::kModuleTitle - 8);
        selArea = k.removeFromTop(48); view.setBounds(selArea.withTrimmedTop(14).withWidth(300));
        auto sw = selArea.withTrimmedLeft(320).withTrimmedTop(14);
        k.removeFromTop(8);
        for (auto& c : ctl) {
            auto kk = k; auto s = sw;
            c->solo.setBounds(s.removeFromLeft(120)); s.removeFromLeft(10); c->bypass.setBounds(s.removeFromLeft(120));
            const int w = kk.getWidth() / 5;
            for (Dial* d : { &c->thresh, &c->ratio, &c->attack, &c->release, &c->makeup }) d->setBounds(kk.removeFromLeft(w));
        }
        auto g = right.reduced(16, 12).withTrimmedTop(station::kModuleTitle - 8);
        auto row1 = g.removeFromTop(g.getHeight() / 2);
        lowhz.setBounds(row1.removeFromLeft(row1.getWidth() / 2)); highhz.setBounds(row1);
        const int w = g.getWidth() / 3;
        input.setBounds(g.removeFromLeft(w)); output.setBounds(g.removeFromLeft(w)); mix.setBounds(g);
        for (Dial* d : { &lowhz, &highhz, &input, &output, &mix }) d->maxKnob = 52;
    }
    void paintBody(juce::Graphics& g) override {
        module(g, displayArea, "Bands", "MB-01");
        module(g, bandArea, juce::String(kBandNames[juce::jlimit(0, 2, juce::roundToInt(mp.p("view")))]) + " band", "MB-02");
        module(g, globalArea, "Crossover  /  output", "MB-03");
        station::drawCaps(g, "Edit band", selArea.withHeight(12).toFloat().translated(2, 0), juce::Justification::centredLeft, 8.5f, dim);
    }
    void tick() override {
        const int sel = juce::jlimit(0, 2, juce::roundToInt(mp.p("view")));
        if (sel != shown) { shown = sel; for (int b = 0; b < 3; b++) for (auto* c : ctl[(size_t)b]->all()) c->setVisible(b == sel); repaint(); }
        for (int b = 0; b < 3; b++) {
            const float rd = mp.gr[b].exchange(0), lv = mp.lvl[b].exchange(-120);
            bands.reduction[b] = rd > bands.reduction[b] ? rd : bands.reduction[b] * 0.85f + rd * 0.15f;
            bands.level[b] = lv > bands.level[b] ? lv : bands.level[b] - 1.5f;
        }
        bands.repaint();
    }
private:
    MultibandProcessor& mp; Bands bands; Segments view;
    std::array<std::unique_ptr<BandControls>, 3> ctl;
    Dial lowhz, highhz, input, output, mix;
    juce::Rectangle<int> displayArea, bandArea, globalArea, selArea; int shown = -1;
};

juce::AudioProcessorEditor* MultibandProcessor::createEditor() { return new MultibandEditor(*this); }
} // namespace

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MultibandProcessor(); }
