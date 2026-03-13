#pragma once

#include <JuceHeader.h>
#include <map>
#include <vector>
#include <optional>

// ----------------------------------------------------------------------------
// Preset
// A named snapshot of all parameter values for a specific synth.
// ----------------------------------------------------------------------------
struct Preset
{
    juce::String      name;
    juce::String      synthName;
    juce::String      folder;      // subfolder name; empty = root
    std::map<int,int> parameters;  // paramId -> value
    std::optional<std::map<int,int>> midiMappings; // paramId -> CC, if stored
};

// ----------------------------------------------------------------------------
// PresetManager
// Saves and loads presets as JSON files under the user's application data dir:
//   <AppData>/patch-preset-future/Presets/<SynthName>/<PresetName>.json
// ----------------------------------------------------------------------------
class PresetManager
{
public:
    PresetManager();

    // Save (or overwrite) a preset. Returns true on success.
    bool savePreset(const Preset& preset);

    // Delete a saved preset. Returns true if the file was removed.
    bool deletePreset(const juce::String& name, const juce::String& synthName,
                      const juce::String& folder = {});

    // Return all subfolder names for a synth (does not include root).
    juce::StringArray getFoldersForSynth(const juce::String& synthName) const;

    // List all presets saved for a synth, sorted alphabetically.
    std::vector<Preset> getPresetsForSynth(const juce::String& synthName) const;

    // Return the names of all synth folders that exist on disk, sorted alphabetically.
    juce::StringArray getAllSynthNames() const;

    // Create the folder for a synth up front (so it appears in the list even
    // before the first preset is saved).
    void ensureSynthFolder(const juce::String& synthName);

    // Create a named subfolder for a synth.
    void createFolder(const juce::String& synthName, const juce::String& folderName);

    // Delete a subfolder and all presets inside it. Returns true on success.
    bool deleteFolder(const juce::String& synthName, const juce::String& folderName);

    // Move a preset from one folder to another (empty string = root).
    bool movePreset(const juce::String& name, const juce::String& synthName,
                    const juce::String& fromFolder, const juce::String& toFolder);

    // Load a single preset by name. Returns nullopt if not found.
    std::optional<Preset> loadPreset(const juce::String& name,
                                     const juce::String& synthName,
                                     const juce::String& folder = {}) const;

private:
    juce::File getPresetsDirectory() const;
    juce::File getLegacyPresetsDirectory() const;
    juce::File getPresetFile(const juce::String& synthName,
                             const juce::String& folder,
                             const juce::String& name) const;
    void migrateLegacyPresetsIfNeeded() const;
};
