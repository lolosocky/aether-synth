// LGN Motion: effect automation without automation clips. Eight drawable lanes drive 23 effects in time with
// FL Studio's song position; twenty Moves play one-shot gestures from pads, piano-roll notes or one automatable
// parameter; an XY pad performs any two effects live, and Catch turns the last bars of that performance into lanes.
#include "../common/Suite.h"
#include "../dsp/Motion.h"

namespace {
#include "Presets.inc"
using namespace lgn;
using namespace lgn::motion;
using station::ink; using station::dim; using station::faint; using station::hairline;

const juce::Colour kAccent{ 0xff9cf23a };   // lime
const juce::Colour kLaneCol[kLanes] = { juce::Colour(0xff9cf23a), juce::Colour(0xff35d0ff), juce::Colour(0xffff8a3d), juce::Colour(0xffd36bff),
                                        juce::Colour(0xffffd23d), juce::Colour(0xffff4f7b), juce::Colour(0xff3dffb0), juce::Colour(0xffb8b2a6) };
const char* const kLenNames[] = { "1/16", "1/8T", "1/8", "1/4T", "1/4", "1/2", "3/4 bar", "1 bar", "2 bars", "4 bars", "8 bars", "16 bars", "32 bars" };
const double kLenBeats[] = { 0.25, 1.0 / 3, 0.5, 2.0 / 3, 1, 2, 3, 4, 8, 16, 32, 64, 128 };
constexpr int kLens = 13;
const char* const kQuantNames[] = { "Off", "1/16", "1/8", "1/4", "1/2", "1 bar" };
const double kQuantBeats[] = { 0, 0.25, 0.5, 1, 2, 4 };
const char* const kDelayNames[] = { "1/16", "1/8T", "1/8", "1/8D", "1/4T", "1/4", "1/4D", "1/2" };
const double kDelayBeats[] = { 0.25, 1.0 / 3, 0.5, 0.75, 2.0 / 3, 1, 1.5, 2 };

juce::String lid(int lane, const char* what) { return "l" + juce::String(lane + 1) + what; }
juce::StringArray targetNames(bool withNone) { juce::StringArray a; if (withNone) a.add("None"); for (int t = 0; t < tCount; t++) a.add(info(t).name); return a; }
juce::StringArray shapeNames() { juce::StringArray a; for (auto& s : Shapes::get().list) a.add(s.name); a.add("Custom"); return a; }
int customShape() { return (int)Shapes::get().list.size(); }
// FL Studio names middle C (MIDI 60) C5
juce::String noteName(int m) { static const char* n[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; return juce::String(n[m % 12]) + juce::String(m / 12); }

juce::String curveToString(const Curve& c) {
    juce::String s;
    for (int i = 0; i < c.n; i++) s << juce::String(c.p[(size_t)i].x, 5) << "," << juce::String(c.p[(size_t)i].y, 5) << "," << juce::String(c.p[(size_t)i].t, 3) << ";";
    return s;
}
Curve curveFromString(const juce::String& s) {
    Curve c;
    for (auto& tok : juce::StringArray::fromTokens(s, ";", "")) {
        auto v = juce::StringArray::fromTokens(tok, ",", "");
        if (v.size() >= 2) c.add(v[0].getDoubleValue(), v[1].getDoubleValue(), v.size() > 2 ? v[2].getDoubleValue() : 0.0);
    }
    c.ensureEnds();
    return c;
}

class MotionProcessor : public Processor {
public:
    MotionProcessor() : Processor("LGNMotion", layout()) {
        for (int i = 0; i < kLanes; i++) { curves[(size_t)i] = Shapes::get().list[0].c; dirty[(size_t)i] = true; }
        setPresets(factoryPresets(), { "move", "xyon", "x", "y" });
    }
    static param::Layout layout() {
        param::Layout l;
        const int defT[kLanes] = { tVolume, tLowpass, tHighpass, tPan, tStutter, tTape, tDelay, tReverb };
        const char* defS[kLanes] = { "Pump 1/4", "Sine", "Riser", "Sine", "Last Beat", "Tape Wow", "Off-Beat", "Last Beat" };
        for (int i = 0; i < kLanes; i++) {
            const auto n = "Lane " + juce::String(i + 1) + " ";
            param::addBool(l, lid(i, "on").toRawUTF8(), (n + "On").toRawUTF8(), false);
            param::addChoice(l, lid(i, "tgt").toRawUTF8(), (n + "Effect").toRawUTF8(), targetNames(false), defT[i]);
            param::addChoice(l, lid(i, "shape").toRawUTF8(), (n + "Shape").toRawUTF8(), shapeNames(), Shapes::get().find(defS[i]));
            param::addChoice(l, lid(i, "len").toRawUTF8(), (n + "Length").toRawUTF8(), juce::StringArray(kLenNames, kLens), 7);
            param::addChoice(l, lid(i, "mode").toRawUTF8(), (n + "Mode").toRawUTF8(), { "Loop", "Once at bar", "Note", "Hit" }, 0);
            param::add(l, lid(i, "bar").toRawUTF8(), (n + "Start Bar").toRawUTF8(), { 1, 256, 1 }, 1, "", 0);
            param::add(l, lid(i, "lo").toRawUTF8(), (n + "From").toRawUTF8(), { 0, 100, 0.1f }, (float)(info(defT[i]).lo * 100), "%", 1);
            param::add(l, lid(i, "hi").toRawUTF8(), (n + "To").toRawUTF8(), { 0, 100, 0.1f }, (float)(info(defT[i]).hi * 100), "%", 1);
            param::add(l, lid(i, "smooth").toRawUTF8(), (n + "Smooth").toRawUTF8(), param::logRange(0.1f, 500.0f), 3, "ms", 1);
        }
        juce::StringArray mv{ "Off" }; for (auto* m : kMoveNames) mv.add(m);
        param::addChoice(l, "move", "Move", mv, 0);
        param::addChoice(l, "mq", "Move Quantize", juce::StringArray(kQuantNames, 6), 1);
        param::addChoice(l, "mlen", "Move Length", { "Short", "Normal", "Long" }, 1);
        param::addBool(l, "xyon", "XY Touch", false);
        param::addPct(l, "x", "XY X", 50);
        param::addPct(l, "y", "XY Y", 50);
        param::addChoice(l, "xt", "XY X Effect", targetNames(true), 1 + tLowpass);
        param::addChoice(l, "yt", "XY Y Effect", targetNames(true), 1 + tStutter);
        param::addChoice(l, "ddiv", "Delay Time", juce::StringArray(kDelayNames, 8), 3);
        param::addPct(l, "dfb", "Delay Feedback", 45);
        param::addPct(l, "vsize", "Reverb Size", 70);
        param::add(l, "vdecay", "Reverb Decay", param::logRange(0.5f, 12.0f), 3.2f, "s", 1);
        param::addPct(l, "hit", "Hit Sensitivity", 50);
        param::addPct(l, "mix", "Mix", 100);
        param::addDb(l, "out", "Output", -18, 12, 0);
        return l;
    }
    bool acceptsMidi() const override { return true; }
    // lanes, moves and the XY pad fade themselves; only an effect change on a lane fades the output
    bool fadeOnChange(const juce::String& id) const override { return id.endsWith("tgt"); }
    void prepareToPlay(double sr, int) override { dsp.prepare(sr); clock = 0; for (auto& d : dirty) d = true; }
    double getTailLengthSeconds() const override { return 8.0; }

    Settings settings() const {
        Settings s;
        for (int i = 0; i < kLanes; i++) {
            auto& L = s.lanes[(size_t)i];
            L.on = pv(i, "on") > 0.5f; L.target = juce::roundToInt(pv(i, "tgt")); L.shape = juce::roundToInt(pv(i, "shape"));
            L.lenBeats = kLenBeats[juce::jlimit(0, kLens - 1, juce::roundToInt(pv(i, "len")))];
            L.mode = juce::roundToInt(pv(i, "mode")); L.startBar = juce::roundToInt(pv(i, "bar"));
            L.lo = pv(i, "lo") / 100.0; L.hi = pv(i, "hi") / 100.0; L.smoothMs = pv(i, "smooth");
        }
        s.moveParam = juce::roundToInt(p("move"));
        s.quantBeats = kQuantBeats[juce::jlimit(0, 5, juce::roundToInt(p("mq")))];
        s.moveLen = std::array<double, 3>{ 0.5, 1.0, 2.0 }[(size_t)juce::jlimit(0, 2, juce::roundToInt(p("mlen")))];
        s.xyOn = p("xyon") > 0.5f; s.x = p("x") / 100.0; s.y = p("y") / 100.0;
        s.xt = juce::roundToInt(p("xt")) - 1; s.yt = juce::roundToInt(p("yt")) - 1;
        s.delayBeats = kDelayBeats[juce::jlimit(0, 7, juce::roundToInt(p("ddiv")))]; s.delayFb = p("dfb") / 100.0 * 0.92;
        s.verbSize = p("vsize"); s.verbDecay = p("vdecay");
        s.hitSens = p("hit") / 100.0; s.mix = p("mix") / 100.0; s.outDb = p("out");
        return s;
    }
    float pv(int lane, const char* what) const {
        static const char* const keys[] = { "on", "tgt", "shape", "len", "mode", "bar", "lo", "hi", "smooth" };
        for (int k = 0; k < 9; k++) if (std::strcmp(keys[k], what) == 0) return laneRaw[(size_t)lane][(size_t)k]->load(std::memory_order_relaxed);
        return 0;
    }

    void processAudio(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) override {
        juce::ScopedNoDenormals nd;
        const int n = buf.getNumSamples(), ch = juce::jmin(2, getTotalNumInputChannels());
        for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); c++) buf.clear(c, 0, n);
        double ppq = 0; bool playing = false;
        if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) {
            if (auto b = pos->getBpm()) bpm = juce::jlimit(20.0, 400.0, *b);
            if (auto q = pos->getPpqPosition()) ppq = *q;
            playing = pos->getIsPlaying();
        }
        if (playing) clock = ppq;
        uiPlaying.store(playing); uiPpq.store(clock); uiBpm.store(bpm);
        meterInput(buf, n);
        // custom curves edited in the editor
        for (int i = 0; i < kLanes; i++) if (dirty[(size_t)i].load()) {
            const juce::SpinLock::ScopedTryLockType lock(curveLock);
            if (lock.isLocked()) { dsp.custom[(size_t)i] = curves[(size_t)i]; dirty[(size_t)i] = false; }
        }
        NoteEvent ev[128]; int nev = 0;
        for (const auto m : midi) {
            const auto msg = m.getMessage();
            if (nev >= 128) break;
            if (msg.isNoteOn()) ev[nev++] = { m.samplePosition, msg.getNoteNumber(), true };
            else if (msg.isNoteOff()) ev[nev++] = { m.samplePosition, msg.getNoteNumber(), false };
            else if (msg.isAllNotesOff() || msg.isAllSoundOff()) for (int k = 0; k < 128 && nev < 128; k++) if (heldNote[(size_t)k]) ev[nev++] = { m.samplePosition, k, false };
        }
        for (int k = 0; k < nev; k++) heldNote[(size_t)juce::jlimit(0, 127, ev[k].note)] = ev[k].on;
        const auto s = settings();
        // the XY history for Catch
        {
            const int w = histW.load(std::memory_order_relaxed);
            hist[(size_t)w] = { clock, (float)s.x, (float)s.y, s.xyOn };
            histW.store((w + 1) % kHist, std::memory_order_release);
        }
        if (ch > 0) {
            float* ptrs[2] = { buf.getWritePointer(0), ch > 1 ? buf.getWritePointer(1) : nullptr };
            dsp.process(ptrs, ch, n, s, clock, bpm, playing, ev, nev);
        }
        if (!playing) clock += n / (getSampleRate() * 60.0 / bpm);
        meterOutput(buf, n);
    }

    // ---- custom curves (editor side)
    Curve getCurve(int lane) {
        const int sh = juce::roundToInt(pv(lane, "shape"));
        if (sh < customShape()) return Shapes::get().list[(size_t)sh].c;
        const juce::SpinLock::ScopedLockType lock(curveLock); return curves[(size_t)lane];
    }
    void setCurve(int lane, const Curve& c) {
        { const juce::SpinLock::ScopedLockType lock(curveLock); curves[(size_t)lane] = c; }
        dirty[(size_t)lane] = true;
        setParam(lid(lane, "shape"), (float)customShape());
    }
    void setParam(const juce::String& id, float value) {
        if (auto* prm = apvts.getParameter(id)) { prm->beginChangeGesture(); prm->setValueNotifyingHost(prm->convertTo0to1(value)); prm->endChangeGesture(); }
    }

    // ---- Catch: the last `bars` bars of XY performance become lanes. Returns a message for the editor.
    juce::String catchBars(int bars) {
        const int w = histW.load(std::memory_order_acquire);
        // walk back from the newest entry while the song position keeps going backwards in time (a loop jump ends it)
        std::vector<Hist> h;
        double last = 1e18; bool anyOn = false; double lastOn = -1e18;
        for (int k = 1; k < kHist; k++) {
            const auto& e = hist[(size_t)((w - k + kHist) % kHist)];
            if (e.ppq > last + 1e-6) break;
            last = e.ppq; h.push_back(e);
            if (e.on && !anyOn) { anyOn = true; lastOn = e.ppq; }
            if (anyOn && e.ppq < lastOn - bars * 4.0 - 4) break;
        }
        if (!anyOn) return "Nothing to catch yet: perform on the XY pad first";
        std::reverse(h.begin(), h.end());
        const double span = bars * 4.0, end = std::ceil((lastOn + 1e-6) / 4.0) * 4.0, start = end - span;
        const int xt = juce::roundToInt(p("xt")) - 1, yt = juce::roundToInt(p("yt")) - 1;
        juce::StringArray made;
        for (int axis = 0; axis < 2; axis++) {
            const int t = axis == 0 ? xt : yt;
            if (t < 0) continue;
            // sample the performance on a grid and place it in the loop (a loop of `bars` bars is anchored at bar 1)
            std::vector<std::pair<double, double>> pts;
            constexpr int kN = 96;
            size_t j = 0;
            for (int k = 0; k < kN; k++) {
                const double q = start + span * (k + 0.5) / kN;
                while (j + 1 < h.size() && h[j + 1].ppq <= q) j++;
                double v = info(t).neutral;
                if (!h.empty() && h[j].ppq <= q && h[j].on) v = axis == 0 ? h[j].x : h[j].y;
                const double ph = std::fmod(std::fmod(q, span) + span, span) / span;
                pts.push_back({ ph, v });
            }
            std::sort(pts.begin(), pts.end());
            Curve c;
            for (auto& pt : pts) c.add(pt.first, pt.second);
            c.ensureEnds(); c.tidy();
            // the lane: one already on this effect, else the first free one, else the last
            int lane = -1;
            for (int i = 0; i < kLanes && lane < 0; i++) if (pv(i, "on") > 0.5f && juce::roundToInt(pv(i, "tgt")) == t) lane = i;
            for (int i = 0; i < kLanes && lane < 0; i++) if (pv(i, "on") < 0.5f) lane = i;
            if (lane < 0) lane = kLanes - 1;
            setParam(lid(lane, "tgt"), (float)t);
            setParam(lid(lane, "len"), (float)(bars == 1 ? 7 : bars == 2 ? 8 : bars == 4 ? 9 : 10));
            setParam(lid(lane, "mode"), 0); setParam(lid(lane, "lo"), 0); setParam(lid(lane, "hi"), 100); setParam(lid(lane, "smooth"), 8);
            setCurve(lane, c);
            setParam(lid(lane, "on"), 1);
            made.add(juce::String(info(t).name) + " -> lane " + juce::String(lane + 1));
            lastCaught = lane;
        }
        if (made.isEmpty()) return "Pick an effect for X or Y first";
        return "Caught " + juce::String(bars) + (bars == 1 ? " bar: " : " bars: ") + made.joinIntoString(", ");
    }

    void getStateInformation(juce::MemoryBlock& dest) override {
        juce::MemoryBlock base; Processor::getStateInformation(base);
        auto xml = getXmlFromBinary(base.getData(), (int)base.getSize());
        if (!xml) { dest = base; return; }
        auto* cv = xml->createNewChildElement("MotionCurves");
        { const juce::SpinLock::ScopedLockType lock(curveLock); for (int i = 0; i < kLanes; i++) cv->setAttribute("l" + juce::String(i + 1), curveToString(curves[(size_t)i])); }
        copyXmlToBinary(*xml, dest);
    }
    void setStateInformation(const void* data, int size) override {
        auto xml = getXmlFromBinary(data, size);
        if (!xml) return;
        if (auto* cv = xml->getChildByName("MotionCurves")) {
            { const juce::SpinLock::ScopedLockType lock(curveLock);
              for (int i = 0; i < kLanes; i++) { const auto s = cv->getStringAttribute("l" + juce::String(i + 1)); if (s.isNotEmpty()) curves[(size_t)i] = curveFromString(s); } }
            for (auto& d : dirty) d = true;
            xml->removeChildElement(cv, true);
        }
        juce::MemoryBlock mb; copyXmlToBinary(*xml, mb);
        Processor::setStateInformation(mb.getData(), (int)mb.getSize());
    }
    juce::AudioProcessorEditor* createEditor() override;

    MotionDsp dsp;
    std::atomic<bool> uiPlaying{ false }; std::atomic<double> uiPpq{ 0 }, uiBpm{ 120 };
    int lastCaught = -1;
    struct Hist { double ppq = 0; float x = 0.5f, y = 0.5f; bool on = false; };
    static constexpr int kHist = 16384;
    std::array<Hist, kHist> hist{}; std::atomic<int> histW{ 0 };
private:
    std::array<std::array<std::atomic<float>*, 9>, kLanes> laneRaw = [this] {
        std::array<std::array<std::atomic<float>*, 9>, kLanes> a{};
        static const char* const keys[] = { "on", "tgt", "shape", "len", "mode", "bar", "lo", "hi", "smooth" };
        for (int i = 0; i < kLanes; i++) for (int k = 0; k < 9; k++) a[(size_t)i][(size_t)k] = apvts.getRawParameterValue(lid(i, keys[k]));
        return a;
    }();
    std::array<Curve, kLanes> curves{}; std::array<std::atomic<bool>, kLanes> dirty{};
    juce::SpinLock curveLock;
    std::array<bool, 128> heldNote{};
    double bpm = 120, clock = 0;
};

// ------------------------------------------------------------------ editor pieces
// The selected lane's curve over its length: points to drag, segment bends, a pencil for steps, the playhead.
class CurveView : public juce::Component {
public:
    explicit CurveView(MotionProcessor& p) : proc(p) {}
    int lane = 0; bool draw = false; int grid = 0;   // grid: 0 auto, else steps per bar (4, 8, 16, 32)
    std::function<void()> onEdit;
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        station::drawWell(g, r, 8);
        area = r.reduced(46, 14).withTrimmedBottom(10);
        const auto col = kLaneCol[lane];
        const int tgt = juce::roundToInt(proc.pv(lane, "tgt"));
        const double lo = proc.pv(lane, "lo") / 100.0, hi = proc.pv(lane, "hi") / 100.0;
        const double beats = laneBeats();
        // grid
        const int cells = gridCells();
        for (int k = 0; k <= cells; k++) {
            const float x = area.getX() + area.getWidth() * k / cells;
            const double b = beats * k / cells;
            const bool bar = std::abs(std::fmod(b + 1e-6, 4.0)) < 2e-6 || k == 0 || k == cells, beat = std::abs(std::fmod(b + 1e-6, 1.0)) < 2e-6;
            g.setColour(bar ? hairline.brighter(0.5f) : beat ? hairline.brighter(0.15f) : hairline.withAlpha(0.6f));
            g.drawVerticalLine((int)x, area.getY(), area.getBottom());
            if (bar && k < cells && beats >= 4) station::drawCaps(g, juce::String((int)(b / 4) + 1), juce::Rectangle<float>(x + 3, area.getBottom() + 1, 30, 10), juce::Justification::centredLeft, 8.0f, faint);
        }
        for (int k = 0; k <= 4; k++) g.drawHorizontalLine((int)(area.getY() + area.getHeight() * k / 4), area.getX(), area.getRight());
        // value labels (in the effect's units, for the lane's From/To)
        auto label = [&](double frac, float y) { station::drawCaps(g, describe(tgt, lo + (hi - lo) * frac), juce::Rectangle<float>(2, y - 6, 42, 12), juce::Justification::centredRight, 8.0f, dim); };
        label(1, area.getY()); label(0.5, area.getCentreY()); label(0, area.getBottom());
        // curve
        const Curve c = proc.getCurve(lane);
        juce::Path pth; int hint = 0;
        const int W = (int)area.getWidth();
        for (int px = 0; px <= W; px++) {
            const double xx = (double)px / W; const double v = c.eval(xx, hint);
            const float y = Y(v);
            if (px == 0) pth.startNewSubPath(area.getX(), y); else pth.lineTo(area.getX() + px, y);
        }
        // exact jumps
        juce::Path fill(pth); fill.lineTo(area.getRight(), area.getBottom()); fill.lineTo(area.getX(), area.getBottom()); fill.closeSubPath();
        g.setColour(col.withAlpha(0.12f)); g.fillPath(fill);
        g.setColour(col); g.strokePath(pth, juce::PathStrokeType(2.0f));
        // points and bend handles
        if (!draw) for (int i = 0; i < c.n; i++) {
            const auto pt = P(c.p[(size_t)i].x, c.p[(size_t)i].y);
            g.setColour(i == hot ? ink : col); g.fillEllipse(juce::Rectangle<float>(9, 9).withCentre(pt));
            g.setColour(station::well); g.fillEllipse(juce::Rectangle<float>(4, 4).withCentre(pt));
            if (i < c.n - 1 && c.p[(size_t)i + 1].x - c.p[(size_t)i].x > 0.02f) {
                const double mx = 0.5 * (c.p[(size_t)i].x + c.p[(size_t)i + 1].x);
                const auto hpnt = P(mx, c.eval(mx));
                g.setColour(col.withAlpha(i == hotBend ? 0.9f : 0.35f)); g.drawEllipse(juce::Rectangle<float>(7, 7).withCentre(hpnt), 1.2f);
            }
        }
        // playhead
        const float act = proc.dsp.uiActive[(size_t)lane].load();
        if (act > 0.01f) {
            const float x = area.getX() + area.getWidth() * proc.dsp.uiPhase[(size_t)lane].load();
            g.setColour(ink.withAlpha(0.7f * act)); g.drawVerticalLine((int)x, area.getY(), area.getBottom());
            const double v = (proc.dsp.uiValue[(size_t)lane].load() - lo) / std::max(1e-6, hi - lo);
            station::drawGlow(g, juce::Rectangle<float>(12, 12).withCentre({ x, Y(juce::jlimit(0.0, 1.0, std::abs(hi - lo) < 1e-6 ? 0.5 : v)) }), 6, col, 0.9f);
        }
        if (proc.pv(lane, "on") < 0.5f) {
            g.setColour(station::well.withAlpha(0.7f)); g.fillRoundedRectangle(r, 8);
            station::drawCaps(g, "Lane off  /  switch it on above", r, juce::Justification::centred, 11.0f, dim);
        }
    }
    void mouseMove(const juce::MouseEvent& e) override {
        const Curve c = proc.getCurve(lane);
        const int h = hitPoint(c, e.position), hb = h < 0 ? hitBend(c, e.position) : -1;
        if (h != hot || hb != hotBend) { hot = h; hotBend = hb; repaint(); }
    }
    void mouseDown(const juce::MouseEvent& e) override {
        if (e.mods.isPopupMenu()) { menu(); return; }
        work = proc.getCurve(lane);
        if (draw) { lastCell = -1; paintCell(e); return; }
        dragPt = hitPoint(work, e.position); dragBend = dragPt < 0 ? hitBend(work, e.position) : -1;
        if (dragPt < 0 && dragBend < 0) {
            // a new point on the curve's grid
            const double x = snapX(toX(e.position.x), e.mods.isAltDown()), y = toY(e.position.y);
            int at = work.n; for (int i = 0; i < work.n; i++) if (work.p[(size_t)i].x > x) { at = i; break; }
            if (work.n < Curve::kMax && at > 0) {
                for (int i = work.n; i > at; i--) work.p[(size_t)i] = work.p[(size_t)i - 1];
                work.p[(size_t)at] = { (float)x, (float)y, 0 }; work.n++; dragPt = at;
                commit();
            }
        }
        bendStartY = e.position.y; bendStart = dragBend >= 0 ? work.p[(size_t)dragBend].t : 0;
    }
    void mouseDrag(const juce::MouseEvent& e) override {
        if (e.mods.isPopupMenu()) return;
        if (draw) { paintCell(e); return; }
        if (dragPt >= 0) {
            auto& pt = work.p[(size_t)dragPt];
            const bool endPt = dragPt == 0 || dragPt == work.n - 1;
            if (!endPt) {
                const float lo = work.p[(size_t)dragPt - 1].x, hi = work.p[(size_t)dragPt + 1].x;
                pt.x = (float)juce::jlimit((double)lo, (double)hi, snapX(toX(e.position.x), e.mods.isAltDown()));
            }
            pt.y = (float)toY(e.position.y);
            // the two ends of a loop meet: keep them level so it loops without a jump, unless Shift
            if (endPt && !e.mods.isShiftDown()) { work.p[0].y = pt.y; work.p[(size_t)work.n - 1].y = pt.y; }
            commit();
        } else if (dragBend >= 0) {
            const auto& a = work.p[(size_t)dragBend]; const auto& b = work.p[(size_t)dragBend + 1];
            const float dir = b.y >= a.y ? 1.0f : -1.0f;
            work.p[(size_t)dragBend].t = juce::jlimit(-1.0f, 1.0f, bendStart + dir * (e.position.y - bendStartY) / 120.0f);
            commit();
        }
    }
    void mouseDoubleClick(const juce::MouseEvent& e) override {
        if (draw) return;
        work = proc.getCurve(lane);
        const int h = hitPoint(work, e.position);
        if (h > 0 && h < work.n - 1) { for (int i = h; i < work.n - 1; i++) work.p[(size_t)i] = work.p[(size_t)i + 1]; work.n--; commit(); }
        else { const int b = hitBend(work, e.position); if (b >= 0) { work.p[(size_t)b].t = 0; commit(); } }
    }
    // ---- whole-curve edits (toolbar and menu)
    void apply(const std::function<void(Curve&)>& f) { work = proc.getCurve(lane); f(work); work.ensureEnds(); commit(); }
    void invert() { apply([](Curve& c) { for (int i = 0; i < c.n; i++) { c.p[(size_t)i].y = 1 - c.p[(size_t)i].y; c.p[(size_t)i].t = -c.p[(size_t)i].t; } }); }
    void reverse() { apply([](Curve& c) { Curve r; for (int i = c.n - 1; i >= 0; i--) { r.add(1 - c.p[(size_t)i].x, c.p[(size_t)i].y, i > 0 ? -c.p[(size_t)i - 1].t : 0); } c = r; }); }
    void doubleSpeed() { apply([](Curve& c) { Curve r; for (int rep = 0; rep < 2; rep++) for (int i = 0; i < c.n; i++) if (!r.add((c.p[(size_t)i].x + rep) * 0.5, c.p[(size_t)i].y, c.p[(size_t)i].t)) break; c = r; c.tidy(); }); }
    void randomise() {
        auto& rnd = juce::Random::getSystemRandom();
        const int cells = gridCells();
        apply([&](Curve& c) { c.clear(); for (int k = 0; k < cells && c.n < Curve::kMax - 2; k++) { const double v = rnd.nextFloat() < 0.25f ? 0.0 : rnd.nextFloat(); c.add((double)k / cells, v); c.add((double)(k + 1) / cells, v); } c.tidy(); });
    }
    void flat(double v) { apply([v](Curve& c) { c.clear(); c.add(0, v); c.add(1, v); }); }
    void loadShape(int idx) { apply([idx](Curve& c) { c = Shapes::get().list[(size_t)idx].c; }); }
    static Curve& clip() { static Curve c; return c; }
private:
    MotionProcessor& proc;
    juce::Rectangle<float> area;
    Curve work; int dragPt = -1, dragBend = -1, hot = -1, hotBend = -1, lastCell = -1; float bendStartY = 0, bendStart = 0;
    double laneBeats() const { return kLenBeats[juce::jlimit(0, kLens - 1, juce::roundToInt(proc.pv(lane, "len")))]; }
    int gridCells() const {
        const double b = laneBeats();
        if (grid > 0) return juce::jlimit(1, 128, juce::roundToInt(b / 4.0 * grid));
        // auto: sixteenths up to 2 bars, eighths to 4, quarters beyond
        const double step = b <= 1 ? 0.0625 : b <= 8 ? 0.25 : b <= 16 ? 0.5 : b <= 32 ? 1 : 4;
        return juce::jlimit(1, 128, juce::roundToInt(b / step));
    }
    double snapX(double x, bool free) const { if (free) return juce::jlimit(0.0, 1.0, x); const int c = gridCells(); return juce::jlimit(0.0, 1.0, std::round(x * c) / c); }
    float Y(double v) const { return area.getBottom() - (float)juce::jlimit(0.0, 1.0, v) * area.getHeight(); }
    juce::Point<float> P(double x, double y) const { return { area.getX() + (float)x * area.getWidth(), Y(y) }; }
    double toX(float px) const { return juce::jlimit(0.0, 1.0, (double)(px - area.getX()) / area.getWidth()); }
    double toY(float py) const { return juce::jlimit(0.0, 1.0, (double)(area.getBottom() - py) / area.getHeight()); }
    int hitPoint(const Curve& c, juce::Point<float> m) const {
        int best = -1; float bd = 9;
        for (int i = 0; i < c.n; i++) { const float d = P(c.p[(size_t)i].x, c.p[(size_t)i].y).getDistanceFrom(m); if (d < bd) { bd = d; best = i; } }
        return best;
    }
    int hitBend(const Curve& c, juce::Point<float> m) const {
        for (int i = 0; i < c.n - 1; i++) {
            if (c.p[(size_t)i + 1].x - c.p[(size_t)i].x <= 0.02f) continue;
            const double mx = 0.5 * (c.p[(size_t)i].x + c.p[(size_t)i + 1].x);
            if (P(mx, c.eval(mx)).getDistanceFrom(m) < 8) return i;
        }
        return -1;
    }
    void paintCell(const juce::MouseEvent& e) {
        const int cells = gridCells();
        const int k = juce::jlimit(0, cells - 1, (int)(toX(e.position.x) * cells));
        const double v = toY(e.position.y);
        const int from = lastCell < 0 ? k : juce::jmin(lastCell, k), to = lastCell < 0 ? k : juce::jmax(lastCell, k);
        for (int j = from; j <= to; j++) work.setFlat((double)j / cells, (double)(j + 1) / cells, v);
        lastCell = k; commit();
    }
    void commit() { proc.setCurve(lane, work); if (onEdit) onEdit(); repaint(); }
    void menu() {
        juce::PopupMenu m, shapes;
        std::map<std::string, juce::PopupMenu> cats; std::vector<std::string> order;
        const auto& list = Shapes::get().list;
        for (size_t i = 0; i < list.size(); i++) { if (!cats.count(list[i].category)) order.push_back(list[i].category); cats[list[i].category].addItem(1000 + (int)i, list[i].name); }
        for (auto& o : order) shapes.addSubMenu(o, cats[o]);
        m.addSubMenu("Load shape", shapes);
        m.addSeparator();
        m.addItem(1, "Invert"); m.addItem(2, "Reverse"); m.addItem(3, "Double speed"); m.addItem(4, "Randomise on the grid");
        m.addItem(5, "Flat at top"); m.addItem(6, "Flat in the middle"); m.addItem(7, "Flat at bottom");
        m.addSeparator(); m.addItem(8, "Copy curve"); m.addItem(9, "Paste curve", clip().n > 1);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [this](int r) {
            if (r >= 1000) loadShape(r - 1000);
            switch (r) {
                case 1: invert(); break; case 2: reverse(); break; case 3: doubleSpeed(); break; case 4: randomise(); break;
                case 5: flat(1); break; case 6: flat(0.5); break; case 7: flat(0); break;
                case 8: clip() = proc.getCurve(lane); break; case 9: { const Curve c = clip(); apply([c](Curve& x) { x = c; }); break; }
                default: break;
            }
        });
    }
};

// All eight lanes at a glance: switch, effect, a mini curve with its playhead. Click to edit one.
class LaneList : public juce::Component {
public:
    explicit LaneList(MotionProcessor& p) : proc(p) {}
    int selected = 0; std::function<void(int)> onSelect;
    void paint(juce::Graphics& g) override {
        const float rh = getHeight() / (float)kLanes;
        for (int i = 0; i < kLanes; i++) {
            auto row = juce::Rectangle<float>(0, i * rh, (float)getWidth(), rh).reduced(0, 3);
            const bool on = proc.pv(i, "on") > 0.5f, sel = i == selected;
            const auto col = kLaneCol[i];
            station::drawWell(g, row, 6);
            if (sel) { g.setColour(col.withAlpha(0.8f)); g.drawRoundedRectangle(row.reduced(0.5f), 6, 1.5f); }
            auto r = row.reduced(8, 4);
            auto sw = r.removeFromLeft(22);
            station::drawDot(g, sw.getCentre(), 6, on, col);
            switches[(size_t)i] = sw.expanded(4);
            r.removeFromLeft(6);
            auto text = r.removeFromLeft(112);
            const int tgt = juce::roundToInt(proc.pv(i, "tgt"));
            g.setColour(on ? ink : dim); g.setFont(station::sans(12.5f));
            g.drawText(info(tgt).name, text.removeFromTop(text.getHeight() * 0.55f), juce::Justification::bottomLeft);
            const char* modes[] = { "Loop", "Once", "Note", "Hit" };
            const int md = juce::roundToInt(proc.pv(i, "mode"));
            g.setColour(faint); g.setFont(station::mono(9.5f));
            g.drawText(juce::String(modes[juce::jlimit(0, 3, md)]) + "  " + kLenNames[juce::jlimit(0, kLens - 1, juce::roundToInt(proc.pv(i, "len")))] + (md == 1 ? "  @" + juce::String(juce::roundToInt(proc.pv(i, "bar"))) : ""),
                       text, juce::Justification::topLeft);
            // mini curve
            auto cv = r.reduced(2, 2);
            const Curve c = proc.getCurve(i);
            juce::Path pth; int hint = 0; const int W = juce::jmax(2, (int)cv.getWidth());
            for (int px = 0; px <= W; px++) { const float y = cv.getBottom() - (float)c.eval((double)px / W, hint) * cv.getHeight(); if (px == 0) pth.startNewSubPath(cv.getX(), y); else pth.lineTo(cv.getX() + px, y); }
            g.setColour(col.withAlpha(on ? 0.9f : 0.3f)); g.strokePath(pth, juce::PathStrokeType(1.4f));
            const float act = proc.dsp.uiActive[(size_t)i].load();
            if (act > 0.01f) { const float x = cv.getX() + cv.getWidth() * proc.dsp.uiPhase[(size_t)i].load(); g.setColour(ink.withAlpha(0.6f * act)); g.drawVerticalLine((int)x, cv.getY(), cv.getBottom()); }
        }
    }
    void mouseDown(const juce::MouseEvent& e) override {
        const int i = juce::jlimit(0, kLanes - 1, (int)(e.position.y / (getHeight() / (float)kLanes)));
        if (switches[(size_t)i].contains(e.position)) proc.setParam(lid(i, "on"), proc.pv(i, "on") > 0.5f ? 0.0f : 1.0f);
        selected = i; if (onSelect) onSelect(i); repaint();
    }
private:
    MotionProcessor& proc; std::array<juce::Rectangle<float>, kLanes> switches;
};

// Twenty Moves: hold a pad (or play its key) and the gesture runs until you let go, starting on the grid.
class MovePads : public juce::Component {
public:
    explicit MovePads(MotionProcessor& p) : proc(p) {}
    static constexpr int kCols = 5;
    void paint(juce::Graphics& g) override {
        const uint32_t active = proc.dsp.uiMoves.load();
        const int rows = (kMoves + kCols - 1) / kCols;
        const float cw = getWidth() / (float)kCols, rh = getHeight() / (float)rows;
        for (int i = 0; i < kMoves; i++) {
            auto cell = juce::Rectangle<float>((i % kCols) * cw, (i / kCols) * rh, cw, rh).reduced(4);
            const bool on = (active >> i) & 1u, down = i == pressed;
            station::drawPlate(g, cell, 7, down ? 0.3f : 1.0f);
            if (on) station::drawGlow(g, cell.reduced(2), 7, kAccent, 0.55f);
            g.setColour(on ? station::onAccent(kAccent) : ink); g.setFont(station::sans(12.0f));
            g.drawFittedText(kMoveNames[i], cell.reduced(6, 4).withTrimmedBottom(12).toNearestInt(), juce::Justification::centred, 2, 0.8f);
            g.setColour(on ? station::onAccent(kAccent).withAlpha(0.7f) : faint); g.setFont(station::mono(9.0f));
            g.drawText(noteName(60 + i), cell.reduced(6, 4), juce::Justification::centredBottom);
        }
    }
    void mouseDown(const juce::MouseEvent& e) override {
        const int rows = (kMoves + kCols - 1) / kCols;
        const int c = juce::jlimit(0, kCols - 1, (int)(e.position.x / (getWidth() / (float)kCols))), r = juce::jlimit(0, rows - 1, (int)(e.position.y / (getHeight() / (float)rows)));
        const int i = r * kCols + c; if (i >= kMoves) return;
        pressed = i;
        if (auto* prm = proc.apvts.getParameter("move")) { prm->beginChangeGesture(); prm->setValueNotifyingHost(prm->convertTo0to1((float)(i + 1))); }
        repaint();
    }
    void mouseUp(const juce::MouseEvent&) override {
        if (pressed < 0) return;
        pressed = -1;
        if (auto* prm = proc.apvts.getParameter("move")) { prm->setValueNotifyingHost(0.0f); prm->endChangeGesture(); }
        repaint();
    }
private:
    MotionProcessor& proc; int pressed = -1;
};

// Perform two effects at once. Everything you do is kept, so Catch can turn it into lanes afterwards.
class XYPad : public juce::Component {
public:
    explicit XYPad(MotionProcessor& p) : proc(p) {}
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        station::drawWell(g, r, 8);
        auto a = r.reduced(10);
        g.setColour(hairline); for (int k = 1; k < 4; k++) { g.drawVerticalLine((int)(a.getX() + a.getWidth() * k / 4), a.getY(), a.getBottom()); g.drawHorizontalLine((int)(a.getY() + a.getHeight() * k / 4), a.getX(), a.getRight()); }
        // the recent trail
        const int w = proc.histW.load();
        juce::Path trail; bool started = false;
        for (int k = 120; k >= 1; k--) {
            const auto& e = proc.hist[(size_t)((w - k + MotionProcessor::kHist) % MotionProcessor::kHist)];
            if (!e.on) { started = false; continue; }
            const juce::Point<float> pt{ a.getX() + e.x * a.getWidth(), a.getBottom() - e.y * a.getHeight() };
            if (!started) { trail.startNewSubPath(pt); started = true; } else trail.lineTo(pt);
        }
        g.setColour(kAccent.withAlpha(0.45f)); g.strokePath(trail, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        const bool on = proc.p("xyon") > 0.5f;
        const juce::Point<float> c{ a.getX() + proc.p("x") / 100.0f * a.getWidth(), a.getBottom() - proc.p("y") / 100.0f * a.getHeight() };
        if (on) station::drawGlow(g, juce::Rectangle<float>(26, 26).withCentre(c), 13, kAccent, 1.0f);
        g.setColour(on ? kAccent : dim); g.drawEllipse(juce::Rectangle<float>(16, 16).withCentre(c), 2.0f);
        const int xt = juce::roundToInt(proc.p("xt")) - 1, yt = juce::roundToInt(proc.p("yt")) - 1;
        station::drawCaps(g, "X  " + juce::String(xt >= 0 ? info(xt).name : "none") + (on && xt >= 0 ? "  " + juce::String(describe(xt, proc.p("x") / 100.0)) : ""), a.removeFromBottom(14), juce::Justification::centredRight, 8.5f, dim);
        station::drawCaps(g, "Y  " + juce::String(yt >= 0 ? info(yt).name : "none") + (on && yt >= 0 ? "  " + juce::String(describe(yt, proc.p("y") / 100.0)) : ""), a.removeFromTop(14), juce::Justification::centredLeft, 8.5f, dim);
    }
    void mouseDown(const juce::MouseEvent& e) override {
        for (auto* id : { "xyon", "x", "y" }) if (auto* prm = proc.apvts.getParameter(id)) prm->beginChangeGesture();
        set("xyon", 1); move(e);
    }
    void mouseDrag(const juce::MouseEvent& e) override { move(e); }
    void mouseUp(const juce::MouseEvent&) override {
        set("xyon", 0);
        for (auto* id : { "xyon", "x", "y" }) if (auto* prm = proc.apvts.getParameter(id)) prm->endChangeGesture();
    }
private:
    void set(const char* id, float v) { if (auto* prm = proc.apvts.getParameter(id)) prm->setValueNotifyingHost(prm->convertTo0to1(v)); }
    void move(const juce::MouseEvent& e) {
        auto a = getLocalBounds().toFloat().reduced(10);
        set("x", juce::jlimit(0.0f, 100.0f, (e.position.x - a.getX()) / a.getWidth() * 100.0f));
        set("y", juce::jlimit(0.0f, 100.0f, (a.getBottom() - e.position.y) / a.getHeight() * 100.0f));
        repaint();
    }
    MotionProcessor& proc;
};

class MotionEditor : public Editor {
public:
    explicit MotionEditor(MotionProcessor& p)
        : Editor(p, "Motion", "Automation as an instrument  /  8 lanes  /  23 effects  /  20 moves  /  XY + Catch", kAccent, 1280, 900), mp(p),
          lanes(p), curve(p), pads(p), xy(p),
          xt(p.apvts, "xt", "X effect"), yt(p.apvts, "yt", "Y effect"),
          mq(p.apvts, "mq", "Quantize"), mlen(p.apvts, "mlen"),
          ddiv(p.apvts, "ddiv", "Delay time"), dfb(p.apvts, "dfb", "Feedback", true), vsize(p.apvts, "vsize", "Size", true), vdecay(p.apvts, "vdecay", "Decay", true),
          hit(p.apvts, "hit", "Hit sens", true), mix(p.apvts, "mix", "Mix", true), out(p.apvts, "out", "Output", true) {
        for (juce::Component* c : std::initializer_list<juce::Component*>{ &lanes, &curve, &pads, &xy, &xt, &yt, &mq, &mlen, &ddiv, &dfb, &vsize, &vdecay, &hit, &mix, &out,
                                                                         &editBtn, &drawBtn, &gridBox, &invBtn, &revBtn, &dblBtn, &rndBtn, &copyBtn, &pasteBtn, &status })
            body.addAndMakeVisible(c);
        for (int i = 0; i < 4; i++) { catchBtn[(size_t)i].setButtonText("Catch " + juce::String(1 << i) + (i == 0 ? " bar" : " bars")); body.addAndMakeVisible(catchBtn[(size_t)i]);
            catchBtn[(size_t)i].onClick = [this, i] { status.setText(mp.catchBars(1 << i), juce::dontSendNotification); if (mp.lastCaught >= 0) select(mp.lastCaught); };
            catchBtn[(size_t)i].setTooltip("Turn the last " + juce::String(1 << i) + " bar(s) of what you played on the XY pad into looping lanes"); }
        lanes.onSelect = [this](int i) { select(i); };
        curve.onEdit = [this] { lanes.repaint(); };
        editBtn.setClickingTogglesState(true); drawBtn.setClickingTogglesState(true);
        editBtn.setRadioGroupId(77); drawBtn.setRadioGroupId(77); editBtn.setToggleState(true, juce::dontSendNotification);
        editBtn.onClick = [this] { curve.draw = false; curve.repaint(); };
        drawBtn.onClick = [this] { curve.draw = true; curve.repaint(); };
        editBtn.setTooltip("Click to add a point, drag points, drag the small rings to bend, double-click to delete. Alt: off the grid");
        drawBtn.setTooltip("Paint steps on the grid: drag across the lane");
        gridBox.addItemList({ "Grid: auto", "Grid: 1/4", "Grid: 1/8", "Grid: 1/16", "Grid: 1/32" }, 1);
        gridBox.setSelectedId(1, juce::dontSendNotification);
        gridBox.onChange = [this] { const int g[] = { 0, 4, 8, 16, 32 }; curve.grid = g[juce::jlimit(0, 4, gridBox.getSelectedItemIndex())]; curve.repaint(); };
        invBtn.onClick = [this] { curve.invert(); }; revBtn.onClick = [this] { curve.reverse(); }; dblBtn.onClick = [this] { curve.doubleSpeed(); };
        rndBtn.onClick = [this] { curve.randomise(); };
        copyBtn.onClick = [this] { CurveView::clip() = mp.getCurve(curve.lane); };
        pasteBtn.onClick = [this] { if (CurveView::clip().n > 1) { const Curve c = CurveView::clip(); curve.apply([c](Curve& x) { x = c; }); } };
        status.setColour(juce::Label::textColourId, dim); status.setFont(station::sans(11.5f));
        status.setText("Right-click the lane for shapes. Moves play from keys " + noteName(60) + "-" + noteName(60 + kMoves - 1) + "; Note lanes restart on any key below " + noteName(60) + ".", juce::dontSendNotification);
        xt.box.setTooltip("What the XY pad's left-right movement controls"); yt.box.setTooltip("What the XY pad's up-down movement controls");
        mq.box.setTooltip("Moves wait for this grid line before they start (while FL plays)");
        hit.slider.setTooltip("How easily a hit in the audio restarts lanes set to Hit");
        select(0);
        setReady();
    }
protected:
    void layout(juce::Rectangle<int> r) override {
        auto top = r.removeFromTop(470);
        listArea = top.removeFromLeft(320); top.removeFromLeft(12); editArea = top;
        lanes.setBounds(listArea.reduced(12, 10).withTrimmedTop(station::kModuleTitle - 6));
        {
            auto e = editArea.reduced(14, 10).withTrimmedTop(station::kModuleTitle - 6);
            ctrlRow = e.removeFromTop(64);
            layoutLaneControls();
            e.removeFromTop(6);
            auto tools = e.removeFromBottom(30);
            editBtn.setBounds(tools.removeFromLeft(70)); tools.removeFromLeft(4); drawBtn.setBounds(tools.removeFromLeft(70)); tools.removeFromLeft(10);
            gridBox.setBounds(tools.removeFromLeft(120)); tools.removeFromLeft(10);
            for (juce::TextButton* b : { &invBtn, &revBtn, &dblBtn, &rndBtn, &copyBtn, &pasteBtn }) { b->setBounds(tools.removeFromLeft(78)); tools.removeFromLeft(4); }
            e.removeFromBottom(6);
            curve.setBounds(e);
        }
        r.removeFromTop(12);
        auto bot = r;
        padArea = bot.removeFromLeft(470); bot.removeFromLeft(12);
        xyArea = bot.removeFromLeft(430); bot.removeFromLeft(12); globArea = bot;
        pads.setBounds(padArea.reduced(12, 10).withTrimmedTop(station::kModuleTitle - 6).withTrimmedBottom(22));
        status.setBounds(padArea.reduced(14, 6).removeFromBottom(18).withWidth(xyArea.getRight() - padArea.getX() - 28));
        {
            auto a = xyArea.reduced(12, 10).withTrimmedTop(station::kModuleTitle - 6).withTrimmedBottom(22);
            auto side = a.removeFromRight(130); a.removeFromRight(10);
            xy.setBounds(a);
            xt.setBounds(side.removeFromTop(52)); side.removeFromTop(4); yt.setBounds(side.removeFromTop(52)); side.removeFromTop(8);
            for (auto& b : catchBtn) { b.setBounds(side.removeFromTop(28)); side.removeFromTop(4); }
        }
        {
            auto a = globArea.reduced(12, 10).withTrimmedTop(station::kModuleTitle - 6);
            auto row = a.removeFromTop(52); mq.setBounds(row.removeFromLeft(row.getWidth() / 2 - 4)); row.removeFromLeft(8); ddiv.setBounds(row);
            a.removeFromTop(6); mlen.setBounds(a.removeFromTop(28)); a.removeFromTop(6);
            auto r1 = a.removeFromTop(a.getHeight() / 2); const int w = r1.getWidth() / 3;
            dfb.setBounds(r1.removeFromLeft(w)); vsize.setBounds(r1.removeFromLeft(w)); vdecay.setBounds(r1);
            hit.setBounds(a.removeFromLeft(w)); mix.setBounds(a.removeFromLeft(w)); out.setBounds(a);
        }
    }
    void paintBody(juce::Graphics& g) override {
        module(g, listArea, "Lanes", "MO-01");
        module(g, editArea, "Lane " + juce::String(curve.lane + 1) + "  /  " + info(juce::roundToInt(mp.pv(curve.lane, "tgt"))).name, "MO-02");
        module(g, padArea, "Moves  /  hold a pad or play its key", "MO-03");
        module(g, xyArea, "Perform  /  XY + Catch", "MO-04");
        module(g, globArea, "Moves, space + output", "MO-05");
        // position readout
        const double ppq = mp.uiPpq.load(); const int bar = (int)std::floor(ppq / 4) + 1, beat = (int)std::floor(std::fmod(ppq, 4.0)) + 1;
        station::drawCaps(g, juce::String(mp.uiPlaying.load() ? "FL playing" : "free running") + "   bar " + juce::String(bar) + "." + juce::String(beat) + "   " + juce::String(mp.uiBpm.load(), 1) + " bpm",
                          listArea.toFloat().withTrimmedRight(64).reduced(16, 0).withHeight(station::kModuleTitle + 6.0f), juce::Justification::centredRight, 8.5f, kAccent.withAlpha(0.8f));
    }
    void tick() override {
        lanes.repaint(); curve.repaint(); pads.repaint(); xy.repaint();
        body.repaint(listArea.withHeight(station::kModuleTitle + 8));
        // the lane controls follow a target change made elsewhere (a preset, the host)
        const int tgt = juce::roundToInt(mp.pv(curve.lane, "tgt"));
        if (tgt != shownTarget) { shownTarget = tgt; body.repaint(editArea.withHeight(station::kModuleTitle + 8)); }
        if (bar) bar->setAlpha(juce::roundToInt(mp.pv(curve.lane, "mode")) == 1 ? 1.0f : 0.35f);
    }
private:
    void select(int i) {
        curve.lane = i; lanes.selected = i;
        laneOn = std::make_unique<Switch>(mp.apvts, lid(i, "on").toRawUTF8(), "On");
        tgtBox = std::make_unique<Choice>(mp.apvts, lid(i, "tgt").toRawUTF8(), "Effect");
        shapeBox = std::make_unique<Choice>(mp.apvts, lid(i, "shape").toRawUTF8(), "Shape");
        lenBox = std::make_unique<Choice>(mp.apvts, lid(i, "len").toRawUTF8(), "Length");
        modeBox = std::make_unique<Choice>(mp.apvts, lid(i, "mode").toRawUTF8(), "Mode");
        bar = std::make_unique<Dial>(mp.apvts, lid(i, "bar").toRawUTF8(), "Bar", true);
        lo = std::make_unique<Dial>(mp.apvts, lid(i, "lo").toRawUTF8(), "From", true);
        hi = std::make_unique<Dial>(mp.apvts, lid(i, "hi").toRawUTF8(), "To", true);
        smooth = std::make_unique<Dial>(mp.apvts, lid(i, "smooth").toRawUTF8(), "Smooth", true);
        for (juce::Component* c : std::initializer_list<juce::Component*>{ laneOn.get(), tgtBox.get(), shapeBox.get(), lenBox.get(), modeBox.get(), bar.get(), lo.get(), hi.get(), smooth.get() }) body.addAndMakeVisible(c);
        // a new effect brings its usual range
        tgtBox->box.onChange = [this, i] {
            const int t = tgtBox->box.getSelectedItemIndex();
            if (t >= 0) { mp.setParam(lid(i, "lo"), (float)(info(t).lo * 100)); mp.setParam(lid(i, "hi"), (float)(info(t).hi * 100)); }
            body.repaint();
        };
        modeBox->box.setTooltip("Loop: repeats with the song.  Once at bar: plays once from Bar, like an automation clip.  Note: runs while you hold a key below " + noteName(60) + ".  Hit: restarts on every hit in the audio");
        lo->slider.setTooltip("The effect's value at the bottom of the lane"); hi->slider.setTooltip("The effect's value at the top of the lane");
        smooth->slider.setTooltip("Rounds off jumps in the curve");
        if (!ctrlRow.isEmpty()) layoutLaneControls();
        body.repaint(); lanes.repaint(); curve.repaint();
    }
    void layoutLaneControls() {
        if (!laneOn) return;
        auto row = ctrlRow;
        auto sw = row.removeFromLeft(64); laneOn->setBounds(sw.withSizeKeepingCentre(64, 28)); row.removeFromLeft(6);
        tgtBox->setBounds(row.removeFromLeft(140).withTrimmedBottom(8)); row.removeFromLeft(6);
        shapeBox->setBounds(row.removeFromLeft(150).withTrimmedBottom(8)); row.removeFromLeft(6);
        lenBox->setBounds(row.removeFromLeft(96).withTrimmedBottom(8)); row.removeFromLeft(6);
        modeBox->setBounds(row.removeFromLeft(110).withTrimmedBottom(8)); row.removeFromLeft(6);
        const int w = row.getWidth() / 4;
        for (auto* d : { bar.get(), lo.get(), hi.get(), smooth.get() }) d->setBounds(row.removeFromLeft(w));
    }
    MotionProcessor& mp;
    LaneList lanes; CurveView curve; MovePads pads; XYPad xy;
    Choice xt, yt, mq; Segments mlen; Choice ddiv; Dial dfb, vsize, vdecay, hit, mix, out;
    std::unique_ptr<Switch> laneOn; std::unique_ptr<Choice> tgtBox, shapeBox, lenBox, modeBox; std::unique_ptr<Dial> bar, lo, hi, smooth;
    juce::TextButton editBtn{ "Edit" }, drawBtn{ "Draw" }, invBtn{ "Invert" }, revBtn{ "Reverse" }, dblBtn{ "Double" }, rndBtn{ "Random" }, copyBtn{ "Copy" }, pasteBtn{ "Paste" };
    std::array<juce::TextButton, 4> catchBtn;
    juce::ComboBox gridBox; juce::Label status;
    juce::Rectangle<int> listArea, editArea, ctrlRow, padArea, xyArea, globArea;
    int shownTarget = -1;
};

juce::AudioProcessorEditor* MotionProcessor::createEditor() { return new MotionEditor(*this); }
} // namespace

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MotionProcessor(); }
