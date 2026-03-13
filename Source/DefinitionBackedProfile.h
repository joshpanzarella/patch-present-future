#pragma once

#include "BundleManager.h"
#include "SynthProfile.h"

class DefinitionBackedProfile : public SynthProfile
{
public:
    explicit DefinitionBackedProfile(InstrumentDefinitionSnapshot definitionSnapshot);

    juce::String getName() const override;
    juce::String getManufacturer() const override;
    juce::String getDefinitionId() const override;
    const std::vector<ParameterDef>& getParameters() const override;
    std::vector<juce::String> getSections() const override;
    std::vector<PageDef> getPages() const override;
    bool hasTransportAdapter() const override;
    bool supportsOfflineEditing() const override;
    juce::String encodeParameterId(int paramId) const override;
    std::optional<int> decodeParameterId(const juce::String& encodedId) const override;

    juce::MidiMessage buildParameterChange(int paramId, int value, int deviceId = 0) const override;
    juce::MidiMessage buildDumpRequest(int deviceId = 0) const override;
    std::map<int, int> parseSysEx(const juce::MidiMessage& msg) const override;
    bool isSysExForThisSynth(const juce::MidiMessage& msg) const override;

private:
    InstrumentDefinitionSnapshot definition;
    std::vector<ParameterDef> parameters;
    std::vector<PageDef> pages;
    std::vector<juce::String> sections;
    std::map<int, juce::String> internalToExternalParamIds;
    std::map<juce::String, int> externalToInternalParamIds;
};
