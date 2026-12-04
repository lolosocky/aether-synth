#include "Station.h"
#include "StationFontData.h"

namespace station {

const juce::Typeface::Ptr& typeface(Face f) {
    static const juce::Typeface::Ptr faces[5] = {
        juce::Typeface::createSystemTypefaceFor(StationFontData::Orbitron_400Regular_ttf, (size_t)StationFontData::Orbitron_400Regular_ttfSize),
        juce::Typeface::createSystemTypefaceFor(StationFontData::Orbitron_500Medium_ttf, (size_t)StationFontData::Orbitron_500Medium_ttfSize),
        juce::Typeface::createSystemTypefaceFor(StationFontData::Orbitron_700Bold_ttf, (size_t)StationFontData::Orbitron_700Bold_ttfSize),
        juce::Typeface::createSystemTypefaceFor(StationFontData::IBMPlexMono_400Regular_ttf, (size_t)StationFontData::IBMPlexMono_400Regular_ttfSize),
        juce::Typeface::createSystemTypefaceFor(StationFontData::IBMPlexMono_500Medium_ttf, (size_t)StationFontData::IBMPlexMono_500Medium_ttfSize) };
    return faces[juce::jlimit(0, 4, (int)f)];
}

juce::Font caps(float h, Face f, float tracking) { return juce::Font(sans(h, f)).withExtraKerningFactor(tracking * 0.55f); }   // Orbitron is already wide

void drawCaps(juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, juce::Justification j, float size, juce::Colour c, Face f) {
    g.setFont(caps(size, f)); g.setColour(c);
    g.drawText(s.toUpperCase(), r, j, true);
}

// fine horizontal brushing, made once and tiled
static const juce::Image& brushedImage() {
    static const juce::Image img = [] {
        const int W = 512, H = 256;
        juce::Image im(juce::Image::ARGB, W, H, true);
        juce::Random rnd(1977);
        juce::Image::BitmapData d(im, juce::Image::BitmapData::writeOnly);
        std::vector<float> row((size_t)W);
        for (int y = 0; y < H; y++) {
            const float base = rnd.nextFloat() * 2 - 1;                    // each scan line slightly different
            float v = 0;
            for (int x = 0; x < W; x++) { v = v * 0.985f + (rnd.nextFloat() * 2 - 1) * 0.12f; row[(size_t)x] = v; }   // long soft streaks
            for (int x = 0; x < W; x++) {
                // wrap the ends so the tile repeats without a seam
                const float e = juce::jmin(1.0f, juce::jmin(x, W - 1 - x) / 24.0f);
                const float t = juce::jlimit(-1.0f, 1.0f, base * 0.55f + row[(size_t)x] * 0.9f * e);
                d.setPixelColour(x, y, t > 0 ? juce::Colours::white.withAlpha(t * 0.55f) : juce::Colour(0xff10141a).withAlpha(-t * 0.35f));
            }
        }
        return im;
    }();
    return img;
}

// metal flake: many faint specks and a handful of bright stars with small halos, made once and tiled
static const juce::Image& flakeImage() {
    static const juce::Image img = [] {
        const int W = 320, H = 240;
        juce::Image im(juce::Image::ARGB, W, H, true);
        juce::Random rnd(2026);
        {   juce::Image::BitmapData d(im, juce::Image::BitmapData::readWrite);
            for (int k = 0; k < 2600; k++) {   // the flake: single pixels, mostly faint
                const int x = rnd.nextInt(W), y = rnd.nextInt(H);
                const float a = 0.06f + 0.34f * std::pow(rnd.nextFloat(), 2.2f);
                d.setPixelColour(x, y, juce::Colours::white.withAlpha(a));
            }
        }
        juce::Graphics g(im);
        for (int k = 0; k < 7; k++) {      // stars: a soft halo and a bright core, kept off the tile edges
            const float x = 6 + rnd.nextFloat() * (W - 12), y = 6 + rnd.nextFloat() * (H - 12), s = 0.8f + rnd.nextFloat() * 0.9f;
            g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.35f), x, y, juce::Colours::white.withAlpha(0.0f), x + s * 3.5f, y, true));
            g.fillEllipse(x - s * 3.5f, y - s * 3.5f, s * 7, s * 7);
            g.setColour(juce::Colours::white.withAlpha(0.95f)); g.fillEllipse(x - s * 0.7f, y - s * 0.7f, s * 1.4f, s * 1.4f);
        }
        return im;
    }();
    return img;
}

void drawFlake(juce::Graphics& g, juce::Rectangle<float> r, float radius, float amount) {
    if (amount <= 0) return;
    juce::Graphics::ScopedSaveState s(g);
    juce::Path p; p.addRoundedRectangle(r, radius);
    g.reduceClipRegion(p);
    g.setTiledImageFill(flakeImage(), 0, 0, juce::jlimit(0.0f, 1.0f, amount));
    g.fillRect(r);
}

void drawChassis(juce::Graphics& g, juce::Rectangle<float> r) {
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff222428), r.getX(), r.getY(), juce::Colour(0xff0c0d10), r.getRight() * 0.35f, r.getBottom(), false));
    g.fillRect(r);
    drawBrushed(g, r, 0, 0.7f);
    drawFlake(g, r, 0, 1.0f);
}

juce::Colour onAccent(juce::Colour a) { return a.getPerceivedBrightness() > 0.62f ? juce::Colour(0xff111214) : juce::Colours::white; }

void drawBrushed(juce::Graphics& g, juce::Rectangle<float> r, float radius, float amount) {
    juce::Graphics::ScopedSaveState s(g);
    juce::Path p; p.addRoundedRectangle(r, radius);
    g.reduceClipRegion(p);
    g.setTiledImageFill(brushedImage(), (int)r.getX(), (int)r.getY(), juce::jlimit(0.0f, 1.0f, 0.07f * amount));
    g.fillRect(r);
}

// Hard offset shadow: a crisp, unblurred copy of the shape down and to the right.
// strength scales the offset (panels ~6 px, keys ~4 px) and a little of the darkness.
void drawShadow(juce::Graphics& g, juce::Rectangle<float> r, float radius, float k) {
    if (k <= 0) return;
    const float off = 1.5f + 4.5f * juce::jmin(1.0f, k);
    g.setColour(shadowInk.withAlpha(0.55f + 0.3f * juce::jmin(1.0f, k)));
    g.fillRoundedRectangle(r.translated(off, off), radius);
}

void drawGlow(juce::Graphics& g, juce::Rectangle<float> r, float radius, juce::Colour c, float amount) {
    if (amount <= 0.01f) return;
    juce::Path p; p.addRoundedRectangle(r, radius);
    const float a = juce::jlimit(0.0f, 1.0f, amount);
    juce::DropShadow(c.withAlpha(0.85f * a), juce::roundToInt(26 * (0.6f + 0.4f * a)), {}).drawForPath(g, p);
    juce::DropShadow(c.withAlpha(0.55f * a), 8, {}).drawForPath(g, p);
}

void drawPlate(juce::Graphics& g, juce::Rectangle<float> r, float radius, float shadow, juce::Colour top, juce::Colour bottom) {
    if (shadow > 0) drawShadow(g, r, radius, shadow);
    g.setGradientFill(juce::ColourGradient(top, r.getX(), r.getY(), bottom, r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle(r, radius);
    drawBrushed(g, r, radius, 0.8f);
    drawFlake(g, r, radius, 0.45f);
    // machined edge: a light bevel on top, a darker one underneath
    g.setColour(hairline); g.drawRoundedRectangle(r.reduced(0.5f), radius, 1.0f);
    juce::Path hi; hi.addRoundedRectangle(r.reduced(1.5f), juce::jmax(0.0f, radius - 1.0f));
    g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.13f), r.getX(), r.getY(), juce::Colours::white.withAlpha(0.0f), r.getX(), r.getY() + juce::jmin(18.0f, r.getHeight() * 0.5f), false));
    g.strokePath(hi, juce::PathStrokeType(1.0f));
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff10141c).withAlpha(0.0f), r.getX(), r.getBottom() - juce::jmin(14.0f, r.getHeight() * 0.4f), juce::Colours::black.withAlpha(0.45f), r.getX(), r.getBottom(), false));
    g.strokePath(hi, juce::PathStrokeType(1.0f));
}

void drawScrew(juce::Graphics& g, juce::Point<float> c, float rad, float angle) {
    const auto b = juce::Rectangle<float>(c.x - rad, c.y - rad, rad * 2, rad * 2);
    g.setColour(juce::Colours::white.withAlpha(0.08f)); g.fillEllipse(b.translated(0, 0.8f));   // the lip of the counterbore
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff050506), c.x, b.getY(), juce::Colour(0xff2a2c30), c.x, b.getBottom(), false));
    g.fillEllipse(b);
    const auto h = b.reduced(rad * 0.18f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff5a5c62), h.getX(), h.getY(), juce::Colour(0xff1d1e22), h.getRight(), h.getBottom(), false));
    g.fillEllipse(h);
    const float dx = std::cos(angle) * rad * 0.62f, dy = std::sin(angle) * rad * 0.62f;
    g.setColour(juce::Colours::black.withAlpha(0.85f)); g.drawLine(c.x - dx, c.y - dy, c.x + dx, c.y + dy, juce::jmax(1.0f, rad * 0.22f));
    g.setColour(juce::Colours::white.withAlpha(0.14f)); g.drawLine(c.x - dx, c.y - dy + 0.8f, c.x + dx, c.y + dy + 0.8f, 0.6f);
}

void drawModule(juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title, juce::Colour outline, const juce::String& code) {
    const float rad = 10.0f;
    drawPlate(g, r, rad);
    const bool tinted = !outline.isTransparent();
    if (title.isNotEmpty()) {
        auto t = r.withHeight((float)kModuleTitle).reduced(16, 0);
        if (tinted) {   // a short accent tick before the title
            g.setColour(outline); g.fillRoundedRectangle(t.getX(), t.getCentreY() - 1.0f, 8.0f, 2.0f, 1.0f);
            t.removeFromLeft(14);
        }
        // stamped lettering: a light line under dark text
        drawCaps(g, title, t.translated(0, 1.0f), juce::Justification::centredLeft, 10.5f, juce::Colours::black.withAlpha(0.8f));
        drawCaps(g, title, t, juce::Justification::centredLeft, 10.5f, dim);
    }
    if (code.isNotEmpty()) {
        g.setFont(mono(10.0f)); g.setColour(faint);
        g.drawText(code.toUpperCase(), r.withHeight((float)kModuleTitle).reduced(16, 0), juce::Justification::centredRight, false);
    }
}

void drawWell(juce::Graphics& g, juce::Rectangle<float> r, float radius) {
    // recessed into the metal: darker at the top where the lip shades it, a highlight along the bottom lip
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff020203), r.getX(), r.getY(), well, r.getX(), r.getY() + juce::jmin(40.0f, r.getHeight()), false));
    g.fillRoundedRectangle(r, radius);
    {   juce::Graphics::ScopedSaveState s(g);
        juce::Path p; p.addRoundedRectangle(r, radius); g.reduceClipRegion(p);
        g.setGradientFill(juce::ColourGradient(juce::Colours::black.withAlpha(0.6f), r.getX(), r.getY(), juce::Colours::black.withAlpha(0.0f), r.getX(), r.getY() + 5, false));
        g.fillRect(r.withHeight(6));
    }
    g.setColour(wellLine); g.drawRoundedRectangle(r.reduced(0.5f), radius, 1.0f);
    g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.0f), r.getX(), r.getBottom() - 6, juce::Colours::white.withAlpha(0.10f), r.getX(), r.getBottom(), false));
    g.drawRoundedRectangle(r.expanded(0.5f), radius + 0.5f, 1.0f);
}

void drawDot(juce::Graphics& g, juce::Point<float> c, float rad, bool on, juce::Colour a) {
    if (on) { g.setColour(a.withAlpha(0.18f)); g.fillEllipse(c.x - rad * 2.2f, c.y - rad * 2.2f, rad * 4.4f, rad * 4.4f); }
    g.setColour(on ? a : track); g.fillEllipse(c.x - rad, c.y - rad, rad * 2, rad * 2);
}

void drawWordmark(juce::Graphics& g, juce::Rectangle<float> r, const juce::String& name, const juce::String& subtitle, juce::Colour a) {
    // accent mark: a small lit status lamp set into the plate
    const float m = 10.0f;
    const juce::Rectangle<float> lamp(r.getX(), r.getCentreY() - m / 2, m, m);
    g.setColour(a.withAlpha(0.18f)); g.fillRoundedRectangle(lamp.expanded(3), 4.5f);
    g.setGradientFill(juce::ColourGradient(a.brighter(0.35f), lamp.getX(), lamp.getY(), a.darker(0.25f), lamp.getX(), lamp.getBottom(), false));
    g.fillRoundedRectangle(lamp, 2.5f);
    g.setColour(juce::Colours::white.withAlpha(0.45f)); g.fillRoundedRectangle(lamp.reduced(2.5f).withHeight(2.0f), 1.0f);
    auto t = r.withTrimmedLeft(m + 12);
    g.setFont(caps(11.0f, medium, 0.22f)); g.setColour(dim);
    const float lgnW = juce::GlyphArrangement::getStringWidth(caps(11.0f, medium, 0.22f), "LGN") + 10;
    g.drawText("LGN", t.withWidth(lgnW), juce::Justification::centredLeft, false);
    t.removeFromLeft(lgnW);
    const juce::Font nf = caps(22.0f, bold, 0.10f);
    g.setFont(nf); g.setColour(ink);
    const float nw = juce::GlyphArrangement::getStringWidth(nf, name.toUpperCase()) + 18;
    g.drawText(name.toUpperCase(), t.withWidth(nw), juce::Justification::centredLeft, false);
    t.removeFromLeft(nw);
    if (subtitle.isNotEmpty()) {
        g.setColour(hairline); g.fillRect(t.getX(), t.getCentreY() - 8, 1.0f, 16.0f);
        g.setFont(mono(11.0f)); g.setColour(dim);
        g.drawText(subtitle.toUpperCase(), t.withTrimmedLeft(14), juce::Justification::centredLeft, true);
    }
}

// ---------------------------------------------------------------- look and feel
Look::Look(juce::Colour a) : accent(a) {
    setColour(juce::ResizableWindow::backgroundColourId, hull);
    setColour(juce::Label::textColourId, ink);
    setColour(juce::TextEditor::backgroundColourId, well);
    setColour(juce::TextEditor::outlineColourId, wellLine);
    setColour(juce::TextEditor::focusedOutlineColourId, a);
    setColour(juce::TextEditor::textColourId, ink);
    setColour(juce::TextEditor::highlightColourId, a.withAlpha(0.22f));
    setColour(juce::TextEditor::highlightedTextColourId, ink);
    setColour(juce::CaretComponent::caretColourId, a);
    setColour(juce::ComboBox::backgroundColourId, well);
    setColour(juce::ComboBox::outlineColourId, wellLine);
    setColour(juce::ComboBox::textColourId, ink);
    setColour(juce::ComboBox::arrowColourId, dim);
    setColour(juce::PopupMenu::backgroundColourId, module);
    setColour(juce::PopupMenu::textColourId, ink);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, well);
    setColour(juce::PopupMenu::highlightedTextColourId, ink);
    setColour(juce::PopupMenu::headerTextColourId, dim);
    setColour(juce::ListBox::backgroundColourId, module);
    setColour(juce::ListBox::outlineColourId, juce::Colours::transparentBlack);
    setColour(juce::TextButton::buttonColourId, module);
    setColour(juce::TextButton::buttonOnColourId, graphite);
    setColour(juce::TextButton::textColourOffId, ink);
    setColour(juce::TextButton::textColourOnId, ink);
    setColour(juce::ScrollBar::thumbColourId, faint);
    setColour(juce::Slider::textBoxTextColourId, ink);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxHighlightColourId, a.withAlpha(0.22f));
    setColour(juce::ToggleButton::textColourId, ink);
    setColour(juce::ToggleButton::tickColourId, a);
    setColour(juce::TooltipWindow::backgroundColourId, graphite);
    setColour(juce::TooltipWindow::textColourId, ink);
    setColour(juce::TooltipWindow::outlineColourId, graphite);
}

juce::Typeface::Ptr Look::getTypefaceForFont(const juce::Font& f) {
    const auto name = f.getTypefaceName();
    if (name.isEmpty() || name == juce::Font::getDefaultSansSerifFontName()) return typeface(f.isBold() ? bold : medium);
    if (name == juce::Font::getDefaultMonospacedFontName()) return typeface(monoRegular);
    return LookAndFeel_V4::getTypefaceForFont(f);
}

// Machined aluminium cap: soft shadow, a bevelled chamfer, a spun-metal face and an engraved pointer,
// sitting in a groove whose lit part is the accent colour.
void Look::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) {
    const auto r = juce::Rectangle<float>((float)x, (float)y, (float)w, (float)h).reduced(3);
    const float R = juce::jmin(r.getWidth(), r.getHeight()) / 2, cx = r.getCentreX(), cy = r.getCentreY();
    const bool bipolar = (bool)s.getProperties().getWithDefault("bipolar", s.getMinimum() < 0 && s.getMaximum() > 0);
    const bool enabled = s.isEnabled();
    const float ang = a0 + pos * (a1 - a0), zero = bipolar ? (a0 + a1) / 2 : a0;
    const juce::Colour ac = s.getProperties().contains("accent") ? juce::Colour((juce::uint32)(juce::int64)s.getProperties()["accent"])
                          : s.isColourSpecified(juce::Slider::rotarySliderFillColourId) ? s.findColour(juce::Slider::rotarySliderFillColourId) : accent;
    const float stroke = R > 34 ? 3.0f : 2.5f, ringR = R - stroke / 2;
    // groove
    juce::Path trackArc; trackArc.addCentredArc(cx, cy, ringR, ringR, 0, a0, a1, true);
    g.setColour(track); g.strokePath(trackArc, juce::PathStrokeType(stroke + 1.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(juce::Colours::black.withAlpha(0.5f)); g.strokePath(trackArc, juce::PathStrokeType(stroke * 0.45f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), juce::AffineTransform::translation(0, -0.4f));
    if (enabled && std::abs(ang - zero) > 0.001f) {
        juce::Path v; v.addCentredArc(cx, cy, ringR, ringR, 0, juce::jmin(zero, ang), juce::jmax(zero, ang), true);
        g.setColour(ac); g.strokePath(v, juce::PathStrokeType(stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    // cap
    const float kr = R - stroke - juce::jmax(4.0f, R * 0.14f);
    const juce::Rectangle<float> body(cx - kr, cy - kr, kr * 2, kr * 2);
    {   const float off = juce::jmax(2.5f, kr * 0.12f);   // hard offset shadow
        g.setColour(shadowInk.withAlpha(0.85f)); g.fillEllipse(body.translated(off, off)); }
    // chamfer: bright where it faces the light, dark underneath
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff6a6862), cx, cy - kr, juce::Colour(0xff0e0e10), cx, cy + kr, false));
    g.fillEllipse(body);
    // spun face: a slightly darker disc with concentric machining rings and a soft specular patch
    const auto face = body.reduced(juce::jmax(1.6f, kr * 0.09f));
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff35352f), cx, face.getY(), juce::Colour(0xff17171a), cx, face.getBottom(), false));
    g.fillEllipse(face);
    drawFlake(g, face, face.getWidth() / 2, 0.5f);
    const float fr = face.getWidth() / 2;
    for (int k = 1; k <= 6; k++) {
        const float rr = fr * k / 7.0f;
        g.setColour(k % 2 ? juce::Colours::white.withAlpha(0.035f) : juce::Colours::black.withAlpha(0.18f));
        g.drawEllipse(cx - rr, cy - rr, rr * 2, rr * 2, 0.7f);
    }
    {   juce::ColourGradient spec(juce::Colours::white.withAlpha(0.16f), cx - fr * 0.35f, cy - fr * 0.45f, juce::Colours::white.withAlpha(0.0f), cx - fr * 0.35f + fr * 0.9f, cy - fr * 0.45f + fr * 0.9f, true);
        g.setGradientFill(spec); g.fillEllipse(face); }
    g.setColour(s.isMouseOverOrDragging() && enabled ? hairlineHi : juce::Colours::black); g.drawEllipse(body.reduced(0.5f), 1.0f);
    // engraved pointer: dark cut with a light lower lip
    const float p0 = kr * 0.28f, p1 = kr * 0.80f, pw = R > 34 ? 2.2f : 1.8f;
    const float sx = std::sin(ang), sy = -std::cos(ang);
    g.setColour(juce::Colours::black.withAlpha(enabled ? 0.7f : 0.3f));
    g.drawLine(cx + p0 * sx, cy + p0 * sy + 0.9f, cx + p1 * sx, cy + p1 * sy + 0.9f, pw * 0.9f);
    g.setColour(enabled ? ink : faint);
    g.drawLine(cx + p0 * sx, cy + p0 * sy, cx + p1 * sx, cy + p1 * sy, pw);
}

void Look::drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle style, juce::Slider& s) {
    const bool vert = style == juce::Slider::LinearVertical || style == juce::Slider::LinearBarVertical;
    const float t = 5.0f;
    juce::Rectangle<float> tr = vert ? juce::Rectangle<float>(x + w * 0.5f - t / 2, (float)y + 7, t, (float)h - 14)
                                     : juce::Rectangle<float>((float)x + 7, y + h * 0.5f - t / 2, (float)w - 14, t);
    drawWell(g, tr, t / 2);
    const bool bipolar = s.getMinimum() < 0 && s.getMaximum() > 0;
    if (s.isEnabled()) {
        g.setColour(accent);
        if (vert) {
            const float z = bipolar ? tr.getCentreY() : tr.getBottom();
            g.fillRoundedRectangle(tr.getX() + 0.5f, juce::jmin(z, pos), t - 1, std::abs(z - pos), t / 2);
        } else {
            const float z = bipolar ? tr.getCentreX() : tr.getX();
            g.fillRoundedRectangle(juce::jmin(z, pos), tr.getY() + 0.5f, std::abs(pos - z), t - 1, t / 2);
        }
    }
    const float tw = 16.0f;
    const auto th = vert ? juce::Rectangle<float>(tr.getCentreX() - tw / 2, pos - tw / 2, tw, tw) : juce::Rectangle<float>(pos - tw / 2, tr.getCentreY() - tw / 2, tw, tw);
    g.setColour(shadowInk.withAlpha(0.85f)); g.fillEllipse(th.translated(2.5f, 2.5f));
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff6a6862), th.getCentreX(), th.getY(), juce::Colour(0xff0e0e10), th.getCentreX(), th.getBottom(), false));
    g.fillEllipse(th);
    const auto f = th.reduced(1.8f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff35352f), f.getCentreX(), f.getY(), juce::Colour(0xff17171a), f.getCentreX(), f.getBottom(), false));
    g.fillEllipse(f);
    g.setColour(s.isMouseOverOrDragging() ? hairlineHi : hairline); g.drawEllipse(th.reduced(0.5f), 1.0f);
    g.setColour(s.isEnabled() ? accent : faint); g.fillEllipse(th.reduced(5.5f));
}

juce::Label* Look::createSliderTextBox(juce::Slider& s) {
    auto* l = LookAndFeel_V4::createSliderTextBox(s);
    l->setFont(mono(12.0f)); l->setColour(juce::Label::textColourId, ink);
    l->setColour(juce::Label::outlineColourId, juce::Colours::transparentBlack);
    l->setColour(juce::Label::backgroundWhenEditingColourId, well);
    l->setColour(juce::Label::outlineWhenEditingColourId, accent);
    return l;
}

void Look::drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) {
    auto r = b.getLocalBounds().toFloat().reduced(1.0f);
    const float rad = juce::jmin(7.0f, r.getHeight() / 2);
    const bool on = b.getToggleState(), led = (bool)b.getProperties().getWithDefault("led", false);
    const bool accentTone = b.getProperties().getWithDefault("tone", "").toString() == "accent";
    if (led) {
        if (on) {
            // dark anodised key, pressed into the groove
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xff45474e), r.getX(), r.getY(), juce::Colour(0xff2c2e33), r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle(r, rad);
            drawBrushed(g, r, rad, 0.6f);
            drawFlake(g, r, rad, 0.5f);
            g.setColour(juce::Colours::white.withAlpha(0.12f)); g.drawRoundedRectangle(r.reduced(1.0f), rad, 1.0f);
            g.setColour(juce::Colours::black); g.drawRoundedRectangle(r.reduced(0.5f), rad, 1.0f);
            // narrow tabs carry the dot under the label; wide ones carry it on the left
            if (r.getWidth() < 72) drawDot(g, { r.getCentreX(), r.getBottom() - 6.0f }, 2.0f, true, accent);
            else drawDot(g, { r.getX() + 10.0f, r.getCentreY() }, 2.5f, true, accent);
        } else {
            if (over) { g.setColour(juce::Colours::white.withAlpha(0.06f)); g.fillRoundedRectangle(r, rad); }
        }
        return;
    }
    if (accentTone) {
        const auto base = down ? accent.darker(0.15f) : (over ? accent.brighter(0.08f) : accent);
        if (!down) drawShadow(g, r, rad, 0.6f);
        g.setGradientFill(juce::ColourGradient(base.brighter(0.18f), r.getX(), r.getY(), base.darker(0.12f), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle(r, rad);
        g.setColour(juce::Colours::white.withAlpha(0.25f)); g.drawRoundedRectangle(r.reduced(1.0f), rad, 1.0f);
        g.setColour(juce::Colours::black); g.drawRoundedRectangle(r.reduced(0.5f), rad, 1.0f);
        return;
    }
    if (down) {   // pressed: the key sinks into the panel
        drawWell(g, r, rad);
    } else {
        drawPlate(g, r, rad, 0.55f, over ? juce::Colour(0xff2c2e33) : juce::Colour(0xff25272b), over ? juce::Colour(0xff1f2125) : juce::Colour(0xff191a1e));
        if (over) { g.setColour(hairlineHi); g.drawRoundedRectangle(r.reduced(0.5f), rad, 1.0f); }
    }
    if (on) { drawGlow(g, r, rad, accent, 0.45f); g.setColour(accent.withAlpha(0.16f)); g.fillRoundedRectangle(r, rad); g.setColour(accent); g.drawRoundedRectangle(r.reduced(0.5f), rad, 1.2f); }
}

juce::Font Look::getTextButtonFont(juce::TextButton&, int h) { return caps(juce::jmin(12.5f, h * 0.42f), medium, 0.10f); }

void Look::drawButtonText(juce::Graphics& g, juce::TextButton& b, bool, bool) {
    const bool led = (bool)b.getProperties().getWithDefault("led", false), on = b.getToggleState();
    const bool accentTone = b.getProperties().getWithDefault("tone", "").toString() == "accent";
    auto r = b.getLocalBounds().reduced(6, 2);
    if (led && on) {
        if (b.getWidth() < 72) r = r.withTrimmedBottom(6);
        else r = r.withTrimmedLeft(14);
    }
    g.setFont(getTextButtonFont(b, b.getHeight()));
    juce::Colour c = led ? (on ? ink : dim) : (accentTone ? onAccent(accent) : ink);
    if (!b.isEnabled()) c = faint;
    g.setColour(c);
    g.drawFittedText(b.getButtonText().toUpperCase(), r, juce::Justification::centred, 1, 0.75f);
}

// A toggle: a recessed groove (accent when on) with a metal thumb.
void Look::drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool over, bool) {
    const float h = (float)b.getHeight(), th = juce::jmin(16.0f, h - 6), tw = th * 1.75f;
    const juce::Rectangle<float> tr(2, (h - th) / 2, tw, th);
    const bool on = b.getToggleState();
    drawWell(g, tr, th / 2);
    if (on) { drawGlow(g, tr, th / 2, accent, 0.4f); g.setGradientFill(juce::ColourGradient(accent.darker(0.1f), tr.getX(), tr.getY(), accent.brighter(0.1f), tr.getX(), tr.getBottom(), false)); g.fillRoundedRectangle(tr.reduced(0.5f), th / 2); }
    const float d = th - 3;
    const juce::Rectangle<float> knob(on ? tr.getRight() - d - 1.5f : tr.getX() + 1.5f, tr.getY() + 1.5f, d, d);
    g.setColour(shadowInk.withAlpha(0.8f)); g.fillEllipse(knob.translated(1.5f, 1.5f));
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff8a8880), knob.getCentreX(), knob.getY(), juce::Colour(0xff2a2a2c), knob.getCentreX(), knob.getBottom(), false));
    g.fillEllipse(knob);
    g.setColour(over ? hairlineHi : hairline); g.drawEllipse(knob.reduced(0.4f), 0.8f);
    g.setFont(caps(11.5f, medium, 0.08f));
    g.setColour(b.isEnabled() ? ink : faint);
    g.drawFittedText(b.getButtonText().toUpperCase(), b.getLocalBounds().withTrimmedLeft((int)tw + 10), juce::Justification::centredLeft, 2, 0.8f);
}

void Look::drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) {
    const juce::Rectangle<float> r(0.5f, 0.5f, (float)w - 1, (float)h - 1);
    drawWell(g, r, juce::jmin(8.0f, r.getHeight() / 2));
    if (box.hasKeyboardFocus(true) || box.isMouseOver(true)) { g.setColour(hairlineHi); g.drawRoundedRectangle(r.reduced(0.5f), juce::jmin(8.0f, r.getHeight() / 2), 1.0f); }
    const float cx = r.getRight() - 14, cy = r.getCentreY();
    juce::Path chev; chev.startNewSubPath(cx - 4, cy - 2); chev.lineTo(cx, cy + 2); chev.lineTo(cx + 4, cy - 2);
    g.setColour(box.isEnabled() ? dim : faint); g.strokePath(chev, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
juce::Font Look::getComboBoxFont(juce::ComboBox&) { return juce::Font(sans(13.5f, medium)); }
void Look::positionComboBoxText(juce::ComboBox& box, juce::Label& l) { l.setBounds(8, 1, box.getWidth() - 30, box.getHeight() - 2); l.setFont(getComboBoxFont(box)); }
juce::Font Look::getPopupMenuFont() { return juce::Font(sans(14.0f, regular)); }
void Look::drawPopupMenuBackground(juce::Graphics& g, int w, int h) {
    g.setGradientFill(juce::ColourGradient(module, 0, 0, moduleLow, 0, (float)h, false)); g.fillAll();
    drawBrushed(g, { 0, 0, (float)w, (float)h }, 0, 0.6f);
    g.setColour(hairline); g.drawRect(0, 0, w, h, 1);
}
void Look::drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area, bool sep, bool active, bool hi, bool ticked, bool sub,
                             const juce::String& text, const juce::String& shortcut, const juce::Drawable*, const juce::Colour*) {
    if (sep) { g.setColour(hairline); g.fillRect(area.reduced(10, 0).withHeight(1).withY(area.getCentreY())); return; }
    auto r = area.reduced(4, 1);
    if (hi && active) { g.setColour(well); g.fillRoundedRectangle(r.toFloat(), 6); }
    if (ticked) drawDot(g, { (float)r.getX() + 10, (float)r.getCentreY() }, 3.0f, true, accent);
    g.setFont(getPopupMenuFont()); g.setColour(active ? ink : faint);
    g.drawFittedText(text, r.withTrimmedLeft(22).withTrimmedRight(18), juce::Justification::centredLeft, 1);
    if (shortcut.isNotEmpty()) { g.setFont(mono(11.0f)); g.setColour(dim); g.drawText(shortcut, r.withTrimmedRight(8), juce::Justification::centredRight); }
    if (sub) { const float cx = (float)r.getRight() - 10, cy = (float)r.getCentreY(); juce::Path p; p.startNewSubPath(cx - 2, cy - 4); p.lineTo(cx + 2, cy); p.lineTo(cx - 2, cy + 4); g.setColour(dim); g.strokePath(p, juce::PathStrokeType(1.4f)); }
}
void Look::fillTextEditorBackground(juce::Graphics& g, int w, int h, juce::TextEditor&) { drawWell(g, { 0.5f, 0.5f, (float)w - 1, (float)h - 1 }, juce::jmin(8.0f, h / 2.0f)); }
void Look::drawTextEditorOutline(juce::Graphics& g, int w, int h, juce::TextEditor& e) {
    if (e.hasKeyboardFocus(true)) { g.setColour(accent); g.drawRoundedRectangle(0.5f, 0.5f, (float)w - 1, (float)h - 1, juce::jmin(8.0f, h / 2.0f), 1.2f); }
}
void Look::drawLabel(juce::Graphics& g, juce::Label& l) {
    if (l.isBeingEdited()) return;
    const bool upper = (bool)l.getProperties().getWithDefault("caps", false);
    juce::Font f = getLabelFont(l);
    if (upper) f = f.withExtraKerningFactor(0.12f);
    g.setFont(f);
    g.setColour(l.findColour(juce::Label::textColourId).withMultipliedAlpha(l.isEnabled() ? 1.0f : 0.5f));
    g.drawFittedText(upper ? l.getText().toUpperCase() : l.getText(), l.getBorderSize().subtractedFrom(l.getLocalBounds()), l.getJustificationType(), 2, l.getMinimumHorizontalScale());
}
void Look::drawScrollbar(juce::Graphics& g, juce::ScrollBar&, int x, int y, int w, int h, bool vertical, int ts, int tsz, bool over, bool down) {
    const juce::Rectangle<float> trk((float)x + 2, (float)y + 2, (float)w - 4, (float)h - 4);
    const auto th = vertical ? juce::Rectangle<float>(trk.getX(), (float)ts, trk.getWidth(), (float)tsz) : juce::Rectangle<float>((float)ts, trk.getY(), (float)tsz, trk.getHeight());
    g.setColour(over || down ? dim : faint.withAlpha(0.8f)); g.fillRoundedRectangle(th.reduced(0.5f), 2.5f);
}
void Look::drawTooltip(juce::Graphics& g, const juce::String& text, int w, int h) {
    g.setColour(graphite); g.fillRoundedRectangle(0, 0, (float)w, (float)h, 6);
    g.setColour(hairlineHi); g.drawRoundedRectangle(0.5f, 0.5f, (float)w - 1, (float)h - 1, 6, 1.0f);
    g.setFont(sans(12.5f, regular)); g.setColour(ink);
    g.drawFittedText(text, juce::Rectangle<int>(w, h).reduced(10, 4), juce::Justification::centredLeft, 4);
}
juce::Rectangle<int> Look::getTooltipBounds(const juce::String& tip, juce::Point<int> p, juce::Rectangle<int> parent) {
    const int w = juce::jmin(320, juce::roundToInt(juce::GlyphArrangement::getStringWidth(juce::Font(sans(12.5f, regular)), tip)) + 22), h = w >= 320 ? 46 : 26;
    return juce::Rectangle<int>(p.x > parent.getCentreX() ? p.x - (w + 12) : p.x + 24, p.y > parent.getCentreY() ? p.y - (h + 6) : p.y + 6, w, h).constrainedWithin(parent);
}
void Look::drawCornerResizer(juce::Graphics& g, int w, int h, bool over, bool drag) {
    g.setColour(over || drag ? dim : faint);
    for (int i = 0; i < 3; i++) { const float o = 4.0f + i * 4.0f; g.drawLine((float)w - o, (float)h - 2, (float)w - 2, (float)h - o, 1.2f); }
}
} // namespace station
