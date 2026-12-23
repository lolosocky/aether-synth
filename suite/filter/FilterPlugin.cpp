// LGN Filter: two multimode filters (fifteen models), five routings and a one-knob DJ mode, swept by an LFO, an envelope
// follower (own input or sidechain), a sixteen-step sequencer, MIDI keytracking and a MIDI ADSR.
#include "../common/Suite.h"
#include "../dsp/Filter.h"

namespace {
#include "Presets.inc"
using namespace lgn;
using station::ink; using station::dim; using station::faint; using station::hairline;

const juce::Colour kAccent{ 0xffff7a3d };   // amber
const juce::Colour kAccentB{ 0xff5aa9ff };  // filter B: blue
const char* const kDivNames[] = { "4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/8", "1/16", "1/32", "1/2T", "1/4T", "1/8T", "1/16T", "1/2D", "1/4D", "1/8D" };
const double kDivBeats[] = { 16, 8, 4, 2, 1, 0.5, 0.25, 0.125, 4.0 / 3, 2.0 / 3, 1.0 / 3, 1.0 / 6, 3, 1.5, 0.75 };
constexpr int kDivs = 15;
const char* const kStepIds[16] = { "s1", "s2", "s3", "s4", "s5", "s6", "s7", "s8", "s9", "s10", "s11", "s12", "s13", "s14", "s15", "s16" };

juce::StringArray modelNames() { juce::StringArray a; for (int i = 0; i < fmCount; i++) a.add(filterModelNames()[i]); return a; }

class FilterProcessor : public Processor {
public:
    FilterProcessor()
        : Processor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                     .withOutput("Output", juce::AudioChannelSet::stereo(), true)
                                     .withInput("Sidechain", juce::AudioChannelSet::stereo(), false),
                    "LGNFilter", layout()) { setPresets(factoryPresets(), presetKeep()); }
    static param::Layout layout() {
        param::Layout l;
        param::addChoice(l, "mode", "Mode", { "Classic", "DJ" }, 0);
        param::add(l, "dj", "DJ Filter", { -100, 100, 0.1f }, 0, "", 1);
        param::addChoice(l, "routing", "Routing", { "Single", "Serial", "Parallel", "Stereo L/R", "Mid/Side" }, 0);
        param::addChoice(l, "atype", "A Model", modelNames(), fmLadder);
        param::addHz(l, "acut", "A Cutoff", 20, 20000, 1200);
        param::addPct(l, "ares", "A Resonance", 30);
        param::addPct(l, "adrive", "A Drive", 0);
        param::addBool(l, "bon", "B On", false);
        param::addChoice(l, "btype", "B Model", modelNames(), fmHp12);
        param::addHz(l, "bcut", "B Cutoff", 20, 20000, 200);
        param::addPct(l, "bres", "B Resonance", 20);
        param::addPct(l, "bdrive", "B Drive", 0);
        param::add(l, "bmod", "B Mod Amount", { -100, 100, 1 }, 100, "%", 0);
        param::addBool(l, "blink", "B Follows A", false);
        param::add(l, "blinkoct", "B Offset", { -4, 4, 0.01f }, 1, "oct", 2);
        param::add(l, "spread", "Stereo Spread", { -2, 2, 0.01f }, 0, "oct", 2);
        param::addChoice(l, "lfoshape", "LFO Shape", { "Sine", "Triangle", "Saw Up", "Saw Down", "Square", "S&H", "Smooth Random" }, 0);
        param::add(l, "lforate", "LFO Rate", param::logRange(0.02f, 20.0f), 1.0f, "Hz", 2);
        param::addBool(l, "lfosync", "LFO Sync", true);
        param::addChoice(l, "lfodiv", "LFO Division", juce::StringArray(kDivNames, kDivs), 2);
        param::add(l, "lfodepth", "LFO Depth", { -100, 100, 0.1f }, 0, "%", 1);
        param::add(l, "lfostereo", "LFO Stereo", { 0, 180, 1 }, 0, "deg", 0);
        param::add(l, "envatk", "Env Attack", param::logRange(0.1f, 200.0f), 5, "ms", 1);
        param::add(l, "envrel", "Env Release", param::logRange(5.0f, 2000.0f), 150, "ms", 0);
        param::addPct(l, "envsens", "Env Sensitivity", 50);
        param::add(l, "envdepth", "Env Depth", { -100, 100, 0.1f }, 0, "%", 1);
        param::addBool(l, "envside", "Env Sidechain", false);
        param::addChoice(l, "seqsteps", "Steps", { "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16" }, 15);
        param::addChoice(l, "seqdiv", "Step Length", juce::StringArray(kDivNames, kDivs), 6);
        param::addPct(l, "seqglide", "Step Glide", 10);
        param::add(l, "seqdepth", "Step Depth", { -100, 100, 0.1f }, 0, "%", 1);
        for (int i = 0; i < 16; i++) param::add(l, kStepIds[i], (juce::String("Step ") + juce::String(i + 1)).toRawUTF8(), { -100, 100, 0.1f }, 0, "%", 0);
        param::addPct(l, "keytrack", "Keytrack", 0);
        param::add(l, "adsra", "ADSR Attack", param::logRange(0.5f, 2000.0f), 5, "ms", 1);
        param::add(l, "adsrd", "ADSR Decay", param::logRange(5.0f, 4000.0f), 300, "ms", 0);
        param::addPct(l, "adsrs", "ADSR Sustain", 0);
        param::add(l, "adsrr", "ADSR Release", param::logRange(5.0f, 4000.0f), 300, "ms", 0);
        param::add(l, "adsrdepth", "ADSR Depth", { -100, 100, 0.1f }, 0, "%", 1);
        param::addBool(l, "hq", "Oversampling", false);
        param::addBool(l, "autogain", "Auto Gain", true);
        param::addPct(l, "mix", "Mix", 100);
        param::addDb(l, "output", "Output", -24, 12, 0);
        return l;
    }
    FilterSettings settings() const {
        FilterSettings s;
        s.dj = juce::roundToInt(p("mode")) == 1; s.djPos = p("dj") / 100.0;
        s.routing = juce::roundToInt(p("routing"));
        s.a = { juce::roundToInt(p("atype")), p("acut"), p("ares") / 100.0, p("adrive") / 100.0, true };
        s.b = { juce::roundToInt(p("btype")), p("bcut"), p("bres") / 100.0, p("bdrive") / 100.0, p("bon") > 0.5f };
        s.bMod = p("bmod") / 100.0; s.linkB = p("blink") > 0.5f; s.linkOct = p("blinkoct"); s.spreadOct = p("spread");
        s.lfoShape = juce::roundToInt(p("lfoshape")); s.lfoHz = p("lforate"); s.lfoSync = p("lfosync") > 0.5f;
        s.lfoBeats = kDivBeats[juce::jlimit(0, kDivs - 1, juce::roundToInt(p("lfodiv")))];
        s.lfoOct = p("lfodepth") / 100.0 * 5.0; s.lfoStereo = p("lfostereo") / 360.0;
        s.envAtkMs = p("envatk"); s.envRelMs = p("envrel"); s.envSens = p("envsens") / 100.0; s.envOct = p("envdepth") / 100.0 * 5.0; s.envSide = p("envside") > 0.5f;
        s.numSteps = 1 + juce::roundToInt(p("seqsteps")); s.stepBeats = kDivBeats[juce::jlimit(0, kDivs - 1, juce::roundToInt(p("seqdiv")))];
        s.stepGlide = p("seqglide") / 100.0; s.stepOct = p("seqdepth") / 100.0 * 4.0;
        for (int i = 0; i < 16; i++) s.steps[(size_t)i] = p(kStepIds[i]) / 100.0;
        s.keytrack = p("keytrack") / 100.0; s.adsrA = p("adsra"); s.adsrD = p("adsrd"); s.adsrS = p("adsrs") / 100.0; s.adsrR = p("adsrr");
        s.adsrOct = p("adsrdepth") / 100.0 * 6.0;
        s.hq = p("hq") > 0.5f; s.autoGain = p("autogain") > 0.5f; s.mix = p("mix") / 100.0; s.outputDb = p("output");
        return s;
    }
    bool isBusesLayoutSupported(const BusesLayout& b) const override {
        const auto in = b.getMainInputChannelSet(), out = b.getMainOutputChannelSet();
        if (in != out || (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())) return false;
        if (b.inputBuses.size() > 1) { const auto sc = b.inputBuses[1]; return sc.isDisabled() || sc == juce::AudioChannelSet::mono() || sc == juce::AudioChannelSet::stereo(); }
        return true;
    }
    void prepareToPlay(double sr, int) override { dsp.set(settings()); dsp.prepare(sr); setLatencySamples(dsp.latencySamples()); }
    void processAudio(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) override {
        juce::ScopedNoDenormals nd;
        const int n = buf.getNumSamples(), mainCh = juce::jmin(2, getMainBusNumInputChannels());
        double ppq = 0; bool playing = false;
        if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) {
            if (auto b = pos->getBpm()) bpm = juce::jlimit(20.0, 400.0, *b);
            if (auto q = pos->getPpqPosition()) ppq = *q;
            playing = pos->getIsPlaying();
        }
        meterInput(buf, n);
        const auto s = settings();
        dsp.set(s);
        if (dsp.latencySamples() != getLatencySamples()) setLatencySamples(dsp.latencySamples());
        for (const auto m : midi) {
            const auto msg = m.getMessage();
            if (msg.isNoteOn()) dsp.noteOn(msg.getNoteNumber(), msg.getFloatVelocity());
            else if (msg.isNoteOff()) dsp.noteOff(msg.getNoteNumber());
            else if (msg.isAllNotesOff() || msg.isAllSoundOff()) dsp.allNotesOff();
        }
        // the sidechain (a second input bus), when the host feeds one
        const float* side[2] = { nullptr, nullptr }; int nside = 0;
        if (getBusCount(true) > 1 && getBus(true, 1)->isEnabled()) {
            const int off = getChannelIndexInProcessBlockBuffer(true, 1, 0);
            nside = juce::jmin(2, getBus(true, 1)->getNumberOfChannels());
            for (int c = 0; c < nside; c++) side[c] = buf.getReadPointer(off + c);
        }
        if (mainCh == 0) return;
        float* ptrs[2] = { buf.getWritePointer(0), mainCh > 1 ? buf.getWritePointer(1) : nullptr };
        dsp.process(ptrs, mainCh, n, side, nside, ppq, bpm, playing);
        for (int c = getMainBusNumInputChannels(); c < getMainBusNumOutputChannels(); c++) buf.clear(c, 0, n);
        meterOutput(buf, n);
    }
    double getTailLengthSeconds() const override { return 0.5; }
    juce::AudioProcessorEditor* createEditor() override;
    FilterDsp dsp;
private:
    double bpm = 120;
};

// The response: filter A (amber) and B (blue) as they are right now, modulation included, on a log frequency axis.
class Response : public juce::Component {
public:
    explicit Response(FilterProcessor& p) : proc(p) {}
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        station::drawWell(g, r, 8);
        r = r.reduced(14, 16);
        const double sr = juce::jmax(44100.0, proc.dsp.sampleRate());
        auto X = [&](double f) { return r.getX() + (float)(std::log(f / 20.0) / std::log(1000.0)) * r.getWidth(); };
        auto Y = [&](double db) { return r.getCentreY() - (float)(db / 30.0) * r.getHeight() * 0.5f; };
        g.setColour(hairline);
        for (double f : { 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0 }) g.drawVerticalLine((int)X(f), r.getY(), r.getBottom());
        for (double db : { -24.0, -12.0, 0.0, 12.0, 24.0 }) g.drawHorizontalLine((int)Y(db), r.getX(), r.getRight());
        for (auto [f, t] : { std::pair{ 100.0, "100" }, { 1000.0, "1k" }, { 10000.0, "10k" } })
            station::drawCaps(g, t, juce::Rectangle<float>(30, 12).withCentre({ X(f), r.getBottom() + 7 }), juce::Justification::centred, 8.0f, dim);
        const auto s = proc.settings();
        const double cA = proc.dsp.uiCutA.load(), cB = proc.dsp.uiCutB.load();
        const int mA = s.dj ? (s.djPos < 0 ? fmLp24 : fmHp24) : s.a.model;
        auto curve = [&](int model, double fc, double res, juce::Colour col, float w, std::function<double(double)> extra) {
            juce::Path pth; bool first = true;
            for (int k = 0; k <= 240; k++) {
                const double f = 20.0 * std::pow(1000.0, k / 240.0);
                double m = flt::magnitude(model, f, fc, res, sr);
                if (extra) m = extra(m);
                const float y = juce::jlimit(r.getY(), r.getBottom(), Y(20 * std::log10(std::max(1e-6, m))));
                if (first) { pth.startNewSubPath(X(f), y); first = false; } else pth.lineTo(X(f), y);
            }
            juce::Path fill(pth); fill.lineTo(r.getRight(), r.getBottom()); fill.lineTo(r.getX(), r.getBottom()); fill.closeSubPath();
            g.setColour(col.withAlpha(0.10f)); g.fillPath(fill);
            g.setColour(col); g.strokePath(pth, juce::PathStrokeType(w));
        };
        const bool djFlat = s.dj && std::abs(s.djPos) < 0.01;
        if (!djFlat) curve(mA, cA, s.a.res, kAccent, 2.0f, nullptr);
        else { g.setColour(kAccent); g.drawHorizontalLine((int)Y(0), r.getX(), r.getRight()); }
        if (!s.dj && s.b.on && s.routing != frSingle) curve(s.b.model, cB, s.b.res, kAccentB, 1.6f, nullptr);
        // cutoff markers
        auto marker = [&](double f, juce::Colour c, const char* t) {
            const float x = X(juce::jlimit(20.0, 20000.0, f));
            g.setColour(c.withAlpha(0.6f)); g.drawVerticalLine((int)x, r.getY(), r.getBottom());
            station::drawGlow(g, juce::Rectangle<float>(10, 10).withCentre({ x, r.getY() + 6 }), 5, c, 0.8f);
            station::drawCaps(g, t, juce::Rectangle<float>(16, 12).withCentre({ x, r.getY() - 6 }), juce::Justification::centred, 8.0f, c);
        };
        if (!djFlat) marker(cA, kAccent, "A");
        if (!s.dj && s.b.on && s.routing != frSingle) marker(cB, kAccentB, "B");
        const juce::String routes[] = { "Single", "Serial", "Parallel", "Stereo L/R", "Mid/Side" };
        station::drawCaps(g, s.dj ? juce::String("DJ  ") + (s.djPos < 0 ? "low-pass" : s.djPos > 0 ? "high-pass" : "open") : routes[juce::jlimit(0, 4, s.routing)],
                          getLocalBounds().toFloat().reduced(14, 4).withHeight(12), juce::Justification::centredRight, 8.5f, dim);
    }
private:
    FilterProcessor& proc;
};

// Sixteen bars, drawn by dragging across them; the playing step glows.
class StepBars : public juce::Component {
public:
    explicit StepBars(FilterProcessor& p) : proc(p) {}
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        station::drawWell(g, r, 6);
        r = r.reduced(8, 8);
        const int ns = 1 + juce::roundToInt(proc.p("seqsteps"));
        const float w = r.getWidth() / 16.0f, mid = r.getCentreY();
        g.setColour(hairline); g.drawHorizontalLine((int)mid, r.getX(), r.getRight());
        for (int i = 0; i < 16; i++) {
            const float v = proc.p(kStepIds[i]) / 100.0f;
            auto bar = juce::Rectangle<float>(r.getX() + i * w + 2, v >= 0 ? mid - v * r.getHeight() * 0.5f : mid, w - 4, std::abs(v) * r.getHeight() * 0.5f + 1);
            g.setColour(i < ns ? kAccent.withAlpha(0.85f) : faint);
            g.fillRoundedRectangle(bar, 2);
        }
    }
    void mouseDown(const juce::MouseEvent& e) override { drag(e); }
    void mouseDrag(const juce::MouseEvent& e) override { drag(e); }
private:
    void drag(const juce::MouseEvent& e) {
        auto r = getLocalBounds().toFloat().reduced(8, 8);
        const int i = juce::jlimit(0, 15, (int)((e.position.x - r.getX()) / (r.getWidth() / 16.0f)));
        const float v = juce::jlimit(-1.0f, 1.0f, (r.getCentreY() - e.position.y) / (r.getHeight() * 0.5f));
        if (auto* prm = proc.apvts.getParameter(kStepIds[i])) prm->setValueNotifyingHost(prm->convertTo0to1(v * 100.0f));
        repaint();
    }
    FilterProcessor& proc;
};

class FilterEditor : public Editor {
public:
    explicit FilterEditor(FilterProcessor& p)
        : Editor(p, "Filter", "Two filters  /  fifteen models  /  LFO, envelope, steps, MIDI", kAccent, 1180, 860), fp(p), resp(p), bars(p),
          mode(p.apvts, "mode"), routing(p.apvts, "routing", "Routing"), dj(p.apvts, "dj", "DJ Filter"),
          atype(p.apvts, "atype", "Model"), acut(p.apvts, "acut", "Cutoff"), ares(p.apvts, "ares", "Resonance"), adrive(p.apvts, "adrive", "Drive"),
          bon(p.apvts, "bon", "Filter B on"), btype(p.apvts, "btype", "Model"), bcut(p.apvts, "bcut", "Cutoff"), bres(p.apvts, "bres", "Resonance"),
          bdrive(p.apvts, "bdrive", "Drive"), bmod(p.apvts, "bmod", "Mod"), blink(p.apvts, "blink", "Follow A"), blinkoct(p.apvts, "blinkoct", "Offset"),
          lfoshape(p.apvts, "lfoshape", "Shape"), lforate(p.apvts, "lforate", "Rate", true), lfosync(p.apvts, "lfosync", "Sync"), lfodiv(p.apvts, "lfodiv", "Division"),
          lfodepth(p.apvts, "lfodepth", "Depth", true), lfostereo(p.apvts, "lfostereo", "Stereo", true),
          envatk(p.apvts, "envatk", "Attack", true), envrel(p.apvts, "envrel", "Release", true), envsens(p.apvts, "envsens", "Sens", true),
          envdepth(p.apvts, "envdepth", "Depth", true), envside(p.apvts, "envside", "Sidechain"),
          seqsteps(p.apvts, "seqsteps", "Steps"), seqdiv(p.apvts, "seqdiv", "Length"), seqglide(p.apvts, "seqglide", "Glide", true), seqdepth(p.apvts, "seqdepth", "Depth", true),
          keytrack(p.apvts, "keytrack", "Keytrack", true), adsra(p.apvts, "adsra", "A", true), adsrd(p.apvts, "adsrd", "D", true), adsrs(p.apvts, "adsrs", "S", true),
          adsrr(p.apvts, "adsrr", "R", true), adsrdepth(p.apvts, "adsrdepth", "Depth", true),
          spread(p.apvts, "spread", "Spread"), mix(p.apvts, "mix", "Mix"), output(p.apvts, "output", "Output"), hq(p.apvts, "hq", "2x oversampling"), autogain(p.apvts, "autogain", "Auto gain") {
        for (juce::Component* c : std::initializer_list<juce::Component*>{ &resp, &bars, &mode, &routing, &dj, &atype, &acut, &ares, &adrive, &bon, &btype, &bcut, &bres, &bdrive, &bmod,
                                                                         &blink, &blinkoct, &lfoshape, &lforate, &lfosync, &lfodiv, &lfodepth, &lfostereo, &envatk, &envrel, &envsens, &envdepth,
                                                                         &envside, &seqsteps, &seqdiv, &seqglide, &seqdepth, &keytrack, &adsra, &adsrd, &adsrs, &adsrr, &adsrdepth,
                                                                         &spread, &mix, &output, &hq, &autogain })
            body.addAndMakeVisible(c);
        dj.slider.setTooltip("DJ mode: left sweeps a low-pass down, right sweeps a high-pass up, the middle is open");
        envside.button.setTooltip("Follow the sidechain input instead of the audio being filtered (route a kick or a loop to it)");
        bmod.slider.setTooltip("How much of the modulation reaches B; negative sweeps B the other way");
        keytrack.slider.setTooltip("Play the cutoff from MIDI: notes above C3 open the filter, notes below close it");
        hq.button.setTooltip("Runs the filters at twice the sample rate: cleaner drive and resonance at high cutoffs (adds a little latency)");
        autogain.button.setTooltip("Keeps the level steady while you sweep and drive");
        setReady();
    }
protected:
    void layout(juce::Rectangle<int> r) override {
        auto top = r.removeFromTop(250);
        auto side = top.removeFromRight(250); modeArea = side; top.removeFromRight(12); respArea = top;
        resp.setBounds(respArea.reduced(14, 12).withTrimmedTop(station::kModuleTitle - 12));
        auto m = side.reduced(16, 12).withTrimmedTop(station::kModuleTitle - 8);
        mode.setBounds(m.removeFromTop(32)); m.removeFromTop(8);
        routing.setBounds(m.removeFromTop(52)); m.removeFromTop(4);
        dj.setBounds(m);
        r.removeFromTop(12);
        auto mid = r.removeFromTop(190);
        aArea = mid.removeFromLeft(mid.getWidth() * 5 / 12); mid.removeFromLeft(12);
        bArea = mid.removeFromLeft(mid.getWidth() * 7 / 11); mid.removeFromLeft(12); outArea = mid;
        { auto a = aArea.reduced(16, 12).withTrimmedTop(station::kModuleTitle - 8);
          atype.setBounds(a.removeFromLeft(130).removeFromTop(52)); a.removeFromLeft(8);
          const int w = a.getWidth() / 3; for (Dial* d : { &acut, &ares, &adrive }) d->setBounds(a.removeFromLeft(w)); }
        { auto b = bArea.reduced(16, 12).withTrimmedTop(station::kModuleTitle - 8);
          auto c = b.removeFromLeft(118); bon.setBounds(c.removeFromTop(28)); c.removeFromTop(4); btype.setBounds(c.removeFromTop(52)); c.removeFromTop(4); blink.setBounds(c.removeFromTop(28));
          b.removeFromLeft(8); const int w = b.getWidth() / 5; for (Dial* d : { &bcut, &bres, &bdrive, &bmod, &blinkoct }) d->setBounds(b.removeFromLeft(w)); }
        { auto o = outArea.reduced(16, 12).withTrimmedTop(station::kModuleTitle - 8);
          auto sw = o.removeFromBottom(28); hq.setBounds(sw.removeFromLeft(sw.getWidth() / 2)); autogain.setBounds(sw); o.removeFromBottom(4);
          const int w = o.getWidth() / 3; for (Dial* d : { &spread, &mix, &output }) d->setBounds(o.removeFromLeft(w)); }
        r.removeFromTop(12);
        auto bot = r;
        const int colW = (bot.getWidth() - 36) / 4;
        lfoArea = bot.removeFromLeft(colW); bot.removeFromLeft(12); envArea = bot.removeFromLeft(colW); bot.removeFromLeft(12);
        seqArea = bot.removeFromLeft(colW); bot.removeFromLeft(12); midiArea = bot;
        { auto a = lfoArea.reduced(14, 12).withTrimmedTop(station::kModuleTitle - 8);
          auto row = a.removeFromTop(52); lfoshape.setBounds(row.removeFromLeft(row.getWidth() / 2 - 4)); row.removeFromLeft(8); lfodiv.setBounds(row);
          a.removeFromTop(4); lfosync.setBounds(a.removeFromTop(26)); a.removeFromTop(4);
          const int w = a.getWidth() / 3; for (Dial* d : { &lforate, &lfodepth, &lfostereo }) d->setBounds(a.removeFromLeft(w)); }
        { auto a = envArea.reduced(14, 12).withTrimmedTop(station::kModuleTitle - 8);
          envside.setBounds(a.removeFromTop(26)); a.removeFromTop(6);
          auto row1 = a.removeFromTop(a.getHeight() / 2); const int w = row1.getWidth() / 2;
          envatk.setBounds(row1.removeFromLeft(w)); envrel.setBounds(row1);
          envsens.setBounds(a.removeFromLeft(w)); envdepth.setBounds(a); }
        { auto a = seqArea.reduced(14, 12).withTrimmedTop(station::kModuleTitle - 8);
          bars.setBounds(a.removeFromTop(92)); a.removeFromTop(6);
          auto row = a.removeFromTop(52); seqsteps.setBounds(row.removeFromLeft(row.getWidth() / 2 - 4)); row.removeFromLeft(8); seqdiv.setBounds(row);
          a.removeFromTop(4); const int w = a.getWidth() / 2; seqglide.setBounds(a.removeFromLeft(w)); seqdepth.setBounds(a); }
        { auto a = midiArea.reduced(14, 12).withTrimmedTop(station::kModuleTitle - 8);
          auto row1 = a.removeFromTop(a.getHeight() / 2); const int w = row1.getWidth() / 3;
          keytrack.setBounds(row1.removeFromLeft(w)); adsrdepth.setBounds(row1.removeFromLeft(w)); adsra.setBounds(row1);
          adsrd.setBounds(a.removeFromLeft(w)); adsrs.setBounds(a.removeFromLeft(w)); adsrr.setBounds(a); }
    }
    void paintBody(juce::Graphics& g) override {
        module(g, respArea, "Response", "FL-01");
        module(g, modeArea, "Mode", "FL-02");
        module(g, aArea, "Filter A", "FL-03");
        module(g, bArea, "Filter B", "FL-04");
        module(g, outArea, "Output", "FL-05");
        module(g, lfoArea, "LFO", "FL-06");
        module(g, envArea, "Envelope follower", "FL-07");
        module(g, seqArea, "Steps", "FL-08");
        module(g, midiArea, "MIDI  /  keytrack + ADSR", "FL-09");
        // live modulation meters next to the module titles
        auto meter = [&](juce::Rectangle<int> area, float v, bool bipolar) {
            auto m = area.reduced(16, 0).withHeight(4).withY(area.getY() + 30).toFloat();
            m = m.withLeft(m.getRight() - 70);
            g.setColour(hairline); g.fillRoundedRectangle(m, 2);
            auto f = bipolar ? m.withWidth(m.getWidth() * 0.5f * std::abs(v)).withX(v >= 0 ? m.getCentreX() : m.getCentreX() - m.getWidth() * 0.5f * std::abs(v)) : m.withWidth(m.getWidth() * juce::jlimit(0.0f, 1.0f, v));
            g.setColour(kAccent); g.fillRoundedRectangle(f, 2);
        };
        meter(envArea, fp.dsp.uiEnv.load(), false);
        meter(seqArea, fp.dsp.uiSeq.load(), true);
        meter(midiArea, fp.dsp.uiAdsr.load(), false);
    }
    void tick() override {
        resp.repaint(); bars.repaint(); repaintBody();
        const bool djMode = juce::roundToInt(fp.p("mode")) == 1;
        dj.setEnabled(djMode); routing.setEnabled(!djMode);
        for (juce::Component* c : std::initializer_list<juce::Component*>{ &atype, &acut }) c->setEnabled(!djMode);
        const bool bUsed = !djMode && fp.p("bon") > 0.5f && juce::roundToInt(fp.p("routing")) != frSingle;
        for (juce::Component* c : std::initializer_list<juce::Component*>{ &btype, &bres, &bdrive, &bmod, &blink }) c->setAlpha(bUsed ? 1.0f : 0.4f);
        const bool linked = fp.p("blink") > 0.5f;
        bcut.setAlpha(bUsed && !linked ? 1.0f : 0.4f); blinkoct.setAlpha(bUsed && linked ? 1.0f : 0.4f);
        const bool synced = fp.p("lfosync") > 0.5f; lforate.setEnabled(!synced); lfodiv.setEnabled(synced);
    }
private:
    void repaintBody() { body.repaint(envArea.withHeight(40)); body.repaint(seqArea.withHeight(40)); body.repaint(midiArea.withHeight(40)); }
    FilterProcessor& fp; Response resp; StepBars bars;
    Segments mode; Choice routing; Dial dj;
    Choice atype; Dial acut, ares, adrive;
    Switch bon; Choice btype; Dial bcut, bres, bdrive, bmod; Switch blink; Dial blinkoct;
    Choice lfoshape; Dial lforate; Switch lfosync; Choice lfodiv; Dial lfodepth, lfostereo;
    Dial envatk, envrel, envsens, envdepth; Switch envside;
    Choice seqsteps, seqdiv; Dial seqglide, seqdepth;
    Dial keytrack, adsra, adsrd, adsrs, adsrr, adsrdepth;
    Dial spread, mix, output; Switch hq, autogain;
    juce::Rectangle<int> respArea, modeArea, aArea, bArea, outArea, lfoArea, envArea, seqArea, midiArea;
};

juce::AudioProcessorEditor* FilterProcessor::createEditor() { return new FilterEditor(*this); }
} // namespace

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FilterProcessor(); }
