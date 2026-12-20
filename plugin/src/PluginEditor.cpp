#include "PluginEditor.h"

#include "BuildInfo.h"
#include "Parameters.h"

namespace
{
using namespace tmbr::ui;
using tmbr::core::ParamId;

// Two defined sizes (logical px): explain area closed / open. 8 px grid.
constexpr int kWidth = 90 * metric::grid;          // 720
constexpr int kHeightClosed = 57 * metric::grid;   // 456
constexpr int kHeightOpen = 68 * metric::grid;     // 544

constexpr int kHeaderHeight = 6 * metric::grid;
constexpr int kDisplayHeight = 18 * metric::grid;
constexpr int kKnobRowHeight = 16 * metric::grid;
constexpr int kFooterHeight = 3 * metric::grid;
constexpr int kExplainHeight = 11 * metric::grid;

constexpr float kWordmarkHeight = 40.0f;
constexpr float kLabelHeight = 11.0f;
constexpr float kValueHeight = 10.0f;
constexpr float kInfoHeight = 10.0f;
constexpr int kStatusRefreshHz = 10;
// Square box each knob is drawn in (scale included).
constexpr int kKnobBoxSize = 10 * metric::grid; // 80
// How long the limiter indicator stays lit after the limiter acted (frames at 10 Hz).
constexpr int kLimiterHoldFrames = 4;

const juce::String& sep()
{
    // Built from UTF-8 explicitly: juce::String treats a plain const char* as ASCII.
    static const juce::String s = juce::String (juce::CharPointer_UTF8 ("  \xc2\xb7  "));
    return s;
}

// Tooltips are explanations, so they are in German like the docs.
juce::String tooltipFor (ParamId id)
{
    switch (id)
    {
        case ParamId::Rotate: return juce::String::fromUTF8 ("Dreht die Klangfarbe um den Frequenz-Ring. Was oben hinausläuft, kommt unten wieder herein. ±1 Umdrehung = Original.");
        case ParamId::Span: return juce::String::fromUTF8 ("Umfang des Rings in Oktaven. Klein = enger Ring, schnelles Umlaufen.");
        case ParamId::Fold: return juce::String::fromUTF8 ("Biegt die Frequenzachse. Über ~33 % faltet sie sich: Formanten erscheinen doppelt.");
        case ParamId::Drift: return juce::String::fromUTF8 ("Chaotische Eigenbewegung der Rotation (Lorenz-Attraktor).");
        case ParamId::Detail: return juce::String::fromUTF8 ("Feinheit der Hüllkurve. Groß = scharfe Formanten, aber mehr Vorechos; über der Periodendauer der Stimme wird es metallisch.");
        case ParamId::Low: return juce::String::fromUTF8 ("Unterste Frequenz des Rings. Der Ring reicht bis LOW × 2^SPAN.");
        case ParamId::Mix: return juce::String::fromUTF8 ("Trocken/Effekt. Der trockene Weg ist latenzkompensiert.");
        case ParamId::Count:
        default: return {};
    }
}

const char* const kTapTooltips[] = {
    "Normaler Ausgang",
    "Nur Effekt, ignoriert MIX",
    "Effekt minus Original: nur die Veränderung",
    "Eingangs-Hüllkurve auf Rauschen: was die Analyse sieht",
    "Gedrehte Hüllkurve auf Rauschen: die neue Klangfarbe allein",
    "Feinstruktur: Eingang ohne seine Hüllkurve",
};
} // namespace

//==============================================================================
KnobUnit::KnobUnit (juce::AudioProcessorValueTreeState& state, ParamId id, const juce::String& tooltip)
    : id_ (id), label_ (tmbr::core::spec (id).label)
{
    knob.bipolar = id == ParamId::Rotate;
    knob.setTooltip (tooltip);
    knob.setTitle (label_);
    addAndMakeVisible (knob);
    attachment_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, tmbr::core::spec (id).id, knob);
    // Double-click resets to the documented default.
    knob.setDoubleClickReturnValue (true, tmbr::core::spec (id).defaultValue);
    knob.onValueChange = [this] { repaint(); };
}

void KnobUnit::resized()
{
    knob.setBounds (getLocalBounds().removeFromTop (kKnobBoxSize).withSizeKeepingCentre (kKnobBoxSize, kKnobBoxSize));
}

void KnobUnit::paint (juce::Graphics& g)
{
    auto r = getLocalBounds();
    r.removeFromTop (kKnobBoxSize + 2);
    g.setColour (colour::ink);
    g.setFont (TmbrLookAndFeel::labelFont (kLabelHeight));
    g.drawText (label_, r.removeFromTop (16), juce::Justification::centred, false);
    g.setColour (colour::midGrey);
    g.setFont (TmbrLookAndFeel::labelFont (kValueHeight));
    g.drawText (tmbr::plugin::formatValue (id_, static_cast<float> (knob.getValue())).toUpperCase(), r.removeFromTop (14),
                juce::Justification::centred, false);
}

//==============================================================================
void PowerButton::paintButton (juce::Graphics& g, bool highlighted, bool)
{
    const auto r = getLocalBounds().toFloat();
    const auto dot = juce::Rectangle<float> (10.0f, 10.0f).withCentre ({ r.getRight() - 7.0f, r.getCentreY() });
    const bool on = getToggleState();
    g.setFont (TmbrLookAndFeel::labelFont (kLabelHeight));
    g.setColour (on || highlighted ? colour::ink : colour::midGrey);
    g.drawText (on ? "ON" : "BYPASS", r.withTrimmedRight (20.0f), juce::Justification::centredRight, false);
    if (on)
    {
        g.setColour (colour::accent);
        g.fillEllipse (dot);
    }
    else
    {
        g.setColour (colour::midGrey);
        g.drawEllipse (dot.reduced (0.5f), 1.0f);
    }
    if (hasKeyboardFocus (false))
    {
        g.setColour (colour::hairline);
        g.drawRect (r, 1.0f);
    }
}

//==============================================================================
TmbrAudioProcessorEditor::TmbrAudioProcessorEditor (TmbrAudioProcessor& p)
    : AudioProcessorEditor (&p), processor_ (p), display_ (p.display())
{
    setLookAndFeel (&lnf_);

    // Presets.
    refreshPresetBox();
    presetBox_.setTooltip ("Werks-Presets");
    presetBox_.onChange = [this] {
        const int idx = presetBox_.getSelectedItemIndex();
        if (idx >= 0 && idx != processor_.getCurrentProgram())
            processor_.setCurrentProgram (idx);
    };
    addAndMakeVisible (presetBox_);

    // Power = inverse of the bypass parameter.
    auto* bypassParam = processor_.state().getParameter (tmbr::plugin::kBypassId);
    bypassAttachment_ = std::make_unique<juce::ParameterAttachment> (
        *bypassParam, [this] (float v) { power_.setToggleState (v < 0.5f, juce::dontSendNotification); });
    power_.onClick = [this] { bypassAttachment_->setValueAsCompleteGesture (power_.getToggleState() ? 0.0f : 1.0f); };
    power_.setTooltip ("Effekt ein / Bypass (latenzkompensiert)");
    bypassAttachment_->sendInitialUpdate();
    addAndMakeVisible (power_);

    addAndMakeVisible (display_);

    for (int i = 0; i < static_cast<int> (ParamId::Count); ++i)
    {
        const auto id = static_cast<ParamId> (i);
        knobs_[static_cast<size_t> (i)] = std::make_unique<KnobUnit> (processor_.state(), id, tooltipFor (id));
        addAndMakeVisible (*knobs_[static_cast<size_t> (i)]);
    }

    // Explain area.
    explainToggle_.setTooltip ("Abhörpunkte, Limiter und Build-Info");
    explainToggle_.onClick = [this] { setExplainOpen (! explainOpen_); };
    addAndMakeVisible (explainToggle_);

    auto* tapParam = processor_.state().getParameter (tmbr::plugin::kTapId);
    tapAttachment_ = std::make_unique<juce::ParameterAttachment> (*tapParam, [this] (float v) {
        const int idx = juce::roundToInt (v);
        for (size_t i = 0; i < tapButtons_.size(); ++i)
            tapButtons_[i].setToggleState (static_cast<int> (i) == idx, juce::dontSendNotification);
    });
    for (size_t i = 0; i < tapButtons_.size(); ++i)
    {
        auto& b = tapButtons_[i];
        b.setButtonText (tmbr::core::kTapLabels[i]);
        b.setClickingTogglesState (true);
        b.setRadioGroupId (1);
        b.setTooltip (juce::String::fromUTF8 (kTapTooltips[i]));
        b.onClick = [this, i] {
            if (tapButtons_[i].getToggleState())
                tapAttachment_->setValueAsCompleteGesture (static_cast<float> (i));
        };
        addChildComponent (b);
    }
    tapAttachment_->sendInitialUpdate();

    limiterButton_.setClickingTogglesState (true);
    limiterButton_.setTooltip (juce::String::fromUTF8 ("Sicherheitslimiter am Ausgang (weiches Clipping ab ca. -2 dBFS, nie über 0 dBFS)"));
    limiterAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor_.state(), tmbr::plugin::kLimiterId, limiterButton_);
    addChildComponent (limiterButton_);

    // A mouse click should not leave a focus frame behind; the frame is only
    // meant for keyboard navigation (Tab still reaches every button).
    explainToggle_.setMouseClickGrabsKeyboardFocus (false);
    limiterButton_.setMouseClickGrabsKeyboardFocus (false);
    for (auto& b : tapButtons_)
        b.setMouseClickGrabsKeyboardFocus (false);

    setResizable (false, false);
    setExplainOpen (false);
    timerCallback();
    startTimerHz (kStatusRefreshHz);
}

TmbrAudioProcessorEditor::~TmbrAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void TmbrAudioProcessorEditor::refreshPresetBox()
{
    presetBox_.clear (juce::dontSendNotification);
    for (int i = 0; i < processor_.getNumPrograms(); ++i)
        presetBox_.addItem (processor_.getProgramName (i).toUpperCase(), i + 1);
    presetBox_.setSelectedItemIndex (processor_.getCurrentProgram(), juce::dontSendNotification);
}

void TmbrAudioProcessorEditor::setExplainOpen (bool open)
{
    explainOpen_ = open;
    explainToggle_.setButtonText (open ? juce::String::fromUTF8 ("EXPLAIN \xe2\x80\x93") : juce::String ("EXPLAIN +"));
    for (auto& b : tapButtons_)
        b.setVisible (open);
    limiterButton_.setVisible (open);
    setSize (kWidth, open ? kHeightOpen : kHeightClosed);
    resized();
    repaint();
}

void TmbrAudioProcessorEditor::timerCallback()
{
    const auto format = juce::String (juce::AudioProcessor::getWrapperTypeDescription (processor_.wrapperType));
    const double sr = processor_.currentSampleRate();
    const auto rate = sr > 0.0 ? juce::String (sr / 1000.0, 1) + " kHz" : juce::String ("-- kHz");
    const int lat = processor_.getLatencySamples();
    const auto latMs = sr > 0.0 ? juce::String (1000.0 * lat / sr, 1) + " ms" : juce::String ("--");
    const auto line = (format + sep() + rate + sep() + "BLOCK " + juce::String (processor_.currentBlockSize()) + sep() + "LATENCY "
                       + juce::String (lat) + " (" + latMs + ")")
                          .toUpperCase();

    const int hits = processor_.display().limiterHits.load (std::memory_order_relaxed);
    const bool wasGlowing = limiterGlowFrames_ > 0;
    if (hits != lastLimiterHits_)
    {
        lastLimiterHits_ = hits;
        limiterGlowFrames_ = kLimiterHoldFrames;
    }
    else if (limiterGlowFrames_ > 0)
        --limiterGlowFrames_;

    if (presetBox_.getSelectedItemIndex() != processor_.getCurrentProgram())
        presetBox_.setSelectedItemIndex (processor_.getCurrentProgram(), juce::dontSendNotification);

    if (line != statusLine_ || (explainOpen_ && wasGlowing != (limiterGlowFrames_ > 0)))
    {
        statusLine_ = line;
        repaint();
    }
}

void TmbrAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (metric::margin);

    auto header = area.removeFromTop (kHeaderHeight);
    power_.setBounds (header.removeFromRight (12 * metric::grid).withSizeKeepingCentre (12 * metric::grid, 3 * metric::grid));
    header.removeFromRight (3 * metric::grid);
    presetBox_.setBounds (header.removeFromRight (30 * metric::grid).withSizeKeepingCentre (30 * metric::grid, 3 * metric::grid));

    area.removeFromTop (metric::grid);
    display_.setBounds (area.removeFromTop (kDisplayHeight));
    area.removeFromTop (3 * metric::grid);

    auto knobRow = area.removeFromTop (kKnobRowHeight);
    const int numKnobs = static_cast<int> (ParamId::Count);
    // MIX is set apart by half a column (a hairline is drawn there).
    const int col = knobRow.getWidth() * 2 / (2 * numKnobs + 1);
    for (int i = 0; i < numKnobs; ++i)
    {
        if (i == numKnobs - 1)
            knobRow.removeFromLeft (col / 2);
        knobs_[static_cast<size_t> (i)]->setBounds (knobRow.removeFromLeft (col));
    }

    area.removeFromTop (metric::grid);
    auto footer = area.removeFromTop (kFooterHeight);
    explainToggle_.setBounds (footer.removeFromLeft (12 * metric::grid));

    if (explainOpen_)
    {
        area.removeFromTop (metric::grid);
        auto ex = area.removeFromTop (kExplainHeight);
        auto row = ex.removeFromTop (3 * metric::grid);
        row.removeFromLeft (8 * metric::grid); // "LISTEN" label
        for (auto& b : tapButtons_)
            b.setBounds (row.removeFromLeft (9 * metric::grid));
        limiterButton_.setBounds (row.removeFromRight (11 * metric::grid));
    }
}

void TmbrAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (colour::background);
    auto area = getLocalBounds().reduced (metric::margin);

    auto header = area.removeFromTop (kHeaderHeight);
    g.setColour (colour::ink);
    g.setFont (TmbrLookAndFeel::textFont (kWordmarkHeight, true));
    g.drawText ("tmbr", header, juce::Justification::centredLeft, false);

    // Hairline between the six main knobs and MIX.
    const auto mixBounds = knobs_.back()->getBounds();
    g.setColour (colour::hairline);
    g.fillRect (juce::Rectangle<int> (mixBounds.getX() - mixBounds.getWidth() / 4, mixBounds.getY() + 8, 1, kKnobBoxSize - 16));

    // Footer: build info right-aligned, small and grey.
    const auto footerY = explainToggle_.getY();
    auto footer = juce::Rectangle<int> (area.getX(), footerY, area.getWidth(), kFooterHeight);
    g.setColour (colour::hairline);
    g.fillRect (footer.getX(), footerY - metric::grid / 2, footer.getWidth(), 1);
    g.setColour (colour::midGrey);
    g.setFont (TmbrLookAndFeel::labelFont (kInfoHeight));
    const auto build = juce::String ("v") + tmbr::build::kVersion + sep() + tmbr::build::kGitHash + sep() + tmbr::build::kBuildTime;
    g.drawText (build, footer, juce::Justification::centredRight, false);

    if (explainOpen_)
    {
        const int y = tapButtons_[0].getY();
        g.setColour (colour::midGrey);
        g.setFont (TmbrLookAndFeel::labelFont (kLabelHeight));
        g.drawText ("LISTEN", juce::Rectangle<int> (area.getX(), y, 8 * metric::grid, 3 * metric::grid), juce::Justification::centredLeft, false);

        // Limiter activity: ink dot while the limiter is bending the signal.
        const auto lb = limiterButton_.getBounds();
        const auto dot = juce::Rectangle<float> (6.0f, 6.0f).withCentre ({ static_cast<float> (lb.getX()) - 2.0f, static_cast<float> (lb.getCentreY()) });
        g.setColour (limiterGlowFrames_ > 0 ? colour::ink : colour::hairline);
        g.fillEllipse (dot);

        g.setColour (colour::midGrey);
        g.setFont (TmbrLookAndFeel::labelFont (kInfoHeight));
        g.drawText (statusLine_, juce::Rectangle<int> (area.getX(), y + 5 * metric::grid, area.getWidth(), 2 * metric::grid),
                    juce::Justification::centredLeft, false);
        g.drawText ("DUAL MONO" + sep() + "FFT " + juce::String (processor_.getLatencySamples()) + sep() + "HOP 1/4",
                    juce::Rectangle<int> (area.getX(), y + 7 * metric::grid, area.getWidth(), 2 * metric::grid),
                    juce::Justification::centredLeft, false);
    }
}
