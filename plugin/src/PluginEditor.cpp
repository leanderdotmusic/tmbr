#include "PluginEditor.h"

#include "BuildInfo.h"

namespace
{
using namespace tmbr::ui;

// Fixed editor size. 560 x 340 logical px fits next to Ableton's device view
// on a 13" laptop and is rendered sharply on Retina (JUCE scales vector drawing).
constexpr int kWidth = 70 * metric::grid;  // 560
constexpr int kHeight = 42 * metric::grid; // 336

// Status refresh rate. 2 Hz is enough to follow a sample-rate change and
// costs nothing.
constexpr int kStatusRefreshHz = 2;

constexpr float kWordmarkHeight = 44.0f;
constexpr float kLabelHeight = 11.0f;
constexpr float kInfoHeight = 10.0f;
constexpr float kIndicatorDiameter = 8.0f;

// Middle dot separator. Built from UTF-8 explicitly: juce::String treats a
// plain const char* as ASCII.
const juce::String& sep()
{
    static const juce::String s = juce::String (juce::CharPointer_UTF8 ("  \xc2\xb7  "));
    return s;
}
} // namespace

TmbrAudioProcessorEditor::TmbrAudioProcessorEditor (TmbrAudioProcessor& p)
    : AudioProcessorEditor (&p), processor_ (p)
{
    setLookAndFeel (&lnf_);
    setSize (kWidth, kHeight);
    setResizable (false, false);
    timerCallback();
    startTimerHz (kStatusRefreshHz);
}

TmbrAudioProcessorEditor::~TmbrAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void TmbrAudioProcessorEditor::timerCallback()
{
    // Which plugin format is running (VST3 / AU / Standalone) – useful when
    // both VST3 and AU are installed and you want to know which one Live loaded.
    const auto format = juce::String (juce::AudioProcessor::getWrapperTypeDescription (processor_.wrapperType));
    const double sr = processor_.currentSampleRate();
    const auto rate = sr > 0.0 ? juce::String (sr / 1000.0, 1) + " kHz" : juce::String ("-- kHz");
    auto line = format + sep() + rate + sep() + "BLOCK " + juce::String (processor_.currentBlockSize())
              + sep() + "LATENCY " + juce::String (processor_.getLatencySamples());
    line = line.toUpperCase();
    if (line != statusLine_)
    {
        statusLine_ = line;
        repaint();
    }
}

void TmbrAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (colour::background);

    auto area = getLocalBounds().reduced (metric::margin);

    // --- Header: wordmark left, state indicator right ---
    auto header = area.removeFromTop (static_cast<int> (kWordmarkHeight) + metric::grid);
    g.setColour (colour::ink);
    g.setFont (TmbrLookAndFeel::textFont (kWordmarkHeight, true));
    g.drawText ("tmbr", header, juce::Justification::topLeft, false);

    // One orange dot = "the device is on and processing". The only accent on screen.
    auto indicatorRow = header.removeFromRight (20 * metric::grid).removeFromTop (2 * metric::grid);
    g.setFont (TmbrLookAndFeel::labelFont (kLabelHeight));
    g.setColour (colour::ink);
    g.drawText ("PASSTHROUGH", indicatorRow.withTrimmedRight (2 * metric::grid), juce::Justification::centredRight, false);
    const auto dot = juce::Rectangle<float> (kIndicatorDiameter, kIndicatorDiameter)
                         .withCentre ({ static_cast<float> (indicatorRow.getRight()) - kIndicatorDiameter * 0.5f,
                                        static_cast<float> (indicatorRow.getCentreY()) });
    g.setColour (colour::accent);
    g.fillEllipse (dot);

    // --- Body ---
    area.removeFromTop (2 * metric::grid);
    g.setColour (colour::hairline);
    g.fillRect (area.removeFromTop (1));
    area.removeFromTop (3 * metric::grid);

    g.setColour (colour::ink);
    g.setFont (TmbrLookAndFeel::labelFont (kLabelHeight));
    g.drawText ("TIMBRE SHIFTER", area.removeFromTop (2 * metric::grid), juce::Justification::left, false);
    area.removeFromTop (metric::grid);
    g.setColour (colour::midGrey);
    g.drawText ("PHASE 1" + sep() + "SIGNAL PASSES UNCHANGED" + sep() + "NO CONTROLS YET",
                area.removeFromTop (2 * metric::grid), juce::Justification::left, false);

    // --- Footer: build info, deliberately small and grey. Two rows so long
    // values never collide. Version/hash stay lower-case: they are identifiers
    // you may want to compare letter by letter with the release page.
    auto footer = area.removeFromBottom (5 * metric::grid);
    g.setColour (colour::hairline);
    g.fillRect (footer.removeFromTop (1));
    footer.removeFromTop (metric::grid + metric::grid / 2);

    g.setColour (colour::midGrey);
    g.setFont (TmbrLookAndFeel::labelFont (kInfoHeight));
    const auto build = juce::String ("v") + tmbr::build::kVersion + sep() + tmbr::build::kGitHash + sep()
                     + tmbr::build::kBuildTime;
    g.drawText (build, footer.removeFromTop (2 * metric::grid), juce::Justification::centredLeft, false);
    g.drawText (statusLine_, footer.removeFromTop (2 * metric::grid), juce::Justification::centredLeft, false);
}
