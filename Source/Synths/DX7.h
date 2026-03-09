#pragma once

#include "../SynthProfile.h"

// ----------------------------------------------------------------------------
// DX7Profile
// Yamaha DX-7 (original, DX7 II compatible via same SysEx).
//
// Parameter change (single voice param):
//   F0 43 1n 00 [param] [value] F7
//   n = MIDI channel - 1  (0 for channel 1)
//
// Current voice dump request:
//   F0 43 2n 00 F7  →  synth responds with 155-byte VCED dump
//   F0 43 0n 00 00 01 1B [155 bytes] F7
//
// 32-voice cartridge dump request:
//   F0 43 2n 09 F7
// ----------------------------------------------------------------------------
class DX7Profile : public SynthProfile
{
public:
    DX7Profile();

    juce::String getName()         const override { return "Yamaha DX-7"; }
    juce::String getManufacturer() const override { return "Yamaha"; }

    const std::vector<ParameterDef>& getParameters() const override { return params; }
    std::vector<juce::String>        getSections()   const override;
    std::vector<PageDef>             getPages()      const override;

    juce::MidiMessage buildParameterChange(int paramId, int value, int deviceId = 0) const override;
    juce::MidiMessage buildDumpRequest(int deviceId = 0) const override;
    std::map<int, int> parseSysEx(const juce::MidiMessage& msg) const override;
    bool isSysExForThisSynth(const juce::MidiMessage& msg) const override;

private:
    std::vector<ParameterDef> params;
    void buildParameterList();
};
