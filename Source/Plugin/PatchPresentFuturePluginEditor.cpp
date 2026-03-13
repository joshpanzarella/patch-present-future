#include "PatchPresentFuturePluginEditor.h"

PatchPresentFuturePluginAudioProcessorEditor::PatchPresentFuturePluginAudioProcessorEditor(
    PatchPresentFuturePluginAudioProcessor& processor)
    : juce::AudioProcessorEditor(&processor), processorRef(processor)
{
    lookAndFeel = std::make_unique<PatchBaseLookAndFeel>();
    setLookAndFeel(lookAndFeel.get());

    addAndMakeVisible(mainComponent);
    tooltipWindow = std::make_unique<juce::TooltipWindow>(this, 500);

    setResizable(true, true);
    setResizeLimits(800, 500, 3840, 2160);

    const auto editorBounds = processorRef.getLastEditorBounds();
    setSize(editorBounds.getWidth(), editorBounds.getHeight());
}

PatchPresentFuturePluginAudioProcessorEditor::~PatchPresentFuturePluginAudioProcessorEditor()
{
    processorRef.setLastEditorBounds(getLocalBounds());
    tooltipWindow.reset();
    setLookAndFeel(nullptr);
}

void PatchPresentFuturePluginAudioProcessorEditor::resized()
{
    mainComponent.setBounds(getLocalBounds());
    processorRef.setLastEditorBounds(getLocalBounds());
}
