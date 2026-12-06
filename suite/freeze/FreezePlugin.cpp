// LGN Freeze: spectral freeze and blur. Hold any moment as an endless sustain, or smear sound across time.
#include "../common/Suite.h"
#include "../dsp/Freeze.h"

namespace {
#include "Presets.inc"
using namespace lgn;
using station::ink; using station::dim; using station::faint; using station::hairline;

const juce::Colour kAccent{ 0xff3fa9e8 };   // frost blue

class FreezeProcessor : public Processor {
public:
    FreezeProcessor() : Processor("LGNFreeze", layout()) { setPresets(factoryPresets(), presetKeep()); }
    static param::Layout layout() {
        param::Layout l;
        param::addBool(l, "freeze", "Freeze", false);
        param::addBool(l, "midi", "MIDI Hold", false);
        param::addMs(l, "fade", "Fade", 10, 5000, 300, 300);
        param::addPct(l, "blur", "Blur", 0);
        param::addPct(l, "smear", "Smear", 0);
        param::add(l, "shift", "Shift", { -24, 24, 1 }, 0, "st", 0);
        param::add(l, "tilt", "Tilt", { -6, 6, 0.1f }, 0, "dB/oct", 1);
        param::addPct(l, "width", "Width", 0);
        param::addChoice(l, "size", "FFT Size", { "1024", "2048", "4096", "8192" }, 2);
        param::addPct(l, "mix", "Mix", 100);
        param::addDb(l, "output", "Output", -24, 12, 0);
        return l;
    }
    FreezeParams params() const {
        FreezeParams q;
        q.freeze = p("freeze") > 0.5f || (p("midi") > 0.5f && held > 0);
        q.fadeMs = p("fade"); q.blur = p("blur") / 100.0; q.smear = p("smear") / 100.0; q.shift = p("shift"); q.tilt = p("tilt");
        q.width = p("width") / 100.0; q.order = 10 + juce::roundToInt(p("size")); q.mix = p("mix") / 100.0; q.outputDb = p("output");
        return q;
    }
    bool acceptsMidi() const override { return true; }
    void prepareToPlay(double sr, int) override { held = 0; dsp.set(params()); dsp.prepare(sr); lat = dsp.latency(); setLatencySamples(lat); }
    void processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) override {
        juce::ScopedNoDenormals nd;
        const int n = buf.getNumSamples(), ch = juce::jmin(2, getTotalNumInputChannels());
        for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); c++) buf.clear(c, 0, n);
        for (const auto m : midi) {
            const auto msg = m.getMessage();
            if (msg.isNoteOn()) held++;
            else if (msg.isNoteOff()) held = juce::jmax(0, held - 1);
            else if (msg.isAllNotesOff() || msg.isAllSoundOff()) held = 0;
        }
        meterInput(buf, n);
        // playback starting with Freeze already on (an automation clip that starts frozen): grab the new sound
        bool playing = false;
        if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) playing = pos->getIsPlaying();
        if (playing && !wasPlaying) dsp.recapture();
        wasPlaying = playing;
        dsp.set(params());
        if (dsp.latency() != lat) { lat = dsp.latency(); setLatencySamples(lat); }
        float* ptrs[2] = { buf.getWritePointer(0), ch > 1 ? buf.getWritePointer(1) : buf.getWritePointer(0) };
        dsp.process(ptrs, ch, n);
        frozen.store((float)dsp.frozenAmount());
        meterOutput(buf, n);
    }
    double getTailLengthSeconds() const override { return 10.0; }
    juce::AudioProcessorEditor* createEditor() override;
    FreezeDsp dsp;
    std::atomic<float> frozen{ 0 };
    int held = 0;
private:
    int lat = 0; bool wasPlaying = false;
};

// The live input spectrum (faint) and what Freeze is playing (filled in the accent).
class Spectrum : public juce::Component {
public:
    explicit Spectrum(FreezeProcessor& p) : proc(p) { inS.fill(-120); outS.fill(-120); }
    void tick() {
        for (int d = 0; d < FreezeDsp::kDisplay; d++) {
            const float a = proc.dsp.showIn[(size_t)d].load(), b = proc.dsp.showOut[(size_t)d].load();
            inS[(size_t)d] += (a - inS[(size_t)d]) * (a > inS[(size_t)d] ? 0.6f : 0.15f);
            outS[(size_t)d] += (b - outS[(size_t)d]) * (b > outS[(size_t)d] ? 0.6f : 0.15f);
        }
        repaint();
    }
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        station::drawWell(g, r, 8);
        r = r.reduced(12, 12);
        const float top = 0, bottom = -84;
        auto Y = [&](float db) { return r.getY() + r.getHeight() * (top - juce::jlimit(bottom, top, db)) / (top - bottom); };
        auto X = [&](int d) { return r.getX() + r.getWidth() * d / (float)(FreezeDsp::kDisplay - 1); };
        g.setColour(hairline.withAlpha(0.7f));
        for (double f : { 100.0, 1000.0, 10000.0 }) { const float x = r.getX() + r.getWidth() * (float)(std::log(f / 20) / std::log(1000.0)); g.drawVerticalLine((int)x, r.getY(), r.getBottom()); }
        for (float db : { -24.0f, -48.0f, -72.0f }) g.drawHorizontalLine((int)Y(db), r.getX(), r.getRight());
        g.setFont(station::mono(9.0f)); g.setColour(faint);
        int i = 0; for (const char* t : { "100", "1k", "10k" }) { const double f = i == 0 ? 100 : i == 1 ? 1000 : 10000; i++;
            g.drawText(t, juce::Rectangle<float>(r.getX() + r.getWidth() * (float)(std::log(f / 20) / std::log(1000.0)) + 3, r.getBottom() - 12, 40, 12), juce::Justification::centredLeft); }
        juce::Path pin, pout;
        for (int d = 0; d < FreezeDsp::kDisplay; d++) {
            if (d == 0) { pin.startNewSubPath(X(d), Y(inS[0])); pout.startNewSubPath(X(d), Y(outS[0])); }
            else { pin.lineTo(X(d), Y(inS[(size_t)d])); pout.lineTo(X(d), Y(outS[(size_t)d])); }
        }
        juce::Path fill(pout); fill.lineTo(r.getRight(), r.getBottom()); fill.lineTo(r.getX(), r.getBottom()); fill.closeSubPath();
        const float fz = proc.frozen.load();
        g.setGradientFill(juce::ColourGradient(kAccent.withAlpha(0.30f + 0.25f * fz), 0, r.getY(), kAccent.withAlpha(0.04f), 0, r.getBottom(), false));
        g.fillPath(fill);
        g.setColour(kAccent); g.strokePath(pout, juce::PathStrokeType(1.8f));
        g.setColour(ink.withAlpha(0.35f)); g.strokePath(pin, juce::PathStrokeType(1.0f));
        station::drawCaps(g, "Input  /  output", r.withHeight(12), juce::Justification::centredLeft, 8.5f, dim);
    }
private:
    FreezeProcessor& proc; std::array<float, FreezeDsp::kDisplay> inS{}, outS{};
};

// The big freeze key: a metal plate that turns dark and glows in the accent while frozen.
class FreezeKey : public juce::Component {
public:
    explicit FreezeKey(FreezeProcessor& p) : proc(p) {}
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat().reduced(10);
        const bool on = proc.p("freeze") > 0.5f;
        const float fz = proc.frozen.load();
        station::drawGlow(g, r, 16, kAccent, fz);
        if (fz > 0.02f || on) {
            station::drawShadow(g, r, 16, 0.6f);
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xff3c424b), r.getX(), r.getY(), juce::Colour(0xff22262c), r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle(r, 16);
            station::drawBrushed(g, r, 16, 0.6f);
            g.setColour(kAccent.withAlpha(0.18f + 0.5f * fz)); g.fillRoundedRectangle(r.reduced(3), 13);
            g.setColour(juce::Colour(0xff15181d)); g.drawRoundedRectangle(r.reduced(0.5f), 16, 1.0f);
        } else station::drawPlate(g, r, 16, 1.0f);
        const bool lit = fz > 0.5f;
        g.setColour(lit ? juce::Colours::white : ink);
        g.setFont(juce::Font(station::sans(30.0f, station::bold)).withExtraKerningFactor(0.08f));
        g.drawText(lit ? "FROZEN" : "FREEZE", r.withTrimmedBottom(r.getHeight() * 0.25f), juce::Justification::centred);
        station::drawCaps(g, proc.p("midi") > 0.5f ? "Click, or hold a MIDI note" : "Click to hold the sound", r.removeFromBottom(r.getHeight() * 0.32f), juce::Justification::centred, 8.5f,
                          lit ? juce::Colours::white.withAlpha(0.75f) : dim);
    }
    // A click toggles Freeze. The edit is held open while the mouse is down, like turning a knob, so FL's
    // "Last tweaked" and automation recording pick it up.
    void mouseDown(const juce::MouseEvent&) override {
        if (auto* q = proc.apvts.getParameter("freeze")) { q->beginChangeGesture(); q->setValueNotifyingHost(q->getValue() > 0.5f ? 0.0f : 1.0f); inGesture = true; }
        repaint();
    }
    void mouseUp(const juce::MouseEvent&) override { endGesture(); }
    ~FreezeKey() override { endGesture(); }
private:
    void endGesture() { if (inGesture) if (auto* q = proc.apvts.getParameter("freeze")) q->endChangeGesture(); inGesture = false; }
    FreezeProcessor& proc; bool inGesture = false;
};

class FreezeEditor : public Editor {
public:
    explicit FreezeEditor(FreezeProcessor& p)
        : Editor(p, "Freeze", "Spectral freeze and blur", kAccent, 1060, 640), fp(p), spectrum(p), key(p),
          fade(p.apvts, "fade", "Fade"), blur(p.apvts, "blur", "Blur"), smear(p.apvts, "smear", "Smear"), shift(p.apvts, "shift", "Shift"),
          tilt(p.apvts, "tilt", "Tilt"), width(p.apvts, "width", "Width"), mix(p.apvts, "mix", "Mix"), output(p.apvts, "output", "Output"),
          size(p.apvts, "size"), midi(p.apvts, "midi", "MIDI hold") {
        for (juce::Component* c : std::initializer_list<juce::Component*>{ &spectrum, &key, &fade, &blur, &smear, &shift, &tilt, &width, &mix, &output, &size, &midi })
            body.addAndMakeVisible(c);
        midi.button.setTooltip("Freeze while any MIDI note is held (route a MIDI channel to this effect in FL)");
        setReady();
    }
protected:
    void layout(juce::Rectangle<int> r) override {
        auto top = r.removeFromTop(300);
        keyArea = top.removeFromLeft(300); top.removeFromLeft(12); specArea = top;
        key.setBounds(keyArea.reduced(14, 12).withTrimmedTop(station::kModuleTitle - 12));
        spectrum.setBounds(specArea.reduced(14, 12).withTrimmedTop(station::kModuleTitle - 12));
        r.removeFromTop(12);
        controlsArea = r;
        auto k = r.reduced(16, 12).withTrimmedTop(station::kModuleTitle - 8);
        auto right = k.removeFromRight(300);
        sizeArea = right.removeFromTop(48); size.setBounds(sizeArea.withTrimmedTop(14));
        right.removeFromTop(16); midi.setBounds(right.removeFromTop(30));
        k.removeFromRight(16);
        const int w = k.getWidth() / 8;
        for (Dial* d : { &fade, &blur, &smear, &shift, &tilt, &width, &mix, &output }) d->setBounds(k.removeFromLeft(w));
    }
    void paintBody(juce::Graphics& g) override {
        module(g, keyArea, "Hold", "FZ-01");
        module(g, specArea, "Spectrum", "FZ-02");
        module(g, controlsArea, "Controls", "FZ-03");
        station::drawCaps(g, "Resolution (FFT size)", sizeArea.withHeight(12).toFloat().translated(2, 0), juce::Justification::centredLeft, 8.5f, dim);
    }
    void tick() override { spectrum.tick(); key.repaint(); }
private:
    FreezeProcessor& fp; Spectrum spectrum; FreezeKey key;
    Dial fade, blur, smear, shift, tilt, width, mix, output; Segments size; Switch midi;
    juce::Rectangle<int> keyArea, specArea, controlsArea, sizeArea;
};

juce::AudioProcessorEditor* FreezeProcessor::createEditor() { return new FreezeEditor(*this); }
} // namespace

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FreezeProcessor(); }
