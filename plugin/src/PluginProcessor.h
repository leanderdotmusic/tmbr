#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "tmbr/Engine.h"

#include <array>
#include <atomic>

// Stereo wrapper around the mono core: one tmbr::core::Engine per channel.
// Phase 1 = dual mono passthrough. Linked / Mid-Side modes come in Phase 3.
class TmbrAudioProcessor final : public juce::AudioProcessor
{
public:
    static constexpr int kMaxChannels = 2;

    TmbrAudioProcessor();
    ~TmbrAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    void reset() override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Read by the editor (message thread) for the build/status line.
    double currentSampleRate() const noexcept { return sampleRate_.load(); }
    int currentBlockSize() const noexcept { return blockSize_.load(); }

private:
    std::array<tmbr::core::Engine, kMaxChannels> engines_;
    std::atomic<double> sampleRate_ { 0.0 };
    std::atomic<int> blockSize_ { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TmbrAudioProcessor)
};
