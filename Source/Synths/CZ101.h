#pragma once

#include "../SynthProfile.h"

// ----------------------------------------------------------------------------
// CZ101Profile
// Casio CZ-101 (also compatible with CZ-1000 / CZ-5000 / CZ-3000).
//
// The CZ series does not support individual parameter SysEx changes; patches
// are exchanged as a complete nibble-packed voice dump. patch base handles
// this by rebuilding and re-sending the full tone whenever a parameter changes.
//
// Tone send (host → synth):
//   F0 44 00 00 [70 + channel] 20 [tone#] [128 bytes tone data, nibble-packed] F7
//
// Tone request (host → synth):
//   F0 44 00 00 [70 + channel] 10 [tone#] [70 + channel] 31 F7
//
// Tone data (synth → host):
//   F0 44 00 00 [70 + channel] 30 [128 bytes, nibble-packed] F7
//
// tone# 0x00–0x07 = Preset 1–8
//        0x08–0x0F = Internal 1–8
//        0x60 = current edit buffer
//
// NOTE: The CZ uses a proprietary 8-stage envelope (DCO/DCA) per line.
//       For each stage you set a Rate and Level; sustain point is stage 4.
// ----------------------------------------------------------------------------
class CZ101Profile : public SynthProfile
{
public:
    CZ101Profile();

    juce::String getName()         const override { return "Casio CZ-101"; }
    juce::String getManufacturer() const override { return "Casio"; }

    const std::vector<ParameterDef>& getParameters() const override { return params; }
    std::vector<juce::String>        getSections()   const override;
    std::vector<PageDef>             getPages()      const override;

    juce::MidiMessage buildParameterChange(int paramId, int value, int deviceId = 0) const override;
    juce::MidiMessage buildDumpRequest(int deviceId = 0) const override;
    std::map<int, int> parseSysEx(const juce::MidiMessage& msg) const override;
    bool isSysExForThisSynth(const juce::MidiMessage& msg) const override;

    // Build a complete tone send message from a parameter map.
    // Used internally since the CZ requires whole-patch updates.
    juce::MidiMessage buildToneSend(const std::map<int,int>& paramValues,
                                    int toneNum = 0x10,
                                    int deviceId = 0) const;

private:
    std::vector<ParameterDef> params;
    void buildParameterList();

    // Pack current param values into the 128-byte CZ tone format.
    std::array<uint8_t, 128> packToneData(const std::map<int,int>& paramValues) const;
};
