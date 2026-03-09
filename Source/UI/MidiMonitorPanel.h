#pragma once
#include <JuceHeader.h>

// ----------------------------------------------------------------------------
// MidiMonitorPanel
// Scrollable log of outgoing and incoming MIDI messages.
// Call logMessage() from the message thread.
// ----------------------------------------------------------------------------
class MidiMonitorPanel : public juce::Component
                     , private juce::Timer
{
public:
    MidiMonitorPanel();

    // Log a message. Must be called on the message thread.
    void logMessage(const juce::MidiMessage& msg, bool outgoing);
    void setActive(bool shouldBeActive);

    void resized() override;
    void paint(juce::Graphics& g) override;

private:
    static juce::String decodeMessage(const juce::MidiMessage& msg);
    static juce::String hexBytes(const juce::MidiMessage& msg);
    void timerCallback() override;

    juce::TextEditor log;
    juce::TextButton clearButton { "clear" };
    juce::String pendingText;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MidiMonitorPanel)
};
