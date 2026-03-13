#pragma once

#include <JuceHeader.h>
#include "PresetManager.h"
#include "SynthProfile.h"
#include <optional>

struct BundleDeviceIdentity
{
    juce::String type { "hardware" };
    juce::String definitionId;
    juce::String displayName;
    juce::String manufacturer;
    juce::String pluginFormat;
    juce::String pluginId;
    juce::String pluginVersion;
};

struct BundleParameterState
{
    juce::String encoding { "param-map-v1" };
    std::map<juce::String, juce::var> values;
    std::optional<std::map<juce::String, juce::var>> midiMappings;
};

struct BundleOpaqueState
{
    juce::String encoding;
    juce::String data;
};

struct BundleEntryMetadata
{
    juce::StringArray tags;
    juce::String notes;
    juce::String source;
    bool favorite = false;
};

struct BundlePresetState
{
    juce::String name;
    juce::String folder;
    std::optional<BundleParameterState> parameterState;
    std::optional<BundleOpaqueState> opaqueState;
};

struct BundleEntry
{
    juce::String id;
    BundleDeviceIdentity device;
    BundlePresetState preset;
    BundleEntryMetadata metadata;
};

struct BundleCapabilities
{
    bool parameterImport = true;
    bool parameterExport = true;
    bool opaqueStateImport = false;
    bool opaqueStateExport = false;
    bool midiLearn = true;
};

struct BundlePageDefinition
{
    juce::String name;
    juce::StringArray sections;
};

struct BundleParameterDefinition
{
    juce::String id;
    juce::String name;
    juce::String section;
    juce::String type;
    juce::String storageType;
    int minValue = 0;
    int maxValue = 0;
    int defaultValue = 0;
    juce::StringArray labels;
    juce::String displayKind;
};

struct InstrumentDefinitionSnapshot
{
    juce::String schema { "patch-present/instrument-definition-v1" };
    int definitionVersion = 1;
    juce::String id;
    juce::String displayName;
    juce::String manufacturer;
    juce::String kind { "hardware" };
    BundleCapabilities capabilities;
    std::vector<BundlePageDefinition> pages;
    std::vector<BundleParameterDefinition> parameters;
};

struct ManifestBundle
{
    juce::String schema { "patch-present/manifest-v1" };
    int manifestVersion = 1;
    juce::String name;
    juce::String createdAt;
    juce::String updatedAt;
    juce::String author;
    std::vector<BundleEntry> entries;
    std::vector<InstrumentDefinitionSnapshot> definitions;
};

class BundleManager
{
public:
    BundleManager();

    bool saveBundle(const ManifestBundle& bundle);
    std::optional<ManifestBundle> loadBundle(const juce::String& name) const;
    std::optional<ManifestBundle> loadBundleFile(const juce::File& file) const;
    bool saveDefinition(const InstrumentDefinitionSnapshot& definition) const;
    std::optional<InstrumentDefinitionSnapshot> loadDefinition(const juce::String& id) const;
    std::optional<InstrumentDefinitionSnapshot> loadDefinitionFile(const juce::File& file) const;
    std::vector<InstrumentDefinitionSnapshot> loadAllDefinitions() const;

    juce::StringArray getAllBundleNames() const;

    InstrumentDefinitionSnapshot buildDefinitionSnapshot(const SynthProfile& profile) const;
    ManifestBundle buildSynthPresetBundle(const juce::String& bundleName,
                                          const juce::String& author,
                                          const std::vector<Preset>& presets,
                                          const SynthProfile& profile) const;

    bool exportSynthPresetBundle(const juce::String& bundleName,
                                 const juce::String& author,
                                 const std::vector<Preset>& presets,
                                 const SynthProfile& profile);
    bool exportProfileDefinition(const SynthProfile& profile) const;
    bool installDefinitionFile(const juce::File& file) const;

    int importBundleAsPresets(const ManifestBundle& bundle,
                              PresetManager& presetManager) const;

private:
    juce::File getBundlesDirectory() const;
    juce::File getBundleFile(const juce::String& name) const;
    juce::File getDefinitionsDirectory() const;
    juce::File getDefinitionFile(const juce::String& id) const;
};
