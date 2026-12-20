#include "TmbrLookAndFeel.h"

namespace tmbr::ui
{

namespace
{
// Tracking for small-caps labels. 0.12 em spacing keeps tiny uppercase text
// readable without looking spaced-out.
constexpr float kLabelTracking = 0.12f;

// Knob scale: 11 ticks (0, 10, ... 100 %) like a Braun dial.
constexpr int kScaleTicks = 11;
constexpr float kTickInner = 1.08f; // tick start, x knob radius
constexpr float kTickOuter = 1.22f; // tick end
constexpr float kTickOuterLong = 1.32f; // centre / end ticks
constexpr float kIndicatorInner = 0.30f;
constexpr float kIndicatorOuter = 0.86f;
constexpr float kIndicatorWidth = 2.0f;
constexpr float kHairline = 1.0f;
} // namespace

TmbrLookAndFeel::TmbrLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, colour::background);
    setColour (juce::Label::textColourId, colour::ink);
    setColour (juce::TooltipWindow::backgroundColourId, colour::ink);
    setColour (juce::TooltipWindow::textColourId, colour::background);
    setColour (juce::TooltipWindow::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::ComboBox::textColourId, colour::ink);
    setColour (juce::ComboBox::backgroundColourId, colour::background);
    setColour (juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::PopupMenu::backgroundColourId, colour::background);
    setColour (juce::PopupMenu::textColourId, colour::ink);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, colour::face);
    setColour (juce::PopupMenu::highlightedTextColourId, colour::ink);
    setColour (juce::TextButton::textColourOffId, colour::midGrey);
    setColour (juce::TextButton::textColourOnId, colour::ink);
}

// Phase 2 uses the platform sans-serif (San Francisco on macOS). An embedded
// grotesk (Inter, SIL OFL) follows with the final UI in Phase 3.
juce::Font TmbrLookAndFeel::labelFont (float height)
{
    return juce::Font (juce::FontOptions {}.withHeight (height).withKerningFactor (kLabelTracking));
}

juce::Font TmbrLookAndFeel::textFont (float height, bool bold)
{
    return juce::Font (juce::FontOptions {}.withHeight (height).withStyle (bold ? "Bold" : "Regular"));
}

void TmbrLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float startAngle,
                                        float endAngle, juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat();
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f / kTickOuterLong;
    const auto centre = bounds.getCentre();
    const bool bipolar = dynamic_cast<Knob*> (&slider) != nullptr && static_cast<Knob&> (slider).bipolar;

    // Scale: hairline ticks; the ends (and the centre of bipolar knobs) longer.
    g.setColour (colour::midGrey);
    for (int i = 0; i < kScaleTicks; ++i)
    {
        const float a = startAngle + (endAngle - startAngle) * static_cast<float> (i) / static_cast<float> (kScaleTicks - 1);
        const bool isLong = i == 0 || i == kScaleTicks - 1 || (bipolar && i == kScaleTicks / 2);
        const float r0 = radius * kTickInner, r1 = radius * (isLong ? kTickOuterLong : kTickOuter);
        const juce::Point<float> dir (std::sin (a), -std::cos (a));
        g.drawLine ({ centre + dir * r0, centre + dir * r1 }, kHairline);
    }

    // Face: flat disc with a hairline edge.
    const auto face = juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (centre);
    g.setColour (colour::face);
    g.fillEllipse (face);
    g.setColour (colour::hairline);
    g.drawEllipse (face, kHairline);

    // Indicator.
    const float a = startAngle + (endAngle - startAngle) * pos;
    const juce::Point<float> dir (std::sin (a), -std::cos (a));
    g.setColour (slider.isEnabled() ? colour::ink : colour::midGrey);
    juce::Path p;
    p.startNewSubPath (centre + dir * (radius * kIndicatorInner));
    p.lineTo (centre + dir * (radius * kIndicatorOuter));
    g.strokePath (p, juce::PathStrokeType (kIndicatorWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (slider.hasKeyboardFocus (false))
    {
        g.setColour (colour::ink);
        g.drawEllipse (face.expanded (radius * (kTickOuterLong - 1.0f) + 3.0f), kHairline);
    }
}

void TmbrLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool highlighted, bool)
{
    const bool on = b.getToggleState();
    g.setFont (labelFont (11.0f));
    g.setColour (on || highlighted ? colour::ink : colour::midGrey);
    const auto r = b.getLocalBounds();
    g.drawText (b.getButtonText(), r, juce::Justification::centred, false);
    if (on && b.getClickingTogglesState())
    {
        const int tw = juce::GlyphArrangement::getStringWidthInt (labelFont (11.0f), b.getButtonText());
        g.fillRect (juce::Rectangle<int> (tw, 1).withCentre ({ r.getCentreX(), r.getBottom() - 3 }));
    }
    if (b.hasKeyboardFocus (false))
    {
        g.setColour (colour::hairline);
        g.drawRect (r, 1);
    }
}

void TmbrLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    // Hairline underline and a small chevron: nothing else.
    g.setColour (colour::hairline);
    g.fillRect (0, h - 1, w, 1);
    const float cx = static_cast<float> (w) - 8.0f, cy = static_cast<float> (h) * 0.5f;
    juce::Path chevron;
    chevron.startNewSubPath (cx - 4.0f, cy - 2.0f);
    chevron.lineTo (cx, cy + 2.0f);
    chevron.lineTo (cx + 4.0f, cy - 2.0f);
    g.setColour (colour::ink);
    g.strokePath (chevron, juce::PathStrokeType (1.2f));
    if (box.hasKeyboardFocus (true))
        g.fillRect (0, h - 1, w, 1);
}

void TmbrLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (0, 0, box.getWidth() - 18, box.getHeight());
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (juce::Justification::centredLeft);
}

void TmbrLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (colour::background);
    g.setColour (colour::hairline);
    g.drawRect (0, 0, w, h, 1);
}

Knob::Knob()
{
    setSliderStyle (juce::Slider::RotaryVerticalDrag);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    // 270 degrees of travel, gap at the bottom, like most Braun dials.
    setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    setWantsKeyboardFocus (true);
    setMouseDragSensitivity (220); // px for the full range: fine control without modifier keys
    setVelocityBasedMode (false);
}

bool Knob::keyPressed (const juce::KeyPress& key)
{
    const bool up = key.getKeyCode() == juce::KeyPress::upKey || key.getKeyCode() == juce::KeyPress::rightKey;
    const bool down = key.getKeyCode() == juce::KeyPress::downKey || key.getKeyCode() == juce::KeyPress::leftKey;
    if (! up && ! down)
        return juce::Slider::keyPressed (key);
    const double step = key.getModifiers().isShiftDown() ? 0.001 : 0.01; // of the normalised range
    const double norm = juce::jlimit (0.0, 1.0, valueToProportionOfLength (getValue()) + (up ? step : -step));
    setValue (proportionOfLengthToValue (norm), juce::sendNotificationSync);
    return true;
}

} // namespace tmbr::ui
