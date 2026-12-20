#pragma once

#include "Parameters.h"


#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <atomic>

// Data the audio thread publishes for the visualisation. Plain relaxed
// atomics: a frame may occasionally be torn (half old, half new), which is
// invisible in a 30 Hz display and avoids any lock on the audio thread.
struct DisplayData
{
    static constexpr int kPoints = 192;          // log-spaced points across the display
    static constexpr float kMinHz = 30.0f;
    static constexpr float kMaxHz = 20000.0f;
    std::array<std::atomic<float>, kPoints> inDb {};  // input envelope, dB
    std::array<std::atomic<float>, kPoints> outDb {}; // processed envelope, dB
    std::atomic<float> ringLowHz { 100.0f };
    std::atomic<float> ringHighHz { 6400.0f };
    std::atomic<float> rotateTurns { 0.0f }; // incl. drift
    std::atomic<float> fold { 0.0f };
    std::atomic<int> limiterHits { 0 };      // samples above the knee, accumulated
    std::atomic<int> generation { 0 };       // increments per update

    static float pointHz (int i)
    {
        return kMinHz * std::pow (kMaxHz / kMinHz, static_cast<float> (i) / static_cast<float> (kPoints - 1));
    }
};

// Stereo wrapper: one mono core engine per channel ("dual mono").
// Linked / Mid-Side follow in Phase 3.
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
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    using AudioProcessor::processBlockBypassed;
    void reset() override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override;

    // Factory presets as host "programs".
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram_; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override;

    juce::AudioProcessorValueTreeState& state() noexcept { return state_; }
    const DisplayData& display() const noexcept { return display_; }
    double currentSampleRate() const noexcept { return sampleRate_.load(); }
    int currentBlockSize() const noexcept { return blockSize_.load(); }
    int fftSize() const noexcept { return fftSize_.load(); }

private:
    void runEngines (juce::AudioBuffer<float>& buffer, bool forceBypass) noexcept;
    void publishDisplay() noexcept;

    juce::AudioProcessorValueTreeState state_;
    tmbr::plugin::ParameterReader reader_;
    std::array<tmbr::plugin::flavor::Engine, kMaxChannels> engines_;
    std::array<float, DisplayData::kPoints> displayBin_ {}; // fractional FFT bin per display point
    DisplayData display_;
    std::atomic<double> sampleRate_ { 0.0 };
    std::atomic<int> blockSize_ { 0 };
    std::atomic<int> fftSize_ { 0 };
    int currentProgram_ = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TmbrAudioProcessor)
};
