#pragma once

#include <JuceHeader.h>

class PatchPresentFuturePluginAudioProcessor : public juce::AudioProcessor
{
public:
    PatchPresentFuturePluginAudioProcessor();
    ~PatchPresentFuturePluginAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::Rectangle<int> getLastEditorBounds() const noexcept;
    void setLastEditorBounds(juce::Rectangle<int> bounds) noexcept;

private:
    juce::Rectangle<int> lastEditorBounds { 0, 0, 1100, 720 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PatchPresentFuturePluginAudioProcessor)
};

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();
