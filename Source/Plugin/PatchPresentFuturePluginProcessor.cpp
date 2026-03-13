#include "PatchPresentFuturePluginProcessor.h"
#include "PatchPresentFuturePluginEditor.h"

namespace
{
constexpr auto pluginStateType = "ppf-plugin-state";
}

PatchPresentFuturePluginAudioProcessor::PatchPresentFuturePluginAudioProcessor()
    : juce::AudioProcessor(BusesProperties()
                               .withInput("Input", juce::AudioChannelSet::stereo(), true)
                               .withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
}

void PatchPresentFuturePluginAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused(sampleRate, samplesPerBlock);
}

void PatchPresentFuturePluginAudioProcessor::releaseResources()
{
}

bool PatchPresentFuturePluginAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainInputChannelSet() != layouts.getMainOutputChannelSet())
        return false;

    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void PatchPresentFuturePluginAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                                          juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const auto totalNumInputChannels = getTotalNumInputChannels();
    const auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto channel = totalNumInputChannels; channel < totalNumOutputChannels; ++channel)
        buffer.clear(channel, 0, buffer.getNumSamples());
}

juce::AudioProcessorEditor* PatchPresentFuturePluginAudioProcessor::createEditor()
{
    return new PatchPresentFuturePluginAudioProcessorEditor(*this);
}

bool PatchPresentFuturePluginAudioProcessor::hasEditor() const
{
    return true;
}

const juce::String PatchPresentFuturePluginAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool PatchPresentFuturePluginAudioProcessor::acceptsMidi() const
{
    return false;
}

bool PatchPresentFuturePluginAudioProcessor::producesMidi() const
{
    return false;
}

bool PatchPresentFuturePluginAudioProcessor::isMidiEffect() const
{
    return false;
}

double PatchPresentFuturePluginAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int PatchPresentFuturePluginAudioProcessor::getNumPrograms()
{
    return 1;
}

int PatchPresentFuturePluginAudioProcessor::getCurrentProgram()
{
    return 0;
}

void PatchPresentFuturePluginAudioProcessor::setCurrentProgram(int)
{
}

const juce::String PatchPresentFuturePluginAudioProcessor::getProgramName(int)
{
    return {};
}

void PatchPresentFuturePluginAudioProcessor::changeProgramName(int, const juce::String&)
{
}

void PatchPresentFuturePluginAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    juce::ValueTree state(pluginStateType);
    state.setProperty("editorWidth", lastEditorBounds.getWidth(), nullptr);
    state.setProperty("editorHeight", lastEditorBounds.getHeight(), nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, destData);
}

void PatchPresentFuturePluginAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
    {
        const auto state = juce::ValueTree::fromXml(*xml);
        if (state.isValid() && state.hasType(pluginStateType))
        {
            lastEditorBounds.setSize(juce::jlimit(800, 3840, (int) state.getProperty("editorWidth", 1100)),
                                     juce::jlimit(500, 2160, (int) state.getProperty("editorHeight", 720)));
        }
    }
}

juce::Rectangle<int> PatchPresentFuturePluginAudioProcessor::getLastEditorBounds() const noexcept
{
    return lastEditorBounds;
}

void PatchPresentFuturePluginAudioProcessor::setLastEditorBounds(juce::Rectangle<int> bounds) noexcept
{
    lastEditorBounds.setSize(bounds.getWidth(), bounds.getHeight());
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PatchPresentFuturePluginAudioProcessor();
}
