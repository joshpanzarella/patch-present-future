#pragma once

#include <JuceHeader.h>
#include "../BundleManager.h"
#include "../PresetManager.h"
#include <map>
#include <functional>

// ----------------------------------------------------------------------------
// PresetPanel
// Left-side panel for saving, loading, and deleting presets.
// Disabled (grayed out) until a connection is established.
// ----------------------------------------------------------------------------
class PresetPanel : public juce::Component,
                    public juce::ListBoxModel
{
public:
    // Called when the user requests a preset to be loaded.
    // The caller (MainComponent) should apply the parameter values to the synth.
    std::function<void(const Preset&)> onPresetLoaded;
    std::function<void()> onDefinitionsChanged;

    // Called so MainComponent can supply the current parameter state for saving.
    std::function<std::map<int,int>()> getCurrentParameters;
    std::function<std::map<int,int>()> getCurrentMidiMappings;

    PresetPanel(PresetManager& presetManager, BundleManager& bundleManager);

    // Call when the connected synth changes.  Ensures that synth's folder
    // exists, adds it to the combo, and selects it.
    void setSynth(const juce::String& synthName);

    // Enable / disable only the Save button (browsing works without a connection).
    void setConnected(bool connected);

    void resized() override;
    void paint(juce::Graphics&) override;

    // ListBoxModel
    int  getNumRows()                                                              override;
    void paintListBoxItem(int row, juce::Graphics&, int w, int h, bool selected)  override;
    void listBoxItemClicked(int row, const juce::MouseEvent&)                      override;
    void listBoxItemDoubleClicked(int row, const juce::MouseEvent&)                override;
    void backgroundClicked(const juce::MouseEvent&)                                override;
    void deleteKeyPressed(int lastRowSelected)                                     override;

private:
    BundleManager&   bundleManager;
    PresetManager&   presetManager;
    juce::String     currentSynth;   // currently connected synth
    std::vector<Preset> presets;     // currently displayed (filtered by folder)
    std::vector<Preset> allPresets;  // all presets for selected synth

    juce::Label      titleLabel;
    juce::ComboBox   synthCombo;     // browse any synth's folder
    juce::ComboBox   folderCombo;    // filter/create folders
    juce::ListBox    presetList;
    juce::Label      nameLabel;
    juce::TextEditor nameEditor;
    juce::TextButton saveButton   { "save" };
    juce::TextButton loadButton   { "load" };
    juce::TextButton deleteButton { "delete" };
    std::unique_ptr<juce::FileChooser> activeFileChooser;

    void refreshSynthCombo();
    void refreshFolderCombo();
    void refreshList();
    void saveCurrentPreset();
    void loadSelectedPreset();
    void deleteSelectedPreset();
    void showContextMenu(int row);

    // Returns whichever synth folder is currently selected in the combo.
    juce::String selectedSynth() const;
    // Returns the selected folder name, or empty string for "(All)" / root.
    juce::String selectedFolder() const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PresetPanel)
};
