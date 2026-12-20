#pragma once

#include "EnvelopeDisplay.h"
#include "PluginProcessor.h"
#include "TmbrLookAndFeel.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <memory>

// One knob with its label and value text underneath.
class KnobUnit final : public juce::Component
{
public:
    KnobUnit (juce::AudioProcessorValueTreeState& state, tmbr::core::ParamId id, const juce::String& tooltip);
    void resized() override;
    void paint (juce::Graphics&) override;
    tmbr::ui::Knob knob;

private:
    tmbr::core::ParamId id_;
    juce::String label_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment_;
};

// The "on" switch: an orange dot when processing, hollow when bypassed.
class PowerButton final : public juce::Button
{
public:
    PowerButton() : juce::Button ("Power") { setClickingTogglesState (true); setWantsKeyboardFocus (true); }
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
};

class TmbrAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TmbrAudioProcessorEditor (TmbrAudioProcessor&);
    ~TmbrAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setExplainOpen (bool open);
    void refreshPresetBox();

    TmbrAudioProcessor& processor_;
    tmbr::ui::TmbrLookAndFeel lnf_;
    juce::TooltipWindow tooltips_ { this, 600 };

    juce::ComboBox presetBox_;
    PowerButton power_;
    std::unique_ptr<juce::ParameterAttachment> bypassAttachment_;
    EnvelopeDisplay display_;
    std::array<std::unique_ptr<KnobUnit>, static_cast<size_t> (tmbr::core::ParamId::Count)> knobs_;

    // Explain area (collapsible).
    juce::TextButton explainToggle_ { "EXPLAIN +" };
    std::array<juce::TextButton, static_cast<size_t> (tmbr::core::Tap::Count)> tapButtons_;
    std::unique_ptr<juce::ParameterAttachment> tapAttachment_;
    juce::TextButton limiterButton_ { "LIMITER" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> limiterAttachment_;
    bool explainOpen_ = false;

    juce::String statusLine_;
    int lastLimiterHits_ = 0;
    int limiterGlowFrames_ = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TmbrAudioProcessorEditor)
};
