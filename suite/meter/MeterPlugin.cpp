// LGN Meter: loudness meter to BS.1770 / EBU R128. Momentary, short-term and integrated LUFS, loudness range,
// true peak, PLR and correlation, with a short-term history drawn against a genre target. Audio passes untouched.
#include "../common/Suite.h"
#include "../dsp/Loudness.h"

namespace {
#include "Presets.inc"
using namespace lgn;
using station::ink; using station::dim; using station::faint; using station::hairline;

const juce::Colour kAccent{ 0xff4fd16a };   // signal green
const juce::Colour kHot{ 0xfff0782d }, kCold{ 0xff5aa0e6 };

// integrated-loudness targets (LUFS) and a true-peak ceiling, from the LGN mixing templates
struct Target { const char* name; float lo, hi, tp; };
const Target kTargets[] = {
    { "Boom Bap", -9, -8, -1 }, { "Lo-Fi", -12, -10, -1 }, { "Trap", -7, -6, -1 }, { "Drill", -7, -6, -1 },
    { "Rage", -6, -5, -1 }, { "Melodic", -9, -8, -1 }, { "Streaming", -15, -13, -1 },
};
constexpr int kNumTargets = 7;

class MeterProcessor : public Processor {
public:
    MeterProcessor() : Processor("LGNMeter", layout()) { setPresets(factoryPresets(), presetKeep()); }
    static param::Layout layout() {
        param::Layout l;
        juce::StringArray names; for (auto& t : kTargets) names.add(t.name);
        param::addChoice(l, "target", "Target", names, 2);
        param::addBool(l, "autoreset", "Reset On Play", true);
        return l;
    }
    void prepareToPlay(double sr, int) override { dsp->prepare(sr); lastSteps = 0; }
    bool switchFades() const override { return false; }   // a meter passes audio untouched
    void processAudio(juce::AudioBuffer<float>& buf, juce::MidiBuffer&) override {
        juce::ScopedNoDenormals nd;
        const int n = buf.getNumSamples(), ch = juce::jmin(2, getTotalNumInputChannels());
        for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); c++) buf.clear(c, 0, n);
        if (p("autoreset") > 0.5f) if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) {
            const bool playing = pos->getIsPlaying();
            if (playing && !wasPlaying) resetRequest.store(true);
            wasPlaying = playing;
        }
        if (resetRequest.exchange(false)) { dsp->reset(); lastSteps = dsp->stepCount(); cleared.store(cleared.load() + 1); }
        meterInput(buf, n);
        if (ch > 0) {
            const float* ptrs[2] = { buf.getReadPointer(0), ch > 1 ? buf.getReadPointer(1) : buf.getReadPointer(0) };
            dsp->process(ptrs, ch, n);
        }
        mom.store((float)dsp->momentary()); st.store((float)dsp->shortTermL()); integ.store((float)dsp->integrated());
        lra.store((float)dsp->range()); tp.store((float)dsp->truePeakDb()); corr.store((float)dsp->correlation());
        while (lastSteps < dsp->stepCount()) {   // one history point per 100 ms step
            lastSteps++;
            const auto w = fifo.write(1);
            const float v = (float)dsp->shortTermL();
            if (w.blockSize1 > 0) hist[(size_t)w.startIndex1] = v; else if (w.blockSize2 > 0) hist[(size_t)w.startIndex2] = v;
        }
        meterOutput(buf, n);
    }
    double getTailLengthSeconds() const override { return 0.0; }
    juce::AudioProcessorEditor* createEditor() override;

    std::unique_ptr<LoudnessDsp> dsp = std::make_unique<LoudnessDsp>();
    std::atomic<float> mom{ -200 }, st{ -200 }, integ{ -200 }, lra{ 0 }, tp{ -200 }, corr{ 1 };
    std::atomic<bool> resetRequest{ false };
    std::atomic<int> cleared{ 0 };
    juce::AbstractFifo fifo{ 512 }; std::array<float, 512> hist{};
private:
    int lastSteps = 0; bool wasPlaying = false;
};

juce::String lufsText(float v) { return std::isfinite(v) && v > -70 ? juce::String(v, 1) : juce::String("--"); }

// A labelled numeric readout on a dark well.
class Readout : public juce::Component, public juce::SettableTooltipClient {
public:
    Readout(juce::String l, juce::String u, bool big) : label(std::move(l)), unit(std::move(u)), large(big) {}
    juce::String text = "--"; juce::Colour colour = ink;
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        station::drawCaps(g, label, r.removeFromTop(14), juce::Justification::centredLeft, 8.5f, dim);
        r.removeFromTop(4);
        station::drawWell(g, r, 6);
        auto in = r.reduced(12, 0);
        g.setFont(station::mono(9.5f)); g.setColour(faint);
        g.drawText(unit, in.removeFromRight(42), juce::Justification::centredRight);
        g.setColour(colour);
        g.setFont(large ? juce::Font(station::sans(34.0f, station::bold)) : station::mono(20.0f));
        g.drawText(text, in, juce::Justification::centredLeft);
    }
private:
    juce::String label, unit; bool large;
};

// Short-term loudness over the last minute, the target band shaded behind it.
class Graph : public juce::Component {
public:
    explicit Graph(MeterProcessor& p) : proc(p) { vals.fill(-100); }
    static constexpr int kLen = 600;   // 60 s at 100 ms
    void pull() {
        const int c = proc.cleared.load();
        if (c != seen) { seen = c; vals.fill(-100); }
        const auto r = proc.fifo.read(proc.fifo.getNumReady());
        auto take = [&](int start, int size) { for (int k = 0; k < size; k++) { vals[(size_t)pos] = proc.hist[(size_t)(start + k)]; pos = (pos + 1) % kLen; } };
        take(r.startIndex1, r.blockSize1); take(r.startIndex2, r.blockSize2);
        repaint();
    }
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        station::drawWell(g, r, 8);
        auto lab = r.reduced(10, 10).removeFromLeft(30);
        r = r.reduced(10, 12).withTrimmedLeft(32);
        const float top = 0, bottom = -30;
        auto Y = [&](float db) { return r.getY() + r.getHeight() * (top - juce::jlimit(bottom, top, db)) / (top - bottom); };
        const auto& t = kTargets[juce::jlimit(0, kNumTargets - 1, juce::roundToInt(proc.p("target")))];
        g.setColour(kAccent.withAlpha(0.14f)); g.fillRect(juce::Rectangle<float>(r.getX(), Y(t.hi), r.getWidth(), Y(t.lo) - Y(t.hi)));
        g.setColour(kAccent.withAlpha(0.5f)); g.drawHorizontalLine((int)Y(t.hi), r.getX(), r.getRight()); g.drawHorizontalLine((int)Y(t.lo), r.getX(), r.getRight());
        g.setFont(station::mono(9.0f));
        for (float db = -3; db >= -27; db -= 3) {
            g.setColour(hairline.withAlpha(0.6f)); g.drawHorizontalLine((int)Y(db), r.getX(), r.getRight());
            g.setColour(faint); g.drawText(juce::String((int)db), juce::Rectangle<float>(lab.getX(), Y(db) - 6, 28, 12), juce::Justification::centredRight);
        }
        juce::Path pth; bool open = false;
        const float dx = r.getWidth() / (kLen - 1);
        for (int k = 0; k < kLen; k++) {
            const float v = vals[(size_t)((pos + k) % kLen)];
            if (!(v > -60)) { open = false; continue; }
            const float x = r.getX() + k * dx;
            if (!open) { pth.startNewSubPath(x, Y(v)); open = true; } else pth.lineTo(x, Y(v));
        }
        g.setColour(ink.withAlpha(0.85f)); g.strokePath(pth, juce::PathStrokeType(1.6f));
        station::drawCaps(g, juce::String(t.name) + " target  " + juce::String(t.lo, 0) + " to " + juce::String(t.hi, 0) + " LUFS",
                          r.withHeight(12).translated(4, 0), juce::Justification::centredLeft, 8.5f, dim);
        station::drawCaps(g, "Short-term, last 60 s", r.withHeight(12).translated(-4, 0), juce::Justification::centredRight, 8.5f, faint);
    }
private:
    MeterProcessor& proc; std::array<float, kLen> vals{}; int pos = 0, seen = 0;
};

class MeterEditor : public Editor {
public:
    explicit MeterEditor(MeterProcessor& p)
        : Editor(p, "Meter", "Loudness  /  true peak", kAccent, 1060, 640), mp(p), graph(p),
          shortT("Short-term", "LUFS", true), integ("Integrated", "LUFS", true), mom("Momentary", "LUFS", false), lra("Range", "LU", false),
          tp("True peak", "dBTP", false), plr("PLR", "dB", false), corr("Correlation", "", false),
          target(p.apvts, "target", "Target"), autoreset(p.apvts, "autoreset", "Reset on play") {
        for (juce::Component* c : std::initializer_list<juce::Component*>{ &graph, &shortT, &integ, &mom, &lra, &tp, &plr, &corr, &target, &autoreset, &reset, &verdict })
            body.addAndMakeVisible(c);
        reset.setButtonText("Reset");
        reset.onClick = [this] { mp.resetRequest.store(true); };
        autoreset.button.setTooltip("Clear the readings each time the transport starts");
        tp.setTooltip("Inter-sample peak (4x oversampled). Keep it at -1 dBTP or below for streaming.");
        lra.setTooltip("How much the loudness moves across the song (EBU R128 LRA)");
        plr.setTooltip("Peak to loudness ratio: true peak minus integrated. Low numbers mean a heavily limited master.");
        verdict.setJustificationType(juce::Justification::centredLeft);
        verdict.setFont(station::sans(13.0f, station::medium));
        setReady();
    }
protected:
    void layout(juce::Rectangle<int> r) override {
        auto left = r.removeFromLeft(400); readArea = left;
        auto k = left.reduced(16, 12).withTrimmedTop(station::kModuleTitle - 8);
        shortT.setBounds(k.removeFromTop(78)); k.removeFromTop(10);
        integ.setBounds(k.removeFromTop(78)); k.removeFromTop(14);
        auto row = [&](Readout& a, Readout& b) { auto rr = k.removeFromTop(58); a.setBounds(rr.removeFromLeft(rr.getWidth() / 2 - 6)); rr.removeFromLeft(12); b.setBounds(rr); k.removeFromTop(10); };
        row(mom, lra); row(tp, plr);
        corr.setBounds(k.removeFromTop(58).withWidth(k.getWidth() / 2 - 6));
        r.removeFromLeft(12);
        auto bottom = r.removeFromBottom(150); r.removeFromBottom(12);
        graphArea = r; graph.setBounds(r.reduced(14, 12).withTrimmedTop(station::kModuleTitle - 12));
        targetArea = bottom;
        auto t = bottom.reduced(16, 12).withTrimmedTop(station::kModuleTitle - 8);
        auto c1 = t.removeFromLeft(220); target.setBounds(c1.removeFromTop(52));
        t.removeFromLeft(16);
        auto c2 = t.removeFromRight(170); reset.setBounds(c2.removeFromTop(34)); c2.removeFromTop(10); autoreset.setBounds(c2.removeFromTop(30));
        t.removeFromRight(16); verdict.setBounds(t);
    }
    void paintBody(juce::Graphics& g) override {
        module(g, readArea, "Loudness", "MT-01");
        module(g, graphArea, "History", "MT-02");
        module(g, targetArea, "Target", "MT-03");
    }
    void tick() override {
        const auto& t = kTargets[juce::jlimit(0, kNumTargets - 1, juce::roundToInt(mp.p("target")))];
        const float s = mp.st.load(), i = mp.integ.load(), m = mp.mom.load(), tpk = mp.tp.load();
        auto judge = [&](float v) { return !(v > -70) ? faint : v > t.hi + 0.05f ? kHot : v < t.lo - 0.05f ? kCold : kAccent; };
        shortT.text = lufsText(s); shortT.colour = judge(s);
        integ.text = lufsText(i); integ.colour = judge(i);
        mom.text = lufsText(m);
        lra.text = i > -70 ? juce::String(mp.lra.load(), 1) : "--";
        tp.text = tpk > -70 ? juce::String(tpk, 1) : "--"; tp.colour = tpk > t.tp ? kHot : ink;
        plr.text = i > -70 && tpk > -70 ? juce::String(tpk - i, 1) : "--";
        const float c = mp.corr.load(); corr.text = juce::String(c, 2); corr.colour = c < 0 ? kHot : ink;
        for (auto* r : { &shortT, &integ, &mom, &lra, &tp, &plr, &corr }) r->repaint();
        juce::String v; juce::Colour vc = dim;
        if (!(i > -70)) v = "Play the full song through to read integrated loudness.";
        else if (i > t.hi + 0.05f) { v = juce::String(i - t.hi, 1) + " LU louder than the " + t.name + " target: back off the limiter."; vc = kHot; }
        else if (i < t.lo - 0.05f) { v = juce::String(t.lo - i, 1) + " LU under the " + t.name + " target: push the limiter."; vc = kCold; }
        else { v = "On target for " + juce::String(t.name) + "."; vc = kAccent; }
        if (tpk > t.tp && i > -70) v += "  True peak over " + juce::String(t.tp, 0) + " dBTP.";
        verdict.setText(v, juce::dontSendNotification); verdict.setColour(juce::Label::textColourId, vc);
        graph.pull();
    }
private:
    MeterProcessor& mp; Graph graph;
    Readout shortT, integ, mom, lra, tp, plr, corr;
    Choice target; Switch autoreset; juce::TextButton reset; juce::Label verdict;
    juce::Rectangle<int> readArea, graphArea, targetArea;
};

juce::AudioProcessorEditor* MeterProcessor::createEditor() { return new MeterEditor(*this); }
} // namespace

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MeterProcessor(); }
