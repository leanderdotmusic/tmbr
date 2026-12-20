#include "TmbrLookAndFeel.h"

namespace tmbr::ui
{

namespace
{
// Tracking for small-caps labels. 0.12 em spacing keeps tiny uppercase text
// readable without looking spaced-out.
constexpr float kLabelTracking = 0.12f;
} // namespace

TmbrLookAndFeel::TmbrLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, colour::background);
    setColour (juce::Label::textColourId, colour::ink);
    setColour (juce::TooltipWindow::backgroundColourId, colour::ink);
    setColour (juce::TooltipWindow::textColourId, colour::background);
    setColour (juce::TooltipWindow::outlineColourId, juce::Colours::transparentBlack);
}

// Phase 1 uses the platform sans-serif (San Francisco on macOS). An embedded
// grotesk (Inter, SIL OFL) follows with the final UI in Phase 3.
juce::Font TmbrLookAndFeel::labelFont (float height)
{
    return juce::Font (juce::FontOptions {}.withHeight (height).withKerningFactor (kLabelTracking));
}

juce::Font TmbrLookAndFeel::textFont (float height, bool bold)
{
    return juce::Font (juce::FontOptions {}.withHeight (height).withStyle (bold ? "Bold" : "Regular"));
}

} // namespace tmbr::ui
