#pragma once

#include "PluginProcessor.h"
#include "TmbrLookAndFeel.h"

#include <juce_audio_processors/juce_audio_processors.h>

// Phase 1 editor: wordmark, status, and a small build-info line so you can see
// which build Ableton has loaded. Controls arrive in Phase 2.
class TmbrAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TmbrAudioProcessorEditor (TmbrAudioProcessor&);
    ~TmbrAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override {}

private:
    void timerCallback() override;

    TmbrAudioProcessor& processor_;
    tmbr::ui::TmbrLookAndFeel lnf_;
    juce::String statusLine_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TmbrAudioProcessorEditor)
};
