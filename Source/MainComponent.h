#pragma once

#include <JuceHeader.h>
#include "BundleManager.h"
#include "ConnectionManager.h"
#include "MidiLearnManager.h"
#include "PresetManager.h"
#include "SynthProfile.h"
#include "UI/ConnectionPanel.h"
#include "UI/ParameterPanel.h"
#include "UI/PresetPanel.h"
#include "UI/MidiMonitorPanel.h"
#include <map>

// ----------------------------------------------------------------------------
// MainComponent
// Root component.  Owns all subsystems and wires them together.
//
// Layout:
//   ┌──────────────────────────────────────────────────┐
//   │  ConnectionPanel  (always enabled, fixed height)  │
//   ├───────────────┬──────────────────────────────────┤
//   │  PresetPanel  │  ParameterPanel                   │
//   │  (fixed width)│  (tabbed, fills remaining space)  │
//   └───────────────┴──────────────────────────────────┘
// ----------------------------------------------------------------------------
class MainComponent : public juce::Component,
                      public ConnectionManager::Listener,
                      private juce::Timer
{
public:
    MainComponent();
    ~MainComponent() override;

    void resized() override;
    void paint(juce::Graphics&) override;

    // ConnectionManager::Listener
    void connectionStatusChanged(ConnectionManager::Status newStatus) override;
    void midiMessageReceived(const juce::MidiMessage& msg) override;

private:
    void onConnectClicked(const juce::String& keyboardInputId,
                          const juce::String& inputId,
                          const juce::String& outputId,
                          int deviceId);
    void onDisconnectClicked();
    void onSynthChanged(SynthProfile* profile);
    void onParameterChanged(int paramId, int value);
    void onPresetLoaded(const Preset& preset);
    void sendParameterChange(int paramId, int value);
    void requestDump();
    void clearAllMidiLearn();
    void mouseUp(const juce::MouseEvent& event) override;

    // Called from parameterPanel.onLearnClicked.
    // pid >= 0  → assign pending CC to that param
    // pid < 0   → clear assignment for param (-pid - 1)
    void onLearnParamClicked(int pid);

    // Update the learn toggle button label to reflect current learn state.
    void refreshLearnButton();
    void timerCallback() override; // juce::Timer — debounced CZ-101 tone send

    // -- Subsystems --
    ConnectionManager connectionManager;
    MidiLearnManager  midiLearnManager;
    BundleManager     bundleManager;
    PresetManager     presetManager;
    SynthProfile*     currentProfile  = nullptr;
    int               currentDeviceId = 0;

    // Tracks the current patch state so presets can capture it and
    // loaded presets can diff-send only changed parameters.
    std::map<int,int> currentParamValues;


    // -- UI --
    ConnectionPanel  connectionPanel  { connectionManager };
    ParameterPanel   parameterPanel;
    PresetPanel      presetPanel      { presetManager, bundleManager };
    MidiMonitorPanel midiMonitor;

    juce::TextButton learnToggle   { "midi learn" };
    juce::TextButton monitorToggle { "midi log" };
    bool             monitorVisible = false;
    bool             czEditBufferLoaded     = false;
    bool             czPrimingNoticeShown   = false;
    bool             czSendPending          = false;
    int              presetSendGeneration   = 0;
    int              globalSendGeneration   = 0;

    static constexpr int CONNECTION_PANEL_H = 62;
    static constexpr int PRESET_PANEL_W     = 224;
    static constexpr int MONITOR_PANEL_H    = 176;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
