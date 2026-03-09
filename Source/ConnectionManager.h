#pragma once

#include <JuceHeader.h>
#include <memory>
#include <atomic>
#include <mutex>

// ----------------------------------------------------------------------------
// ConnectionManager
// Manages a single MIDI input + output pair used to communicate with a synth.
// Incoming messages are dispatched to listeners on the message thread.
// ----------------------------------------------------------------------------
class ConnectionManager : public juce::MidiInputCallback
{
public:
    enum class Status { Disconnected, Connected };

    class Listener
    {
    public:
        virtual ~Listener() = default;
        virtual void connectionStatusChanged(Status newStatus) = 0;
        virtual void midiMessageReceived(const juce::MidiMessage& msg) = 0;
    };

    ConnectionManager();
    ~ConnectionManager() override;

    // Device enumeration — returns human-readable names.
    // Use getInputDeviceIdForName() / getOutputDeviceIdForName() to get the
    // identifier string needed by connect().
    juce::StringArray getAvailableInputNames()  const;
    juce::StringArray getAvailableOutputNames() const;
    juce::String      getInputDeviceIdForName(const juce::String& name)  const;
    juce::String      getOutputDeviceIdForName(const juce::String& name) const;

    // Open the named devices. Returns true on success.
    bool connect(const juce::String& inputDeviceId,
                 const juce::String& outputDeviceId);
    void disconnect();

    // Optional second MIDI input for a keyboard controller.
    // Note/performance messages arriving here are forwarded directly to the
    // synth output (MIDI thru) without going through the listener chain.
    // Pass an empty string to disconnect only the keyboard input.
    bool connectKeyboard(const juce::String& keyboardDeviceId);
    void disconnectKeyboard();

    Status       getStatus()           const noexcept { return status.load(); }
    bool         isConnected()         const noexcept { return status.load() == Status::Connected; }
    bool         isSimulatorMode()     const noexcept { return simulatorMode; }
    juce::String getConnectedInputName()  const;
    juce::String getConnectedKeyboardName() const;
    juce::String getConnectedOutputName() const;
    void         setKeyboardOutputChannel(int midiChannel) noexcept
    {
        keyboardOutputChannel.store(juce::jlimit(1, 16, midiChannel));
    }

    // The output device name that enables simulator (loopback) mode.
    // Select this as the MIDI output to test without hardware.
    static const juce::String kSimulatorName;

    // Send a message immediately. No-op if not connected.
    void sendMessage(const juce::MidiMessage& msg);

    // Optional callback — fired on the message thread for every message
    // sent (outgoing=true) or received (outgoing=false).  Used by the MIDI
    // monitor panel.
    std::function<void(const juce::MidiMessage&, bool outgoing)> onMessageLogged;
    void setMessageLoggingEnabled(bool enabled) noexcept { messageLoggingEnabled.store(enabled); }

    void addListener(Listener* l)    { listeners.add(l); }
    void removeListener(Listener* l) { listeners.remove(l); }

private:
    static bool shouldForwardKeyboardController(int controllerNumber) noexcept;

    // MidiInputCallback — runs on MIDI thread
    void handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage&) override;

    std::unique_ptr<juce::MidiInput>  midiInput;
    std::unique_ptr<juce::MidiInput>  keyboardInput;
    std::unique_ptr<juce::MidiOutput> midiOutput;
    bool simulatorMode = false;

    std::atomic<Status> status { Status::Disconnected };
    std::atomic<bool>   active { false };
    std::atomic<bool>   messageLoggingEnabled { false };
    std::atomic<int>    keyboardOutputChannel { 1 };
    mutable std::mutex  midiOutputMutex;

    juce::ListenerList<Listener> listeners;

    // Lock-free outgoing MIDI queue drained by a background thread.
    // Keeps sendMessageNow() off the message thread so UI stays responsive.
    static constexpr int kOutFifoSize = 256;
    juce::AbstractFifo             outFifo  { kOutFifoSize };
    juce::MidiMessage              outBuffer[kOutFifoSize];

    struct SenderThread : public juce::Thread
    {
        ConnectionManager& owner;
        explicit SenderThread(ConnectionManager& o)
            : juce::Thread("MIDI Out"), owner(o) {}
        void run() override;
    } senderThread { *this };

    JUCE_DECLARE_WEAK_REFERENCEABLE(ConnectionManager)

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ConnectionManager)
};
