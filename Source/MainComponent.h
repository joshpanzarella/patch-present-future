#pragma once

#include <JuceHeader.h>
#include "BundleManager.h"
#include "ConnectionManager.h"
#include "MidiLearnManager.h"
#include "PresetManager.h"
#include "SynthProfile.h"
#include "UI/ConnectionPanel.h"
#include "UI/PatchBaseLookAndFeel.h"
#include "UI/ParameterPanel.h"
#include "UI/PresetPanel.h"
#include "UI/MidiMonitorPanel.h"
#include <map>

class PresetResizeHandle : public juce::Component
{
public:
    std::function<void()> onDragStarted;
    std::function<void(int totalDeltaX)> onDragged;

    PresetResizeHandle()
    {
        setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
    }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();
        const auto centreX = bounds.getCentreX();
        const auto accent = juce::Colour(PatchBaseLookAndFeel::activeTheme.cardDivider);
        g.setColour(accent.darker(0.6f).withAlpha(0.36f));
        g.drawLine(centreX + 1.0f, bounds.getY() + 10.0f, centreX + 1.0f, bounds.getBottom() - 10.0f, 1.0f);
        g.setColour(accent.withAlpha(0.92f));
        g.drawLine(centreX, bounds.getY() + 10.0f, centreX, bounds.getBottom() - 10.0f, 1.0f);
    }

    void mouseDown(const juce::MouseEvent& event) override
    {
        dragStartX = event.getScreenX();
        if (onDragStarted)
            onDragStarted();
    }

    void mouseDrag(const juce::MouseEvent& event) override
    {
        if (onDragged)
            onDragged(event.getScreenX() - dragStartX);
    }

private:
    int dragStartX = 0;
};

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
    void fitWindowToControls();
    void clearAllMidiLearn();
    void refreshInteractionState();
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
    PresetResizeHandle presetResizeHandle;
    MidiMonitorPanel midiMonitor;

    juce::TextButton learnToggle   { "midi learn" };
    juce::TextButton monitorToggle { "midi log" };
    bool             monitorVisible = false;
    bool             czEditBufferLoaded     = false;
    bool             czPrimingNoticeShown   = false;
    bool             czSendPending          = false;
    int              presetSendGeneration   = 0;
    int              globalSendGeneration   = 0;
    int              presetPanelWidth       = 224;
    int              presetPanelWidthAtDragStart = 224;

    static constexpr int CONNECTION_PANEL_H          = 62;
    static constexpr int MONITOR_PANEL_H             = 176;
    static constexpr int PRESET_PANEL_MIN_W          = 180;
    static constexpr int PRESET_PANEL_MAX_W          = 420;
    static constexpr int PRESET_RESIZER_W            = 8;
    static constexpr int KIWI_GLOBAL_DEBOUNCE_MS     = 90;  // coalesce rapid Kiwi global SysEx writes
    static constexpr int CZ101_TONE_DEBOUNCE_MS      = 80;  // rate-limit CZ-101 tone dumps
    static constexpr int PRESET_SEND_INITIAL_DELAY_MS = 20; // first param fires after this offset
    static constexpr int PRESET_SEND_STEP_MS          = 10; // spacing between successive param sends

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
