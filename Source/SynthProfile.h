#pragma once

#include <JuceHeader.h>
#include <functional>
#include <map>
#include <vector>
#include <memory>
#include <optional>

inline juce::String makeStableDefinitionId(const juce::String& manufacturer,
                                           const juce::String& name)
{
    juce::String raw = manufacturer + "." + name;
    juce::String result;
    bool lastWasSeparator = false;

    for (const auto c : raw.toLowerCase())
    {
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))
        {
            result << juce::String::charToString(c);
            lastWasSeparator = false;
        }
        else if (!lastWasSeparator)
        {
            result << ".";
            lastWasSeparator = true;
        }
    }

    return result.trimCharactersAtEnd(".").trimCharactersAtStart(".");
}

// Decodes a parameter ID that was encoded as a plain integer string.
// This is the default encoding used by built-in synth profiles.
inline std::optional<int> decodeNumericParameterId(const juce::String& encodedId)
{
    auto trimmed = encodedId.trim();
    if (trimmed.isEmpty() || !trimmed.containsOnly("-0123456789"))
        return std::nullopt;
    return trimmed.getIntValue();
}

// ----------------------------------------------------------------------------
// ParameterDef
// Describes a single synthesizer parameter.
//   - If valueLabels is non-empty, the UI renders a combo box (discrete param).
//   - Otherwise a rotary slider (continuous param).
// ----------------------------------------------------------------------------
struct ParameterDef
{
    int           id;
    juce::String  name;
    juce::String  section;
    int           minValue;
    int           maxValue;
    int           defaultValue;
    juce::StringArray valueLabels; // empty = continuous slider
    std::function<juce::String(int)> displayText;
};

// ----------------------------------------------------------------------------
// PageDef
// Groups one or more sections into a single tab on the ParameterPanel.
// The display order of sections on a page follows the order of `sections`.
// ----------------------------------------------------------------------------
struct PageDef
{
    juce::String              name;
    std::vector<juce::String> sections; // section names to display on this page
};

// ----------------------------------------------------------------------------
// SynthProfile
// Abstract base class for a synthesizer SysEx profile.
// Derive from this to add support for a new synthesizer.
// ----------------------------------------------------------------------------
class SynthProfile
{
public:
    virtual ~SynthProfile() = default;

    virtual juce::String getName()         const = 0;
    virtual juce::String getManufacturer() const = 0;
    virtual juce::String getDefinitionId() const
    {
        return makeStableDefinitionId(getManufacturer(), getName());
    }

    // All parameters for this synth (ordered for display)
    virtual const std::vector<ParameterDef>& getParameters() const = 0;

    // Section names in display order
    virtual std::vector<juce::String> getSections() const = 0;

    // How to group sections into UI pages/tabs.
    // Default: one page per section (safe fallback for any profile).
    virtual std::vector<PageDef> getPages() const
    {
        std::vector<PageDef> pages;
        for (const auto& s : getSections())
            pages.push_back({ s, { s } });
        return pages;
    }

    // Optional ordered subset of parameter ids to send after connecting.
    // Profiles can use this to establish routing/performance state without
    // pushing the entire patch to hardware.
    virtual std::vector<int> getStartupSyncParamIds() const
    {
        return {};
    }

    // Built-in synth profiles have live adapters; definition-only profiles
    // can override this to opt out of the hardware/plugin transport path.
    virtual bool hasTransportAdapter() const
    {
        return true;
    }

    // Definition-only profiles can still allow UI editing and preset saving
    // without an active transport connection.
    virtual bool supportsOfflineEditing() const
    {
        return false;
    }

    virtual juce::String encodeParameterId(int paramId) const
    {
        return juce::String(paramId);
    }

    virtual std::optional<int> decodeParameterId(const juce::String& encodedId) const
    {
        return decodeNumericParameterId(encodedId);
    }

    // Build a SysEx message to set a single parameter value.
    // deviceId: 0-15 (MIDI device/channel offset used by manufacturer)
    virtual juce::MidiMessage buildParameterChange(int paramId, int value, int deviceId = 0) const = 0;

    // Build a SysEx message that requests a full parameter dump from the synth.
    virtual juce::MidiMessage buildDumpRequest(int deviceId = 0) const = 0;

    // Parse an incoming SysEx MidiMessage.
    // Returns a map of { paramId -> value } for every parameter found in the message.
    // Returns an empty map if the message is not recognised.
    virtual std::map<int, int> parseSysEx(const juce::MidiMessage& msg) const = 0;

    // Returns true if this SysEx message came from / is addressed to this synth.
    virtual bool isSysExForThisSynth(const juce::MidiMessage& msg) const = 0;

    // Helper: build a default parameter-value map from the profile definitions.
    std::map<int, int> getDefaults() const
    {
        std::map<int, int> defaults;
        for (const auto& p : getParameters())
            defaults[p.id] = p.defaultValue;
        return defaults;
    }
};

// ----------------------------------------------------------------------------
// SynthProfileRegistry
// Singleton holding one instance of every available synth profile.
// Add new profiles here as they are created.
// ----------------------------------------------------------------------------
class SynthProfileRegistry
{
public:
    static SynthProfileRegistry& getInstance();

    // Returns nullptr if name is not found.
    SynthProfile* getProfile(const juce::String& name) const;
    SynthProfile* getProfileByDefinitionId(const juce::String& definitionId) const;

    juce::StringArray getProfileNames() const;

private:
    SynthProfileRegistry();
    void loadExternalDefinitions();

    std::vector<std::unique_ptr<SynthProfile>> builtInProfiles;
    std::vector<std::unique_ptr<SynthProfile>> externalProfiles;

public:
    void reloadExternalDefinitions();
};
