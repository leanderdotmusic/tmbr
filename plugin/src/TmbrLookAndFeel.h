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
// Anthracite for text and scale lines; softer than pure black on off-white.
inline const juce::Colour ink { 0xff2b2b2b };
// Mid grey for secondary information (build info, inactive states).
inline const juce::Colour midGrey { 0xff8c8a85 };
// Hairlines and separators.
inline const juce::Colour hairline { 0xffd6d3cc };
// The ONE accent colour (Braun orange). Used only for the single most
// important state indicator, never for decoration.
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
};

} // namespace tmbr::ui
