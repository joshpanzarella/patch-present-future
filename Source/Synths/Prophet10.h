#pragma once

#include "../SynthProfile.h"

// ----------------------------------------------------------------------------
// Prophet10Profile
// Sequential Prophet-10 (Rev 4, 2020+).
//
// The Rev 4 Prophet-10 uses NRPN for real-time parameter control
// and SysEx for patch dump/restore.
//
// NRPN parameter change (4 CC messages):
//   CC 99 [MSB]    — NRPN parameter MSB
//   CC 98 [LSB]    — NRPN parameter LSB
//   CC  6 [value]  — Data Entry MSB
//   CC 38 [value]  — Data Entry LSB
//
// Edit buffer dump request:
//   F0 01 31 06 F7
// Dump responses:
//   F0 01 31 03 [packed edit-buffer data...] F7
//   F0 01 31 02 [bank] [program] [packed program data...] F7
//
// Sequential manufacturer ID: 0x01
// Prophet-5/10 Rev4 documentation uses model ID 0x31 for these dump messages.
//
// NOTE: Confirm parameter numbers against your unit's MIDI implementation
//       chart, available from sequential.com.
// ----------------------------------------------------------------------------
class Prophet10Profile : public SynthProfile
{
public:
    Prophet10Profile();

    juce::String getName()         const override { return "Sequential Prophet-10"; }
    juce::String getManufacturer() const override { return "Sequential"; }

    const std::vector<ParameterDef>& getParameters() const override { return params; }
    std::vector<juce::String>        getSections()   const override;
    std::vector<PageDef>             getPages()      const override;
    std::vector<int>                 getStartupSyncParamIds() const override;

    // Sends as a four-message NRPN sequence packed into a single MidiMessage buffer.
    // The caller is expected to iterate getSysExData() — but since NRPN is not
    // technically SysEx, we use a custom wrapper so the rest of the app can keep
    // treating it as one logical parameter-change message.
    // Alternatively, buildNRPN() returns the four raw MidiMessages.
    juce::MidiMessage buildParameterChange(int paramId, int value, int deviceId = 0) const override;

    // Returns the NRPN CC messages as a MidiBuffer you can iterate.
    juce::MidiBuffer buildNRPN(int paramId, int value, int midiChannel = 1) const;

    juce::MidiMessage buildDumpRequest(int deviceId = 0) const override;
    std::map<int, int> parseSysEx(const juce::MidiMessage& msg) const override;
    bool isSysExForThisSynth(const juce::MidiMessage& msg) const override;

private:
    std::vector<ParameterDef> params;
    void buildParameterList();
};
