#pragma once

#include <JuceHeader.h>
#include "../MainComponent.h"
#include "../UI/PatchBaseLookAndFeel.h"
#include "PatchPresentFuturePluginProcessor.h"

class PatchPresentFuturePluginAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit PatchPresentFuturePluginAudioProcessorEditor(PatchPresentFuturePluginAudioProcessor&);
    ~PatchPresentFuturePluginAudioProcessorEditor() override;

    void resized() override;

private:
    PatchPresentFuturePluginAudioProcessor& processorRef;
    std::unique_ptr<PatchBaseLookAndFeel> lookAndFeel;
    MainComponent mainComponent;
    std::unique_ptr<juce::TooltipWindow> tooltipWindow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PatchPresentFuturePluginAudioProcessorEditor)
};
