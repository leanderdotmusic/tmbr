#include "PluginProcessor.h"

#include "BuildInfo.h"
#include "PluginEditor.h"

namespace
{
// Identifier of the saved state. Bumped when the state format changes so
// later versions can migrate old Ableton sets.
const juce::Identifier kStateId { "tmbrState" };
constexpr int kStateFormatVersion = 1;
} // namespace

TmbrAudioProcessor::TmbrAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

bool TmbrAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Mono->mono and stereo->stereo. Input and output must match because each
    // channel gets its own engine; there is no up/down-mixing.
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void TmbrAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sampleRate_.store (sampleRate);
    blockSize_.store (samplesPerBlock);
    for (auto& e : engines_)
        e.prepare (static_cast<float> (sampleRate), samplesPerBlock);

    // All engines share the same latency; report it for plugin delay compensation.
    setLatencySamples (engines_[0].latencySamples());
}

void TmbrAudioProcessor::reset()
{
    // Called by hosts on transport jumps / before offline renders: clear state
    // so the output is reproducible.
    for (auto& e : engines_)
        e.reset();
}

void TmbrAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    // Flush denormals to zero for this block (protects later recursive DSP
    // from the large CPU penalty of denormal arithmetic).
    juce::ScopedNoDenormals noDenormals;

    const int numIn = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    const int n = buffer.getNumSamples();

    for (int ch = 0; ch < juce::jmin (numIn, kMaxChannels); ++ch)
        engines_[static_cast<size_t> (ch)].process (buffer.getReadPointer (ch), buffer.getWritePointer (ch), n);

    // Any output channel without an input (should not happen with our layouts)
    // is cleared instead of left with stale memory.
    for (int ch = numIn; ch < numOut; ++ch)
        buffer.clear (ch, 0, n);
}

juce::AudioProcessorEditor* TmbrAudioProcessor::createEditor()
{
    return new TmbrAudioProcessorEditor (*this);
}

void TmbrAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // Phase 1 has no parameters yet; we still write a versioned state so the
    // Ableton-set round trip is exercised from the start.
    juce::ValueTree state { kStateId };
    state.setProperty ("formatVersion", kStateFormatVersion, nullptr);
    state.setProperty ("pluginVersion", tmbr::build::kVersion, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void TmbrAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // Unknown or corrupt state is ignored (plugin keeps its defaults) rather
    // than crashing the host.
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        const auto state = juce::ValueTree::fromXml (*xml);
        if (! state.hasType (kStateId))
            return;
        // Nothing to restore in Phase 1.
    }
}

// Entry point JUCE uses to create the plugin instance.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TmbrAudioProcessor();
}
