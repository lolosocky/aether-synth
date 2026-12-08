// LGN Chop: an MPC-style sampler. Load a sample, chop it (transients, beat grid, equal slices or by hand),
// put the chops on 64 pads, split it into stems with Demucs, reverse, warp to tempo, stretch and pitch.
#include "../common/Suite.h"
namespace {
#include "Presets.inc"
}
#include "ChopProcessor.h"

namespace lgn::chopui {
using station::ink; using station::dim; using station::faint; using station::hairline;

const juce::Colour kAccent{ 0xffd8342c };   // pad red
const juce::Colour kStemColour[kStems] = { juce::Colour(0xffe8960c), juce::Colour(0xff2f6fe1), juce::Colour(0xff3aa55a), juce::Colour(0xffb24fd6) };
const juce::Colour kMixColour{ 0xff3a3f47 };

juce::String timeText(double secs) {
    const int m = (int)(secs / 60); const double s = secs - m * 60;
    return m > 0 ? juce::String(m) + ":" + juce::String(s, 2).paddedLeft('0', 5) : juce::String(s, secs < 10 ? 3 : 2) + " s";
}

// draw min/max columns of a lane from the overview (or the raw sample when zoomed in close)
// gain < 0: normalise to the lane's peak
void drawLane(juce::Graphics& g, juce::Rectangle<float> r, const SampleSet& s, const Peaks& pk, int lane, double v0, double v1, juce::Colour c, float gain = -1.0f) {
    if (gain < 0) gain = juce::jmin(8.0f, 0.95f / pk.peak[lane]);
    const int W = (int)r.getWidth(); if (W <= 0 || v1 <= v0) return;
    const double spp = (v1 - v0) / W;
    const float mid = r.getCentreY(), h = r.getHeight() * 0.47f;
    const float* a = lane == 0 ? s.ch[0].data() : s.stem[lane - 1][0].data();
    const float* b = lane == 0 ? s.ch[1].data() : s.stem[lane - 1][1].data();
    g.setColour(c);
    juce::RectangleList<float> cols;
    for (int x = 0; x < W; x++) {
        const double s0 = v0 + x * spp, s1 = s0 + spp;
        float lo = 0, hi = 0;
        if (spp < Peaks::kBucket) {
            for (int i = std::max(0, (int)s0); i < std::min(s.len, std::max((int)s0 + 1, (int)s1)); i++) { const float v = 0.5f * (a[i] + b[i]); lo = std::min(lo, v); hi = std::max(hi, v); }
        } else {
            const int k0 = std::max(0, (int)(s0 / Peaks::kBucket)), k1 = std::min((int)pk.mn[lane].size(), std::max(k0 + 1, (int)(s1 / Peaks::kBucket)));
            for (int k = k0; k < k1; k++) { lo = std::min(lo, pk.mn[lane][(size_t)k]); hi = std::max(hi, pk.mx[lane][(size_t)k]); }
        }
        lo = juce::jlimit(-1.0f, 1.0f, lo * gain); hi = juce::jlimit(-1.0f, 1.0f, hi * gain);
        cols.addWithoutMerging({ r.getX() + x, mid - hi * h, 1.0f, std::max(1.0f, (hi - lo) * h) });
    }
    g.fillRectList(cols);
}

// ---------------------------------------------------------------- the sample: overview, lanes, chops, pad region
class WaveView : public juce::Component {
public:
    WaveView(ChopProcessor& p) : proc(p) {}
    bool showStems = true;
    int bank = 0;
    std::function<void()> onSelectionChanged;

    void tick() {
        const int v = proc.version.load();
        auto heads = proc.playheads();
        const bool moving = !heads.empty() || !lastHeads.empty();
        if (v != lastVersion) {
            lastVersion = v;
            auto s = proc.sample();
            if (s.get() != lastSample) { lastSample = s.get(); v0 = 0; v1 = s ? s->len : 0; }
            repaint();
        } else if (moving || padKey() != lastPadKey) repaint();
        lastHeads = heads;
    }
    void resized() override {
        auto r = getLocalBounds().toFloat();
        auto ov = r.removeFromTop(kOverview); r.removeFromTop(8);
        main = r.reduced(10, 8); overview = ov.reduced(6, 4);
    }
    void paint(juce::Graphics& g) override {
        auto s = proc.sample(); auto pk = proc.peaks();
        auto r = getLocalBounds().toFloat();
        auto ov = r.removeFromTop(kOverview); r.removeFromTop(8);
        station::drawWell(g, ov, 6); station::drawWell(g, r, 8);
        lastPadKey = padKey();
        if (!s || !pk) {
            g.setColour(dim); g.setFont(station::sans(15.0f));
            g.drawText(proc.loading ? juce::String("Loading ...") : juce::String("Drop a sample here, or press Load"), r, juce::Justification::centred);
            g.setFont(station::sans(11.5f, station::regular)); g.setColour(faint);
            g.drawText("WAV  AIFF  FLAC  MP3  OGG", r.translated(0, 22), juce::Justification::centred);
            return;
        }
        clampView(*s);
        // overview of the whole sample with the visible window
        drawLane(g, overview, *s, *pk, 0, 0, s->len, kMixColour.withAlpha(0.55f));
        {   const float x0 = overview.getX() + overview.getWidth() * (float)(v0 / s->len), x1 = overview.getX() + overview.getWidth() * (float)(v1 / s->len);
            g.setColour(kAccent.withAlpha(0.10f)); g.fillRect(juce::Rectangle<float>(x0, ov.getY() + 1, std::max(2.0f, x1 - x0), ov.getHeight() - 2));
            g.setColour(kAccent.withAlpha(0.6f)); g.drawRect(juce::Rectangle<float>(x0, ov.getY() + 1, std::max(2.0f, x1 - x0), ov.getHeight() - 2), 1.0f); }

        // slices: alternate shading and numbers
        const auto sl = proc.slices();
        for (size_t k = 0; k < sl.size(); k++) {
            const float xa = xOf(sl[k].first), xb = xOf(sl[k].second);
            if (xb < main.getX() || xa > main.getRight()) continue;
            if (k % 2 == 1) { g.setColour(juce::Colours::white.withAlpha(0.025f)); g.fillRect(juce::Rectangle<float>(xa, main.getY(), xb - xa, main.getHeight()).getIntersection(main)); }
        }
        // the selected pad's region
        const auto [pa, pb] = proc.padRegion(proc.selected);
        {   const float xa = xOf(pa), xb = xOf(pb);
            auto reg = juce::Rectangle<float>(xa, main.getY() - 8, xb - xa, main.getHeight() + 16).getIntersection(r);
            g.setColour(kAccent.withAlpha(0.085f)); g.fillRect(reg); }
        // lanes
        const bool lanes = showStems && s->hasStems;
        const int nl = lanes ? kStems : 1;
        const float lh = main.getHeight() / nl;
        for (int l = 0; l < nl; l++) {
            auto lr = juce::Rectangle<float>(main.getX(), main.getY() + l * lh, main.getWidth(), lh).reduced(0, 2);
            if (lanes) {
                const int stem = kStems - 1 - l;   // vocals on top, drums at the bottom
                const float lvl = proc.pv(proc.selected, kDrums + stem) / 100.0f;
                // stems drawn against the mix's peak so their sizes compare
                drawLane(g, lr, *s, *pk, 1 + stem, v0, v1, kStemColour[stem].withAlpha(0.25f + 0.6f * lvl), juce::jmin(8.0f, 0.95f / pk->peak[0]));
                station::drawCaps(g, stemName(stem), lr.removeFromRight(70).withHeight(12).translated(-4, l == 0 ? 15.0f : 2.0f), juce::Justification::centredRight, 8.0f, kStemColour[stem].darker(0.3f).withAlpha(0.5f + 0.5f * lvl));
                if (l > 0) { g.setColour(hairline); g.drawHorizontalLine((int)lr.getY() - 2, main.getX(), main.getRight()); }
            } else drawLane(g, lr, *s, *pk, 0, v0, v1, kMixColour.withAlpha(0.8f));
        }
        // chop markers
        g.setFont(station::mono(9.0f));
        for (size_t k = 0; k < sl.size(); k++) {
            const float x = xOf(sl[k].first);
            if (x < main.getX() - 1 || x > main.getRight()) continue;
            if (k > 0) { g.setColour(ink.withAlpha(0.55f)); g.drawVerticalLine((int)x, main.getY(), main.getBottom()); }
            const float nx = juce::jmax(main.getX(), x);
            const auto tag = juce::Rectangle<float>(nx + 1, main.getY(), 22, 13);
            if (xOf(sl[k].second) - x > 18) { g.setColour(ink.withAlpha(0.85f)); g.fillRoundedRectangle(tag, 2); g.setColour(juce::Colour(0xff111214)); g.drawText(juce::String((int)k + 1), tag, juce::Justification::centred); }
        }
        // pads of this bank where they start
        g.setFont(station::mono(9.0f, true));
        for (int i = 0; i < kPadsPerBank; i++) {
            const int pad = bank * kPadsPerBank + i;
            const auto [a, b] = proc.padRegion(pad); (void)b;
            if (a == 0 && b == s->len) continue;
            const float x = xOf(a); if (x < main.getX() || x > main.getRight() - 20) continue;
            const auto tag = juce::Rectangle<float>(x + 1, main.getBottom() - 14 - (i % 2) * 14, 26, 13);
            const bool sel = pad == proc.selected;
            g.setColour(sel ? kAccent : juce::Colours::white.withAlpha(0.9f)); g.fillRoundedRectangle(tag, 2);
            g.setColour(sel ? juce::Colours::white : kAccent.darker(0.2f)); g.drawText(padName(pad), tag, juce::Justification::centred);
        }
        // start / end handles of the selected pad
        for (int e = 0; e < 2; e++) {
            const float x = xOf(e == 0 ? pa : pb);
            if (x < main.getX() - 1 || x > main.getRight() + 1) continue;
            g.setColour(kAccent); g.fillRect(juce::Rectangle<float>(x - (e == 0 ? 0.0f : 1.5f), r.getY() + 1, 1.5f, r.getHeight() - 2));
            juce::Path flag; const float y = r.getY() + 1;
            if (e == 0) { flag.addTriangle(x, y, x + 9, y, x, y + 11); } else { flag.addTriangle(x, y, x - 9, y, x, y + 11); }
            g.fillPath(flag);
        }
        // playheads
        g.setColour(ink.withAlpha(0.8f));
        for (auto& [pad, f] : lastHeads) {
            double at;
            if (pad >= kPads) at = previewA + f * (previewB - previewA);
            else { const auto [a, b] = proc.padRegion(pad); at = proc.pv(pad, kReverse) > 0.5f ? b - f * (b - a) : a + f * (b - a); }
            const float x = xOf(at); if (x >= main.getX() && x <= main.getRight()) g.drawVerticalLine((int)x, main.getY(), main.getBottom());
        }
        // time ruler
        g.setColour(faint); g.setFont(station::mono(8.5f));
        const double secs = (v1 - v0) / s->sr; double step = 0.001; for (double c : { 0.001, 0.005, 0.01, 0.05, 0.1, 0.25, 0.5, 1.0, 2.0, 5.0, 10.0, 15.0, 30.0, 60.0 }) { step = c; if (secs / c <= 10) break; }
        for (double t = std::ceil(v0 / s->sr / step) * step; t * s->sr < v1; t += step) {
            const float x = xOf(t * s->sr);
            g.drawText(timeText(t), juce::Rectangle<float>(x + 2, main.getY() + 15, 60, 11), juce::Justification::centredLeft);
        }
    }

    // mouse: drag the pad's start / end flags, drag chop markers (right-click deletes), click a slice to hear it,
    // double-click it to put it on the selected pad; in Manual mode (or with Alt) a click adds a marker
    void mouseDown(const juce::MouseEvent& e) override {
        auto s = proc.sample(); if (!s) return;
        drag = Drag::none;
        if (overview.expanded(0, 6).contains(e.position)) { drag = Drag::overview; moveOverview(e.position.x, *s); return; }
        if (!main.expanded(0, 20).contains(e.position)) return;
        const float x = e.position.x;
        const auto [pa, pb] = proc.padRegion(proc.selected);
        if (std::abs(x - xOf(pa)) < 6) { drag = Drag::start; beginPadGesture(kStart); return; }
        if (std::abs(x - xOf(pb)) < 6) { drag = Drag::end; beginPadGesture(kEnd); return; }
        for (int k = 0; k < (int)proc.chops.size(); k++) if (std::abs(x - xOf(proc.chops[(size_t)k])) < 5) {
            if (e.mods.isPopupMenu()) { proc.removeChop(k); return; }
            drag = Drag::marker; markerIndex = k; return;
        }
        if (e.mods.isPopupMenu()) return;
        const int at = sampleAt(x);
        if (proc.chopMode == 3 || e.mods.isAltDown()) { proc.addChop(at); return; }
        for (auto& [a, b] : proc.slices()) if (at >= a && at < b) { previewA = a; previewB = b; proc.auditionRegion(a, b); break; }
    }
    void mouseDrag(const juce::MouseEvent& e) override {
        auto s = proc.sample(); if (!s) return;
        const int at = juce::jlimit(0, s->len, sampleAt(e.position.x));
        switch (drag) {
            case Drag::overview: moveOverview(e.position.x, *s); break;
            case Drag::start: case Drag::end: {
                const int k = drag == Drag::start ? kStart : kEnd;
                if (auto* q = proc.apvts.getParameter(pid(proc.selected, keyId(k)))) q->setValueNotifyingHost((float)proc.snapToZero(at) / s->len);
                repaint(); break; }
            case Drag::marker: { proc.moveChop(markerIndex, proc.snapToZero(at));
                // keep following the same marker after the re-sort
                int best = 0; for (int k = 0; k < (int)proc.chops.size(); k++) if (std::abs(proc.chops[(size_t)k] - at) < std::abs(proc.chops[(size_t)best] - at)) best = k;
                markerIndex = best; repaint(); break; }
            case Drag::none: break;
        }
    }
    void mouseUp(const juce::MouseEvent&) override {
        if (drag == Drag::start || drag == Drag::end) if (auto* q = proc.apvts.getParameter(pid(proc.selected, keyId(drag == Drag::start ? kStart : kEnd)))) q->endChangeGesture();
        drag = Drag::none;
    }
    void mouseDoubleClick(const juce::MouseEvent& e) override {
        auto s = proc.sample(); if (!s || !main.contains(e.position)) return;
        const int at = sampleAt(e.position.x);
        for (auto& [a, b] : proc.slices()) if (at >= a && at < b) {
            proc.assignRegion(proc.selected, a, b);
            proc.padDown.fetch_or(1ull << proc.selected);
            proc.selected = (proc.selected + 1) % kPads;   // ready for the next chop, MPC style
            if (onSelectionChanged) onSelectionChanged();
            break;
        }
    }
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override {
        auto s = proc.sample(); if (!s) return;
        if (std::abs(w.deltaX) > std::abs(w.deltaY) || e.mods.isShiftDown()) {   // scroll
            const double d = -(std::abs(w.deltaX) > std::abs(w.deltaY) ? w.deltaX : w.deltaY) * (v1 - v0) * 0.5;
            v0 += d; v1 += d;
        } else {                                                                  // zoom around the mouse
            const double at = sampleAt(e.position.x), f = std::pow(0.8, w.deltaY * 4.0);
            v0 = at - (at - v0) * f; v1 = at + (v1 - at) * f;
        }
        clampView(*s); repaint();
    }
    void mouseMove(const juce::MouseEvent& e) override {
        const auto [pa, pb] = proc.padRegion(proc.selected);
        bool edge = std::abs(e.position.x - xOf(pa)) < 6 || std::abs(e.position.x - xOf(pb)) < 6;
        for (int c : proc.chops) edge = edge || std::abs(e.position.x - xOf(c)) < 5;
        setMouseCursor(edge && main.expanded(0, 20).contains(e.position) ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor);
    }
    void zoomToPad() { const auto [a, b] = proc.padRegion(proc.selected); const double pad = (b - a) * 0.15 + 100; v0 = a - pad; v1 = b + pad; if (auto s = proc.sample()) clampView(*s); repaint(); }
    void zoomAll() { if (auto s = proc.sample()) { v0 = 0; v1 = s->len; } repaint(); }

private:
    static constexpr int kOverview = 34;
    enum class Drag { none, overview, start, end, marker };
    ChopProcessor& proc;
    juce::Rectangle<float> main, overview;
    double v0 = 0, v1 = 0, previewA = 0, previewB = 0;
    Drag drag = Drag::none; int markerIndex = -1;
    int lastVersion = -1; const SampleSet* lastSample = nullptr; std::vector<std::pair<int, double>> lastHeads; juce::String lastPadKey;
    juce::String padKey() const { const auto [a, b] = proc.padRegion(proc.selected); juce::String k; k << proc.selected << ":" << a << ":" << b << ":" << bank;
        for (int s = 0; s < kStems; s++) k << ":" << (int)proc.pv(proc.selected, kDrums + s); return k; }
    float xOf(double smp) const { return main.getX() + (float)((smp - v0) / std::max(1.0, v1 - v0) * main.getWidth()); }
    int sampleAt(float x) const { return (int)std::lround(v0 + (x - main.getX()) / std::max(1.0f, main.getWidth()) * (v1 - v0)); }
    void clampView(const SampleSet& s) {
        double w = juce::jlimit(64.0, (double)s.len, v1 - v0);
        if (v1 <= v0) w = s.len;
        v0 = juce::jlimit(0.0, std::max(0.0, s.len - w), v0); v1 = v0 + w;
    }
    void moveOverview(float x, const SampleSet& s) { const double c = (x - overview.getX()) / std::max(1.0f, overview.getWidth()) * s.len, w = v1 - v0; v0 = c - w / 2; v1 = c + w / 2; clampView(s); repaint(); }
    void beginPadGesture(int key) { if (auto* q = proc.apvts.getParameter(pid(proc.selected, keyId(key)))) q->beginChangeGesture(); }
};

// ---------------------------------------------------------------- 4 x 4 pads, MPC layout (pad 1 bottom left)
class PadGrid : public juce::Component {
public:
    PadGrid(ChopProcessor& p) : proc(p) {}
    int bank = 0;
    std::function<void(int)> onSelect;
    void tick() {
        bool dirty = false;
        for (int i = 0; i < kPads; i++) {
            float& v = shown[(size_t)i]; const float in = proc.light(i);
            const float nv = in > 0 ? 1.0f : v * 0.82f;
            if (std::abs(nv - v) > 0.003f) { v = nv; dirty = true; } else if (v > 0 && nv < 0.01f) { v = 0; dirty = true; }
        }
        const int rv = proc.renderVersion.load() + proc.version.load();
        if (rv != lastRender) { lastRender = rv; dirty = true; }
        if (dirty || ++slow % 10 == 0) repaint();
    }
    void paint(juce::Graphics& g) override {
        auto s = proc.sample(); auto pk = proc.peaks();
        for (int i = 0; i < kPadsPerBank; i++) {
            const int pad = bank * kPadsPerBank + i;
            auto r = cell(i);
            const bool sel = pad == proc.selected; const float lit = shown[(size_t)pad];
            station::drawGlow(g, r, 9, kAccent, lit);   // only while the pad sounds
            station::drawPlate(g, r, 9, sel ? 1.0f : 0.7f);
            if (lit > 0.01f) { g.setColour(kAccent.withAlpha(0.5f * lit)); g.fillRoundedRectangle(r, 9); }
            g.setColour(sel ? kAccent : hairline); g.drawRoundedRectangle(r.reduced(0.5f), 9, sel ? 2.0f : 1.0f);
            auto t = r.reduced(10, 8);
            auto top = t.removeFromTop(13);
            station::drawCaps(g, padName(pad), top, juce::Justification::centredLeft, 9.0f, sel ? kAccent.darker(0.25f) : ink);
            g.setFont(station::mono(9.0f)); g.setColour(dim);
            g.drawText(juce::MidiMessage::getMidiNoteName(juce::roundToInt(proc.pv(pad, kNote)), true, true, 3), top, juce::Justification::centredRight);
            auto chips = t.removeFromBottom(13);
            // thumbnail of the pad's region
            if (s && pk) {
                const auto [a, b] = proc.padRegion(pad);
                const bool full = a == 0 && b == s->len;
                auto wr = t.reduced(0, 3);
                const bool rev = proc.pv(pad, kReverse) > 0.5f;
                if (rev) { g.saveState(); g.addTransform(juce::AffineTransform::scale(-1, 1, wr.getCentreX(), 0)); }
                drawLane(g, wr, *s, *pk, 0, a, b, (full ? faint : kMixColour).withAlpha(full ? 0.6f : 0.75f));
                if (rev) g.restoreState();
            }
            g.setFont(station::mono(8.5f, true));
            auto chip = [&](const juce::String& txt, juce::Colour c) { const float w = 6.0f + txt.length() * 5.6f; auto cr = chips.removeFromLeft(w); chips.removeFromLeft(3);
                g.setColour(c.withAlpha(0.14f)); g.fillRoundedRectangle(cr, 2); g.setColour(c.darker(0.3f)); g.drawText(txt, cr, juce::Justification::centred); };
            if (proc.pv(pad, kReverse) > 0.5f) chip("REV", kAccent);
            const int tm = juce::roundToInt(proc.pv(pad, kTime)); if (tm == 1) chip("WARP", kStemColour[1]); else if (tm == 2) chip("STR", kStemColour[1]);
            const int md = juce::roundToInt(proc.pv(pad, kMode)); if (md == 2) chip("LOOP", kStemColour[2]); else if (md == 1) chip("HOLD", kStemColour[2]);
            const int mg = juce::roundToInt(proc.pv(pad, kMute)); if (mg > 0) chip("M" + juce::String(mg), ink);
            bool st = false; for (int k = 0; k < kStems; k++) st = st || proc.pv(pad, kDrums + k) < 99.5f; if (st && s && s->hasStems) chip("STEM", kStemColour[3]);
        }
    }
    void mouseDown(const juce::MouseEvent& e) override {
        dragPad = -1; dragged = false;
        for (int i = 0; i < kPadsPerBank; i++) if (cell(i).contains(e.position)) {
            const int pad = bank * kPadsPerBank + i;
            proc.padDown.fetch_or(1ull << pad); down = pad; dragPad = pad;
            if (proc.selected != pad) { proc.selected = pad; if (onSelect) onSelect(pad); proc.wakeRenderer(); }
            repaint(); return;
        }
    }
    void mouseUp(const juce::MouseEvent&) override { if (down >= 0) proc.padUp.fetch_or(1ull << down); down = -1; }
    void mouseDrag(const juce::MouseEvent& e) override {
        // drag a pad out of the plugin: its audio as a WAV file (drop it on a playlist or the browser)
        if (dragPad < 0 || dragged || e.getDistanceFromDragStart() < 10 || getLocalBounds().contains(e.getPosition())) return;
        dragged = true;
        if (down >= 0) { proc.padUp.fetch_or(1ull << down); down = -1; }
        const auto f = proc.exportPad(dragPad);
        if (f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles({ f.getFullPathName() }, false, this);
    }
private:
    juce::Rectangle<float> cell(int i) const {
        const float w = getWidth() / 4.0f, h = getHeight() / 4.0f;
        const int col = i % 4, row = 3 - i / 4;
        return { col * w + 4, row * h + 4, w - 8, h - 8 };
    }
    ChopProcessor& proc; std::array<float, kPads> shown{}; int slow = 0, down = -1, dragPad = -1, lastRender = -1; bool dragged = false;
};

// ---------------------------------------------------------------- MPK mini: on / off, learn, and what the 8 knobs do
class MpkStrip : public juce::Component {
public:
    explicit MpkStrip(ChopProcessor& p) : proc(p), enable(p.apvts, "mpk", "MPK mini") {
        for (juce::Component* c : std::initializer_list<juce::Component*>{ &enable, &learn, &reset }) addAndMakeVisible(c);
        learn.onClick = [this] { if (proc.learnPad.load() >= 0) proc.stopPadLearn(); else proc.startPadLearn(); refresh(); };
        reset.onClick = [this] { proc.resetMpk(); refresh(); };
        enable.button.setTooltip("Akai MPK mini: pads play the bank you are on, knobs K1-K8 edit the pad you last hit, the joystick bends, "
                                 "Prog Change pads 1-5 pick bank A-D or 16 Levels");
        learn.setTooltip("Only needed if your MPK mini sends other notes: hit pads 1-8 on bank A, then 1-8 on bank B");
        reset.setTooltip("Back to the MPK mini's own notes (pads 36-51) and knobs (CC 70-77)");
        learn.getProperties().set("led", true);
    }
    void tick() {
        const bool on = proc.p("mpk") > 0.5f;
        const bool live = juce::Time::getMillisecondCounterHiRes() - proc.mpkSeen.load() < 160;
        const int lk = proc.lastKnob.exchange(-1);
        if (lk >= 0) { knobFlash[(size_t)lk] = 1.0f; }
        bool dirty = live != wasLive || on != wasOn || proc.learnPad.load() != wasLearn || proc.learnKnob.load() != wasKnob || lk >= 0 || ++blink % 15 == 0;
        for (auto& f : knobFlash) if (f > 0) { f = f < 0.02f ? 0.0f : f * 0.85f; dirty = true; }
        wasLive = live; wasOn = on;
        if (dirty) refresh();
    }
    void refresh() {
        wasLearn = proc.learnPad.load(); wasKnob = proc.learnKnob.load();
        learn.setButtonText(wasLearn >= 0 ? "Stop learning" : "Learn pads");
        learn.setToggleState(wasLearn >= 0, juce::dontSendNotification);
        for (juce::Component* c : std::initializer_list<juce::Component*>{ &learn, &reset }) c->setEnabled(wasOn);
        repaint();
    }
    void paint(juce::Graphics& g) override {
        // activity light: MIDI arriving
        auto led = ledArea.toFloat();
        g.setColour(wasLive ? kAccent : faint.withAlpha(0.5f)); g.fillEllipse(led);
        if (wasLive) station::drawGlow(g, led, led.getWidth() / 2, kAccent, 1.0f);
        // what is happening
        g.setFont(station::mono(10.0f)); g.setColour(dim);
        juce::String msg;
        const int bank = proc.padBank();
        if (!wasOn) msg = "Off: pads go by Note";
        else if (wasLearn >= 0) msg = "Hit pad " + juce::String(wasLearn % 8 + 1) + (wasLearn < 8 ? " (bank A)" : " (bank B)");
        else if (wasKnob >= 0) msg = "Turn a knob for " + juce::String(mpkKnobName(wasKnob));
        else if (bank == kLevelsBank) msg = "16 Levels on " + padName(juce::jlimit(0, kPads - 1, juce::roundToInt(proc.p("keyspad")) - 1));
        else msg = "Bank " + juce::String(bankName(bank)) + "  K1-K8 > " + padName(proc.selected);
        g.drawText(msg, statusArea, juce::Justification::centredLeft, true);
        // the eight knobs, in the MPK's own layout (K1-K4 over K5-K8). Click one to learn it.
        for (int k = 0; k < kMpkKnobs; k++) {
            auto r = knobCell(k);
            const bool learning = wasKnob == k, flash = knobFlash[(size_t)k] > 0.01f;
            station::drawPlate(g, r, 6, 0.6f);
            if (learning && blink % 30 < 15) { g.setColour(kAccent.withAlpha(0.25f)); g.fillRoundedRectangle(r, 6); }
            if (flash) { g.setColour(kAccent.withAlpha(0.35f * knobFlash[(size_t)k])); g.fillRoundedRectangle(r, 6); }
            g.setColour(learning ? kAccent : hairline); g.drawRoundedRectangle(r.reduced(0.5f), 6, learning ? 1.6f : 1.0f);
            auto t = r.reduced(7, 2);
            station::drawCaps(g, "K" + juce::String(k + 1), t.removeFromLeft(18), juce::Justification::centredLeft, 8.5f, kAccent.darker(0.2f));
            g.setFont(station::sans(11.0f, station::medium)); g.setColour(wasOn ? ink : dim);
            g.drawText(mpkKnobName(k), t, juce::Justification::centredLeft, true);
            g.setFont(station::mono(8.5f)); g.setColour(faint);
            g.drawText(juce::String(proc.mpkCC[(size_t)k].load()), t, juce::Justification::centredRight, false);
        }
    }
    void mouseDown(const juce::MouseEvent& e) override {
        if (proc.p("mpk") < 0.5f) return;
        for (int k = 0; k < kMpkKnobs; k++) if (knobCell(k).contains(e.position)) {
            if (proc.learnKnob.load() == k) proc.learnKnob = -1; else proc.startKnobLearn(k);
            refresh(); return;
        }
    }
    void resized() override {
        auto r = getLocalBounds();
        auto top = r.removeFromTop(26);
        enable.setBounds(top.removeFromLeft(112));
        top.removeFromLeft(6); ledArea = top.removeFromLeft(10).withSizeKeepingCentre(8, 8);
        reset.setBounds(top.removeFromRight(56).reduced(1, 2)); top.removeFromRight(4);
        learn.setBounds(top.removeFromRight(104).reduced(1, 2)); top.removeFromRight(6);
        statusArea = top.withTrimmedLeft(8);
        r.removeFromTop(6); knobs = r;
    }
private:
    juce::Rectangle<float> knobCell(int k) const {
        const float w = knobs.getWidth() / 4.0f, h = knobs.getHeight() / 2.0f;
        return { knobs.getX() + (k % 4) * w + 2, knobs.getY() + (k / 4) * h + 2, w - 4, h - 4 };
    }
    ChopProcessor& proc;
    Switch enable;
    juce::TextButton learn{ "Learn pads" }, reset{ "Reset" };
    juce::Rectangle<int> ledArea, statusArea, knobs;
    std::array<float, kMpkKnobs> knobFlash{};
    bool wasLive = false, wasOn = true; int wasLearn = -1, wasKnob = -1, blink = 0;
};

// ---------------------------------------------------------------- the editor
class ChopEditor : public Editor, public juce::FileDragAndDropTarget {
public:
    explicit ChopEditor(ChopProcessor& p) : Editor(p, "Chop", "Sampler", kAccent, 1280, 860), cp(p), wave(p), pads(p), mpk(p), keys(p.apvts, "keys") {
        volume.setSliderStyle(juce::Slider::LinearHorizontal); volume.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        volumeAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.apvts, "volume", volume);
        volume.setDoubleClickReturnValue(true, 0.0); volume.setTooltip("Volume");
        for (juce::Component* c : std::initializer_list<juce::Component*>{ &load, &sampleName, &bpmLabel, &bpmEdit, &detect, &halfBpm, &doubleBpm, &stemsButton, &cancelStems, &quality,
                                                                         &wave, &lanes, &zoomPad, &zoomAll, &chop, &clear, &toPads, &chopInfo, &sens, &grid, &equal, &pads, &mpk, &volume, &keys, &status, &allPads })
            body.addAndMakeVisible(c);
        for (int b = 0; b < kBanks; b++) { auto* bt = bankButtons.add(new juce::TextButton(bankName(b))); bt->getProperties().set("led", true); bt->onClick = [this, b] { setBank(b); cp.setPadBank(b); }; body.addAndMakeVisible(bt); }
        levels.getProperties().set("led", true); body.addAndMakeVisible(levels);
        levels.setTooltip("16 Levels: the MPK's 16 pads play the selected pad at 16 pitches, pad 1 at its own pitch");
        levels.onClick = [this] { if (cp.padBank() == kLevelsBank) cp.setPadBank(pads.bank); else { if (auto* q = cp.apvts.getParameter("keyspad")) q->setValueNotifyingHost(q->convertTo0to1((float)(cp.selected + 1))); cp.setPadBank(kLevelsBank); } };
        const char* modes[4] = { "Transient", "Beat grid", "Equal", "Manual" };
        for (int m = 0; m < 4; m++) { auto* bt = modeButtons.add(new juce::TextButton(modes[m])); bt->getProperties().set("led", true); bt->onClick = [this, m] { cp.chopMode = m; refreshChopBar(); }; body.addAndMakeVisible(bt); }
        const char* quick[6] = { "Full", "Drums", "Bass", "Other", "Vocals", "Instr" };
        for (int q = 0; q < 6; q++) { auto* bt = stemButtons.add(new juce::TextButton(quick[q])); bt->onClick = [this, q] { applyStems(q); }; body.addAndMakeVisible(bt); }

        load.onClick = [this] { openFile(); };
        load.setTooltip("Load a sample (or drop a file anywhere on the plugin)");
        sampleName.setFont(station::sans(15.0f, station::medium)); sampleName.setColour(juce::Label::textColourId, ink);
        bpmLabel.setText("BPM", juce::dontSendNotification); bpmLabel.setFont(station::caps(8.5f)); bpmLabel.setColour(juce::Label::textColourId, dim);
        bpmEdit.setEditable(true); bpmEdit.setFont(station::mono(14.0f, true)); bpmEdit.setJustificationType(juce::Justification::centred);
        bpmEdit.setColour(juce::Label::textColourId, ink); bpmEdit.setTooltip("The sample's tempo: Warp stretches pads from this to the project tempo. Click to type.");
        bpmEdit.onTextChange = [this] { cp.setBpm(bpmEdit.getText().getDoubleValue()); };
        detect.onClick = [this] { cp.redetectBpm(); }; detect.setTooltip("Detect the tempo again");
        halfBpm.onClick = [this] { cp.setBpm(cp.bpm() / 2); }; doubleBpm.onClick = [this] { cp.setBpm(cp.bpm() * 2); };
        stemsButton.onClick = [this] { cp.separateStems(); };
        stemsButton.setTooltip("Split the sample into drums, bass, other and vocals with Demucs v4. Stems are cached, so each sample is only separated once.");
        cancelStems.onClick = [this] { cp.cancelStems(); };
        quality.addItem("Standard", 1); quality.addItem("Best (4x slower)", 2);
        quality.setSelectedId(cp.bestQuality ? 2 : 1, juce::dontSendNotification);
        quality.onChange = [this] { cp.bestQuality = quality.getSelectedId() == 2; };
        quality.setTooltip("Best uses the four fine-tuned Demucs models (htdemucs_ft) if they are installed");

        lanes.setClickingTogglesState(true); lanes.setToggleState(true, juce::dontSendNotification); lanes.getProperties().set("led", true);
        lanes.onClick = [this] { wave.showStems = lanes.getToggleState(); wave.repaint(); };
        zoomPad.onClick = [this] { wave.zoomToPad(); }; zoomAll.onClick = [this] { wave.zoomAll(); };
        chop.onClick = [this] {
            switch (cp.chopMode) { case 0: cp.chopTransients(); break; case 1: cp.chopGrid(); break; case 2: cp.chopEqual(cp.equalCount); break; default: break; }
        };
        chop.setTooltip("Place chop markers. Transient listens to the selected pad's stem mix once stems exist.");
        clear.onClick = [this] { cp.setChops({}); cp.status = "Chops cleared"; };
        toPads.onClick = [this] { cp.assignChops(cp.selected); };
        toPads.setTooltip("Put chop 1 on the selected pad, chop 2 on the next ... (start on A01 for a whole kit)");
        sens.setSliderStyle(juce::Slider::LinearHorizontal); sens.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0); sens.setRange(0, 1); sens.setValue(cp.sensitivity, juce::dontSendNotification);
        sens.onValueChange = [this] { cp.sensitivity = sens.getValue(); };
        sens.setTooltip("Transient sensitivity: more finds quieter hits");
        const char* div[6] = { "1/16", "1/8", "1/4 (beat)", "1/2", "1 bar", "2 bars" };
        for (int d = 0; d < 6; d++) grid.addItem(div[d], d + 1);
        grid.setSelectedId(cp.gridDiv + 1, juce::dontSendNotification); grid.onChange = [this] { cp.gridDiv = grid.getSelectedId() - 1; };
        for (int c : { 2, 3, 4, 6, 8, 12, 16, 24, 32, 48, 64 }) equal.addItem(juce::String(c) + " slices", c);
        equal.setSelectedId(cp.equalCount, juce::dontSendNotification); equal.onChange = [this] { cp.equalCount = equal.getSelectedId(); };
        chopInfo.setFont(station::mono(10.5f)); chopInfo.setColour(juce::Label::textColourId, dim); chopInfo.setJustificationType(juce::Justification::centredRight);
        status.setFont(station::mono(10.5f)); status.setColour(juce::Label::textColourId, dim);
        allPads.setTooltip("Stem buttons set every pad, not just the selected one");

        pads.bank = cp.selected / kPadsPerBank; wave.bank = pads.bank;
        pads.onSelect = [this](int) { buildPad(); resized(); body.repaint(); wave.repaint(); };
        wave.onSelectionChanged = [this] { if (cp.selected / kPadsPerBank != pads.bank) setBank(cp.selected / kPadsPerBank, false); buildPad(); resized(); body.repaint(); pads.repaint(); };
        buildPad(); refreshChopBar(); setBank(pads.bank, false);
        setReady();
    }
    bool isInterestedInFileDrag(const juce::StringArray& files) override {
        for (auto& f : files) if (juce::File(f).hasFileExtension("wav;aif;aiff;flac;mp3;ogg")) return true;
        return false;
    }
    void filesDropped(const juce::StringArray& files, int, int) override {
        for (auto& f : files) if (juce::File(f).hasFileExtension("wav;aif;aiff;flac;mp3;ogg")) { cp.loadFile(juce::File(f)); return; }
    }

protected:
    void setBank(int b, bool selectToo = true) {
        pads.bank = wave.bank = b;
        for (int i = 0; i < kBanks; i++) bankButtons[i]->setToggleState(i == b, juce::dontSendNotification);
        if (selectToo) { cp.selected = b * kPadsPerBank + cp.selected % kPadsPerBank; buildPad(); resized(); }
        pads.repaint(); wave.repaint(); body.repaint();
    }
    void refreshChopBar() {
        for (int m = 0; m < 4; m++) modeButtons[m]->setToggleState(m == cp.chopMode, juce::dontSendNotification);
        sens.setVisible(cp.chopMode == 0); grid.setVisible(cp.chopMode == 1); equal.setVisible(cp.chopMode == 2);
        chop.setEnabled(cp.chopMode != 3);
        body.repaint(chopBarArea);
    }
    void applyStems(int q) {
        static const float lv[6][kStems] = { { 100, 100, 100, 100 }, { 100, 0, 0, 0 }, { 0, 100, 0, 0 }, { 0, 0, 100, 0 }, { 0, 0, 0, 100 }, { 100, 100, 100, 0 } };
        const bool every = allPads.getToggleState();
        for (int p = 0; p < kPads; p++) if (every || p == cp.selected) for (int k = 0; k < kStems; k++) cp.setParam(p, kDrums + k, lv[q][k]);
        cp.wakeRenderer();
    }
    void openFile() {
        chooser = std::make_unique<juce::FileChooser>("Load a sample", lastDir, "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& fc) {
            const auto f = fc.getResult(); if (f.existsAsFile()) { lastDir = f.getParentDirectory(); cp.loadFile(f); }
        });
    }
    void buildPad() {
        const int i = cp.selected; auto& s = cp.apvts;
        dials.clear(); segs.clear(); reverse.reset(); mute.reset();
        static std::deque<std::string> keep;
        auto K = [&](int key) { keep.push_back(pid(i, keyId(key)).toStdString()); return keep.back().c_str(); };
        const std::pair<int, const char*> dl[] = { { kStart, "Start" }, { kEnd, "End" }, { kTune, "Tune" }, { kFine, "Fine" }, { kLevel, "Level" }, { kPan, "Pan" }, { kVel, "Velocity" }, { kNote, "Note" },
                                                   { kAttack, "Attack" }, { kDecay, "Decay" }, { kSustain, "Sustain" }, { kRelease, "Release" }, { kStretch, "Stretch" },
                                                   { kDrums, "Drums" }, { kBass, "Bass" }, { kOther, "Other" }, { kVocals, "Vocals" } };
        for (auto& [k, name] : dl) { dials.push_back(std::make_unique<Dial>(s, K(k), name, true)); body.addAndMakeVisible(*dials.back()); }
        segs.push_back(std::make_unique<Segments>(s, K(kMode)));
        segs.push_back(std::make_unique<Segments>(s, K(kTime)));
        segs.push_back(std::make_unique<Segments>(s, K(kAlgo)));
        segs.push_back(std::make_unique<Segments>(s, K(kPoly)));
        for (auto& sg : segs) body.addAndMakeVisible(*sg);
        reverse = std::make_unique<Switch>(s, K(kReverse), "Reverse"); body.addAndMakeVisible(*reverse);
        mute = std::make_unique<Choice>(s, K(kMute), "Mute group"); body.addAndMakeVisible(*mute);
        for (int k = 0; k < kStems; k++) dials[(size_t)(13 + k)]->slider.setColour(juce::Slider::rotarySliderFillColourId, kStemColour[k]);
    }
    void layout(juce::Rectangle<int> r) override {
        // top bar
        topArea = r.removeFromTop(46);
        {   auto t = topArea.reduced(2, 6);
            load.setBounds(t.removeFromLeft(86)); t.removeFromLeft(12);
            auto right = t.removeFromRight(470);
            quality.setBounds(right.removeFromRight(150)); right.removeFromRight(8);
            cancelStems.setBounds(right.removeFromRight(70)); right.removeFromRight(6);
            stemsButton.setBounds(right.removeFromRight(150)); right.removeFromRight(18);
            stemBarArea = stemsButton.getBounds().getUnion(cancelStems.getBounds());
            auto bpm = t.removeFromRight(270);
            bpmLabel.setBounds(bpm.removeFromLeft(34)); bpmEdit.setBounds(bpm.removeFromLeft(74)); bpm.removeFromLeft(6);
            detect.setBounds(bpm.removeFromLeft(62)); bpm.removeFromLeft(4); halfBpm.setBounds(bpm.removeFromLeft(42)); bpm.removeFromLeft(4); doubleBpm.setBounds(bpm.removeFromLeft(42));
            bpmArea = bpmLabel.getBounds().getUnion(bpmEdit.getBounds());
            sampleName.setBounds(t);
        }
        r.removeFromTop(6);
        waveArea = r.removeFromTop(330);
        {   auto a = waveArea.reduced(14, 10).withTrimmedTop(station::kModuleTitle - 10);
            chopBarArea = a.removeFromBottom(36); a.removeFromBottom(8);
            wave.setBounds(a);
            auto b = chopBarArea;
            for (auto* m : modeButtons) m->setBounds(b.removeFromLeft(88).reduced(2, 3));
            b.removeFromLeft(10);
            auto ctl = b.removeFromLeft(190).reduced(2, 4); sens.setBounds(ctl); grid.setBounds(ctl); equal.setBounds(ctl);
            b.removeFromLeft(8);
            chop.setBounds(b.removeFromLeft(72).reduced(2, 3)); clear.setBounds(b.removeFromLeft(64).reduced(2, 3)); toPads.setBounds(b.removeFromLeft(118).reduced(2, 3));
            zoomAll.setBounds(b.removeFromRight(54).reduced(2, 3)); zoomPad.setBounds(b.removeFromRight(70).reduced(2, 3)); lanes.setBounds(b.removeFromRight(70).reduced(2, 3));
            chopInfo.setBounds(b.reduced(6, 0));
            const auto lt = waveArea.reduced(14, 10).removeFromTop(station::kModuleTitle - 10);
            status.setBounds(lt.withTrimmedLeft(110).withTrimmedRight(4).translated(0, 0));
        }
        r.removeFromTop(10);
        padsArea = r.removeFromLeft(470);
        {   auto a = padsArea.reduced(14, 10).withTrimmedTop(station::kModuleTitle - 10);
            auto bar = a.removeFromTop(32);
            for (auto* bt : bankButtons) bt->setBounds(bar.removeFromLeft(40).reduced(2, 2));
            levels.setBounds(bar.removeFromLeft(48).reduced(2, 2));
            volume.setBounds(bar.removeFromRight(80).reduced(0, 6)); volumeLabel = bar.removeFromRight(48);
            bar.removeFromRight(6);
            keys.setBounds(bar.removeFromRight(108).reduced(0, 1));
            a.removeFromTop(6);
            mpk.setBounds(a.removeFromBottom(92));
            a.removeFromBottom(6);
            pads.setBounds(a);
        }
        r.removeFromLeft(10);
        editArea = r;
        {   auto a = editArea.reduced(14, 10).withTrimmedTop(station::kModuleTitle - 10);
            const int rowH = 92;
            auto row1 = a.removeFromTop(rowH); a.removeFromTop(4);
            auto row2 = a.removeFromTop(rowH); a.removeFromTop(8);
            const int w = row1.getWidth() / 8;
            for (int k = 0; k < 8 && k < (int)dials.size(); k++) dials[(size_t)k]->setBounds(row1.removeFromLeft(w));
            for (int k = 8; k < 13 && k < (int)dials.size(); k++) dials[(size_t)k]->setBounds(row2.removeFromLeft(w));
            row2.removeFromLeft(8); stemsLabelArea = row2.removeFromTop(0);
            const int sw = row2.getWidth() / 4;
            for (int k = 13; k < 17 && k < (int)dials.size(); k++) dials[(size_t)k]->setBounds(row2.removeFromLeft(sw));
            // segments
            auto row3 = a.removeFromTop(40);
            const int cw = row3.getWidth();
            labels[0] = row3.removeFromLeft(cw * 30 / 100); labels[1] = row3.removeFromLeft(cw * 28 / 100); labels[2] = row3.removeFromLeft(cw * 20 / 100); labels[3] = row3;
            for (int k = 0; k < 4 && k < (int)segs.size(); k++) segs[(size_t)k]->setBounds(labels[(size_t)k].withTrimmedTop(14).reduced(2, 0));
            a.removeFromTop(8);
            auto row4 = a.removeFromTop(44);
            if (reverse) reverse->setBounds(row4.removeFromLeft(110).withTrimmedTop(14));
            row4.removeFromLeft(10);
            if (mute) mute->setBounds(row4.removeFromLeft(150));
            row4.removeFromLeft(16);
            stemRow = row4;
            auto sb = row4.withTrimmedTop(14);
            allPads.setBounds(sb.removeFromRight(86));
            const int bw = sb.getWidth() / 6;
            for (auto* b : stemButtons) b->setBounds(sb.removeFromLeft(bw).reduced(2, 1));
        }
    }
    void paintBody(juce::Graphics& g) override {
        module(g, topArea.expanded(0, 0), {}, {});
        module(g, waveArea, "Sample", "CH-01");
        module(g, padsArea, "Pads", "CH-02");
        module(g, editArea, "Pad " + padName(cp.selected), "CH-03");
        const char* caps[4] = { "Play", "Time", "Stretch algorithm", "Voices" };
        for (int k = 0; k < 4; k++) station::drawCaps(g, caps[k], labels[(size_t)k].withHeight(12).toFloat().translated(4, 0), juce::Justification::centredLeft, 8.5f, dim);
        station::drawCaps(g, cp.sample() && cp.sample()->hasStems ? "Stems" : "Stems (separate the sample first)", stemRow.withHeight(12).toFloat().translated(2, 0), juce::Justification::centredLeft, 8.5f, dim);
        station::drawCaps(g, "Volume", volumeLabel.toFloat(), juce::Justification::centredRight, 8.5f, dim);
        // stem progress
        const auto st = (ChopProcessor::StemState)cp.stemState.load();
        if (cp.stemsRunning()) {
            auto b = stemsButton.getBounds().toFloat().reduced(2, 3);
            g.setColour(kAccent.withAlpha(0.18f)); g.fillRoundedRectangle(b.withWidth(b.getWidth() * juce::jlimit(0.02f, 1.0f, cp.stemProgress.load())), 5);
        }
        (void)st;
    }
    void tick() override {
        wave.tick(); pads.tick(); mpk.tick();
        // the MPK's bank (a parameter: Prog Change pads and automation move it) shows on the bank buttons
        if (const int pb = cp.padBank(); pb != shownPadBank) {
            shownPadBank = pb;
            levels.setToggleState(pb == kLevelsBank, juce::dontSendNotification);
            if (pb < kLevelsBank && pb != pads.bank) setBank(pb, true);
        }
        const auto s = cp.sample();
        sampleName.setText(s ? cp.info().name + "   " + timeText(s->len / s->sr) + "   " + juce::String(s->sr / 1000.0, 1) + " kHz" : (cp.loading ? juce::String("Loading ...") : juce::String("No sample")), juce::dontSendNotification);
        if (!bpmEdit.isBeingEdited()) bpmEdit.setText(cp.bpm() > 0 ? juce::String(cp.bpm(), 2) : juce::String("-"), juce::dontSendNotification);
        const auto st = (ChopProcessor::StemState)cp.stemState.load();
        const bool running = cp.stemsRunning();
        juce::String sb = "Separate stems";
        if (running) sb = st == ChopProcessor::StemState::loadingModel ? juce::String("Loading model ...") : "Separating " + juce::String(juce::roundToInt(cp.stemProgress.load() * 100)) + "%";
        else if (s && s->hasStems) sb = "Stems ready";
        stemsButton.setButtonText(sb);
        stemsButton.setEnabled(s != nullptr && !running && !(s && s->hasStems));
        cancelStems.setEnabled(running);
        quality.setEnabled(!running && ChopProcessor::bestAvailable());
        if (running) body.repaint(stemsButton.getBounds());
        juce::String msg = cp.status;
        if (st == ChopProcessor::StemState::failed || (!running && cp.stemMessage == "Cancelled")) msg = cp.stemMessage;
        if (!ChopProcessor::modelAvailable() && s && !s->hasStems) msg = "Stem model not installed (see INSTALL)";
        status.setText(msg, juce::dontSendNotification);
        chopInfo.setText(s ? juce::String((int)cp.chops.size() + 1) + " chops" + (cp.hostTempo() > 0 ? "   project " + juce::String(cp.hostTempo(), 1) + " BPM" : juce::String()) : juce::String(), juce::dontSendNotification);
        for (auto* b : stemButtons) b->setEnabled(s && s->hasStems);
        for (size_t k = 13; k < dials.size(); k++) dials[k]->setAlpha(s && s->hasStems ? 1.0f : 0.4f);
        // stretch dial only matters in Stretch mode, the algorithm only when stretching
        const int tm = juce::roundToInt(cp.pv(cp.selected, kTime));
        if (dials.size() > 12) dials[12]->setAlpha(tm == 2 ? 1.0f : 0.4f);
        if (segs.size() > 2) segs[2]->setAlpha(tm == 0 ? 0.4f : 1.0f);
        if (cp.selected != shownPad) { shownPad = cp.selected; if (cp.selected / kPadsPerBank != pads.bank) setBank(cp.selected / kPadsPerBank, false); buildPad(); resized(); body.repaint(); }
        // keys mode follows the selected pad
        if ((cp.p("keys") > 0.5f || cp.padBank() == kLevelsBank) && juce::roundToInt(cp.p("keyspad")) != cp.selected + 1)
            if (auto* q = cp.apvts.getParameter("keyspad")) q->setValueNotifyingHost(q->convertTo0to1((float)(cp.selected + 1)));
    }
private:
    ChopProcessor& cp;
    WaveView wave; PadGrid pads; MpkStrip mpk;
    juce::TextButton levels{ "16 LV" }; int shownPadBank = -1;
    juce::Slider volume; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> volumeAtt; Segments keys;
    juce::Rectangle<int> volumeLabel;
    juce::TextButton load{ "Load" }, detect{ "Detect" }, halfBpm{ "/2" }, doubleBpm{ "x2" }, stemsButton{ "Separate stems" }, cancelStems{ "Cancel" };
    juce::TextButton lanes{ "Lanes" }, zoomPad{ "Zoom pad" }, zoomAll{ "All" }, chop{ "Chop" }, clear{ "Clear" }, toPads{ "Chops > pads" };
    juce::ToggleButton allPads{ "All pads" };
    juce::ComboBox quality, grid, equal;
    juce::Slider sens;
    juce::Label sampleName, bpmLabel, bpmEdit, chopInfo, status;
    juce::OwnedArray<juce::TextButton> bankButtons, modeButtons, stemButtons;
    std::vector<std::unique_ptr<Dial>> dials; std::vector<std::unique_ptr<Segments>> segs;
    std::unique_ptr<Switch> reverse; std::unique_ptr<Choice> mute;
    std::unique_ptr<juce::FileChooser> chooser; juce::File lastDir;
    juce::Rectangle<int> topArea, waveArea, padsArea, editArea, chopBarArea, stemBarArea, bpmArea, stemRow, stemsLabelArea;
    std::array<juce::Rectangle<int>, 4> labels;
    int shownPad = -1;
};

juce::AudioProcessorEditor* ChopProcessor::createEditor() { return new ChopEditor(*this); }
} // namespace lgn::chopui

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new lgn::chopui::ChopProcessor(); }
