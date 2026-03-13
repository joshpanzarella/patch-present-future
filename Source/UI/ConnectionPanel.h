#pragma once

#include <JuceHeader.h>
#include "../ConnectionManager.h"
#include "../SynthProfile.h"

// ----------------------------------------------------------------------------
// ConnectionPanel
// The always-visible top bar showing MIDI device selectors, synth model picker,
// Connect/Disconnect button, and a connection status indicator.
// ----------------------------------------------------------------------------
class ConnectionPanel : public juce::Component,
                        public ConnectionManager::Listener,
                        private juce::Timer
{
public:
    // Fired when the user clicks Connect / Disconnect.
    std::function<void(const juce::String& keyboardInputId,
                       const juce::String& inputId,
                       const juce::String& outputId,
                       int                 deviceId)> onConnectClicked;
    std::function<void()>                              onDisconnectClicked;

    // Fired when the synth model selection changes.
    std::function<void(SynthProfile*)>                 onSynthChanged;

    explicit ConnectionPanel(ConnectionManager& connectionManager);
    ~ConnectionPanel() override;

    void resized() override;
    void paint(juce::Graphics&) override;
    void paintOverChildren(juce::Graphics&) override;

    // Called by MainComponent after a reconnect to refresh device lists.
    void refreshDeviceLists();
    void refreshSynthProfiles();

    // ConnectionManager::Listener
    void connectionStatusChanged(ConnectionManager::Status newStatus) override;
    void midiMessageReceived(const juce::MidiMessage&) override {}  // not used here

    SynthProfile* getSelectedProfile() const;
    int           getSelectedDeviceId() const;

private:
    void timerCallback() override;

    ConnectionManager& connectionManager;

    juce::Label    keyboardLabel, inputLabel,  outputLabel, synthLabel, deviceIdLabel;
    juce::ComboBox keyboardCombo, inputCombo,  outputCombo, synthCombo;
    juce::Slider   deviceIdSpinner;
    juce::TextButton connectButton  { "Connect" };
    juce::TextButton refreshButton  { "Refresh" };

    // Status indicator
    juce::Label statusLabel;
    bool        connected = false;
    juce::String connectionSummary;

    void buildSynthCombo();
    void refreshTransportUi();
    void updateStatus(bool isConnected, const juce::String& detail = {});
    juce::String buildConnectionSummary() const;

    static constexpr int STATUS_TEXT_TIMEOUT_MS = 1000;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ConnectionPanel)
};
