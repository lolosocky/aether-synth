// Station: the visual language shared by Aether and the LGN mixing suite.
// White modules on a pale hull, hairline edges, soft shadows, one accent colour per product.
// Everything draws through these helpers and station::Look so every LGN plugin reads as one family.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace station {

// ---------------------------------------------------------------- palette
const juce::Colour hull{ 0xffd3d7dc },     // window background: brushed aluminium
    module{ 0xffeceef1 },                   // raised satin-metal panels (top of their gradient)
    moduleLow{ 0xffdee1e5 },                // bottom of a panel's gradient
    hairline{ 0xffc1c6cd },                 // panel and control edges
    hairlineHi{ 0xffa6adb6 },               // hovered edges
    well{ 0xffe3e6ea },                     // recessed areas: displays, inputs, tracks
    wellLine{ 0xffc6cbd2 },
    track{ 0xffc4c9d0 },                    // unlit arcs and slider grooves
    ink{ 0xff15181d },                      // primary text
    dim{ 0xff626a75 },                      // secondary text
    faint{ 0xff98a0aa },                    // tertiary text, grid lines
    graphite{ 0xff2a2e35 };                 // meters, black keys, dark anodised keys

// One accent per product.
namespace accents {
const juce::Colour aether{ 0xffff5b1a },    // mission orange
    eq{ 0xff00a3c4 },                       // cyan
    comp{ 0xffe6a000 },                     // amber
    deess{ 0xffef3b8c },                    // pink
    saturate{ 0xffe5352e },                 // red
    verb{ 0xff2d66f5 },                     // blue
    delay{ 0xff1fae55 },                    // green
    limit{ 0xff7b55f5 },                    // violet
    gravity{ 0xff121417 },                  // void
    duck{ 0xff0fb5a5 };                     // teal
}

// ---------------------------------------------------------------- type
enum Face { regular = 0, medium = 1, bold = 2, monoRegular = 3, monoMedium = 4 };
const juce::Typeface::Ptr& typeface(Face);
// Orbitron is a wide face: sizes are scaled so text keeps roughly the width the layouts were drawn for.
constexpr float kSansScale = 0.84f;
inline juce::FontOptions sans(float h, Face f = medium) { return juce::FontOptions(typeface(f)).withHeight(h * kSansScale); }
inline juce::FontOptions mono(float h, bool medium = false) { return juce::FontOptions(typeface(medium ? monoMedium : monoRegular)).withHeight(h); }
// Small uppercase labels with open tracking, the signature of the look.
juce::Font caps(float h, Face f = medium, float tracking = 0.14f);

// ---------------------------------------------------------------- drawing
// A white panel. Title is printed small and spaced at the top left, code (e.g. "M-01") faintly at the top right.
// With an outline colour, the panel edge is drawn in that colour instead of a grey hairline.
void drawModule(juce::Graphics&, juce::Rectangle<float>, const juce::String& title = {}, juce::Colour outline = {}, const juce::String& code = {});
// Height a module's title row takes, so content can start below it.
constexpr int kModuleTitle = 30;
// Recessed area: displays, pads, inputs.
void drawWell(juce::Graphics&, juce::Rectangle<float>, float radius = 8.0f);
// Status light: a small dot, lit in the accent colour with a soft halo.
void drawDot(juce::Graphics&, juce::Point<float> centre, float radius, bool on, juce::Colour accent);
// Product wordmark: "LGN" small, name large, optional subtitle, accent mark.
void drawWordmark(juce::Graphics&, juce::Rectangle<float>, const juce::String& name, const juce::String& subtitle, juce::Colour accent);
// Uppercase spaced text.
void drawCaps(juce::Graphics&, const juce::String&, juce::Rectangle<float>, juce::Justification, float size, juce::Colour, Face f = medium);
// Soft drop shadow under a rounded rectangle.
void drawShadow(juce::Graphics&, juce::Rectangle<float>, float radius, float strength = 1.0f);
// A raised satin-metal plate: soft shadow, vertical light falloff, fine brushed grain, a highlight along the
// top edge and a machined edge. For pads, tiles and anything that should read as a solid part.
void drawPlate(juce::Graphics&, juce::Rectangle<float>, float radius, float shadow = 1.0f, juce::Colour top = module, juce::Colour bottom = moduleLow);
// The brushed grain on its own (horizontal streaks), clipped to a rounded rectangle.
void drawBrushed(juce::Graphics&, juce::Rectangle<float>, float radius, float amount = 1.0f);
// A soft glow of colour c around a rounded rectangle (amount 0..1), for things that are lit right now.
void drawGlow(juce::Graphics&, juce::Rectangle<float>, float radius, juce::Colour c, float amount);
// A small recessed screw head.
void drawScrew(juce::Graphics&, juce::Point<float> centre, float radius, float angle = 0.6f);

// ---------------------------------------------------------------- look and feel
class Look : public juce::LookAndFeel_V4 {
public:
    explicit Look(juce::Colour accent);
    juce::Colour accent;

    juce::Typeface::Ptr getTypefaceForFont(const juce::Font&) override;
    void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawLinearSlider(juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos, juce::Slider::SliderStyle, juce::Slider&) override;
    juce::Label* createSliderTextBox(juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    juce::Font getTextButtonFont(juce::TextButton&, int h) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool over, bool down) override;
    void drawComboBox(juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override;
    void positionComboBoxText(juce::ComboBox&, juce::Label&) override;
    juce::Font getPopupMenuFont() override;
    void drawPopupMenuBackground(juce::Graphics&, int w, int h) override;
    void drawPopupMenuItem(juce::Graphics&, const juce::Rectangle<int>& area, bool isSeparator, bool isActive, bool isHighlighted, bool isTicked, bool hasSubMenu,
                           const juce::String& text, const juce::String& shortcutKeyText, const juce::Drawable* icon, const juce::Colour* textColour) override;
    void fillTextEditorBackground(juce::Graphics&, int w, int h, juce::TextEditor&) override;
    void drawTextEditorOutline(juce::Graphics&, int w, int h, juce::TextEditor&) override;
    void drawLabel(juce::Graphics&, juce::Label&) override;
    void drawScrollbar(juce::Graphics&, juce::ScrollBar&, int x, int y, int w, int h, bool vertical, int thumbStart, int thumbSize, bool over, bool down) override;
    int getDefaultScrollbarWidth() override { return 8; }
    void drawTooltip(juce::Graphics&, const juce::String& text, int w, int h) override;
    juce::Rectangle<int> getTooltipBounds(const juce::String& tipText, juce::Point<int> screenPos, juce::Rectangle<int> parentArea) override;
    void drawCornerResizer(juce::Graphics&, int w, int h, bool isMouseOver, bool isMouseDragging) override;
};

// Button properties understood by Look (set with button.getProperties().set(...)):
//   "led"  true: a tab / mode button. On = graphite pill with white text and an accent dot.
//   "tone" "accent": an action button drawn with the accent colour.
}
