#pragma once
// Visual language of tmbr, after Dieter Rams / Braun: as little design as
// possible. Flat colours only – no gradients, shadows, gloss or textures.
// Every colour and spacing value is a named constant so the design stays
// consistent and can be reviewed in one place.

#include <juce_gui_basics/juce_gui_basics.h>

namespace tmbr::ui
{

namespace colour
{
// Warm off-white, like the housing of a Braun T3 / ET66.
inline const juce::Colour background { 0xfff2f0eb };
// Knob faces and the ring band in the display: one step darker than the housing.
inline const juce::Colour face { 0xffe6e3dc };
// Anthracite for text, indicators and the main curve.
inline const juce::Colour ink { 0xff2b2b2b };
// Mid grey for secondary information (values, build info, input curve).
inline const juce::Colour midGrey { 0xff8c8a85 };
// Hairlines, scales and separators.
inline const juce::Colour hairline { 0xffd6d3cc };
// The ONE accent colour (Braun orange): "on" indicator and the ring seam.
inline const juce::Colour accent { 0xffe8590c };
} // namespace colour

namespace metric
{
// 8 px base grid: every margin and gap is a multiple of this.
inline constexpr int grid = 8;
inline constexpr int margin = 4 * grid; // generous outer white space
} // namespace metric

class TmbrLookAndFeel : public juce::LookAndFeel_V4
{
public:
    TmbrLookAndFeel();

    // Small capitals with wide tracking: the label style of Braun devices.
    static juce::Font labelFont (float height);
    // Regular text / wordmark.
    static juce::Font textFont (float height, bool bold = false);

    // Round knob: fine scale (lines only), flat face, one indicator line.
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float startAngle, float endAngle,
                           juce::Slider&) override;

    // Text buttons: small capitals; selected = ink + underline, otherwise grey.
    // Text buttons are pure typography: no fill, no outline (Rams: no decoration).
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override {}
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;

    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return labelFont (11.0f); }
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getPopupMenuFont() override { return textFont (13.0f); }
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
};

// Rotary knob with Braun behaviour: vertical drag, double-click = reset,
// arrow keys = 1 % steps (Shift = 0.1 %), value shown below the label.
class Knob : public juce::Slider
{
public:
    Knob();
    bool keyPressed (const juce::KeyPress&) override;
    bool bipolar = false; // ROTATE: centre tick marks the neutral position
};

} // namespace tmbr::ui
