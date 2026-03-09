#pragma once

#include "../SynthProfile.h"

// ----------------------------------------------------------------------------
// JX3PProfile
// Roland JX-3P with Kiwitechnics Kiwi-3P Matrix upgrade (firmware v3.2).
//
// Real-time parameter changes use MIDI CC (channel = deviceId + 1).
// paramId values throughout are MIDI CC numbers as defined in the manual.
//
// Tone dump request (edit buffer):
//   F0 00 21 16 60 08 03 F7
//
// Tone dump response (128 bytes):
//   F0 00 21 16 60 08 04 00 00 [128 bytes] F7
//
// Individual tone parameter (sysex):
//   F0 00 21 16 60 08 0E [dump_byte_offset] [value] F7
// ----------------------------------------------------------------------------
class JX3PProfile : public SynthProfile
{
public:
    JX3PProfile();

    juce::String getName()         const override { return "Roland JX-3P (Kiwi-3P Matrix)"; }
    juce::String getManufacturer() const override { return "Roland / Kiwitechnics"; }

    const std::vector<ParameterDef>& getParameters() const override { return params; }
    std::vector<juce::String>        getSections()   const override;
    std::vector<PageDef>             getPages()      const override;
    std::vector<int>                 getStartupSyncParamIds() const override;

    juce::MidiMessage buildParameterChange(int paramId, int value, int deviceId = 0) const override;
    juce::MidiMessage buildToneEditBufferDump(const std::map<int, int>& parameters,
                                              const juce::String& toneName = {}) const;
    juce::MidiMessage buildDumpRequest(int deviceId = 0) const override;
    juce::MidiMessage buildGlobalDumpRequest() const;
    std::map<int, int> parseSysEx(const juce::MidiMessage& msg) const override;
    bool isSysExForThisSynth(const juce::MidiMessage& msg) const override;

private:
    std::vector<ParameterDef> params;
    void buildParameterList();
};
