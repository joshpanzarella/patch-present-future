#include "ConnectionManager.h"

const juce::String ConnectionManager::kSimulatorName = "--Simulator--";

bool ConnectionManager::shouldForwardKeyboardController(int controllerNumber) noexcept
{
    switch (controllerNumber)
    {
        case 1:   // Mod wheel
        case 2:   // Breath
        case 4:   // Foot controller
        case 7:   // Channel volume
        case 11:  // Expression
        case 64:  // Sustain
        case 65:  // Portamento
        case 66:  // Sostenuto
        case 67:  // Soft pedal
        case 68:  // Legato footswitch
        case 69:  // Hold 2
            return true;
        default:
            return false;
    }
}

namespace
{
void sendPanicMessages(juce::MidiOutput* midiOutput)
{
    if (midiOutput == nullptr)
        return;

    for (int channel = 1; channel <= 16; ++channel)
    {
        midiOutput->sendMessageNow(juce::MidiMessage::controllerEvent(channel, 64, 0));   // Sustain off
        midiOutput->sendMessageNow(juce::MidiMessage::controllerEvent(channel, 121, 0));  // Reset controllers
        midiOutput->sendMessageNow(juce::MidiMessage::controllerEvent(channel, 123, 0));  // All notes off
        midiOutput->sendMessageNow(juce::MidiMessage::controllerEvent(channel, 120, 0));  // All sound off
    }
}
}

ConnectionManager::ConnectionManager()  = default;
ConnectionManager::~ConnectionManager() { disconnect(); }

// ----------------------------------------------------------------------------
juce::StringArray ConnectionManager::getAvailableInputNames() const
{
    juce::StringArray names;
    for (const auto& d : juce::MidiInput::getAvailableDevices())
        names.add(d.name);
    return names;
}

juce::StringArray ConnectionManager::getAvailableOutputNames() const
{
    juce::StringArray names;
    for (const auto& d : juce::MidiOutput::getAvailableDevices())
        names.add(d.name);
    return names;
}

juce::String ConnectionManager::getInputDeviceIdForName(const juce::String& name) const
{
    for (const auto& d : juce::MidiInput::getAvailableDevices())
        if (d.name == name) return d.identifier;
    return {};
}

juce::String ConnectionManager::getOutputDeviceIdForName(const juce::String& name) const
{
    if (name == kSimulatorName) return kSimulatorName;
    for (const auto& d : juce::MidiOutput::getAvailableDevices())
        if (d.name == name) return d.identifier;
    return {};
}

// ----------------------------------------------------------------------------
bool ConnectionManager::connect(const juce::String& inputDeviceId,
                                const juce::String& outputDeviceId)
{
    disconnect();
    outFifo.reset();

    // Simulator mode: no real hardware, all output is routed to the log.
    if (outputDeviceId == kSimulatorName)
    {
        simulatorMode = true;
        active.store(true);
        status.store(Status::Connected);
        listeners.call([](Listener& l) { l.connectionStatusChanged(Status::Connected); });
        return true;
    }

    simulatorMode = false;
    midiInput  = juce::MidiInput::openDevice(inputDeviceId, this);
    midiOutput = juce::MidiOutput::openDevice(outputDeviceId);

    if (midiInput != nullptr && midiOutput != nullptr)
    {
        active.store(true);
        midiInput->start();
        senderThread.startThread(juce::Thread::Priority::high);
        status.store(Status::Connected);
        listeners.call([](Listener& l) { l.connectionStatusChanged(Status::Connected); });
        return true;
    }

    // Partial open — clean up
    active.store(false);
    midiInput.reset();
    midiOutput.reset();
    return false;
}

void ConnectionManager::disconnect()
{
    active.store(false);
    simulatorMode = false;

    disconnectKeyboard();

    // Stop the sender thread BEFORE resetting midiOutput so the thread
    // cannot call sendMessageNow() on a deleted object.
    senderThread.signalThreadShouldExit();
    senderThread.notify();
    senderThread.waitForThreadToExit(500);

    if (midiInput != nullptr)
    {
        midiInput->stop();
        midiInput.reset();
    }
    {
        std::lock_guard<std::mutex> lock(midiOutputMutex);
        sendPanicMessages(midiOutput.get());
        midiOutput.reset();
    }
    outFifo.reset();

    if (status.load() != Status::Disconnected)
    {
        status.store(Status::Disconnected);
        listeners.call([](Listener& l) { l.connectionStatusChanged(Status::Disconnected); });
    }
}

// ----------------------------------------------------------------------------
void ConnectionManager::sendMessage(const juce::MidiMessage& msg)
{
    // Log first so the monitor reflects intent order.
    if (messageLoggingEnabled.load() && onMessageLogged)
        onMessageLogged(msg, true);

    if (simulatorMode || midiOutput == nullptr) return;

    // Enqueue for the background sender thread — never blocks the message thread.
    int s1, n1, s2, n2;
    outFifo.prepareToWrite(1, s1, n1, s2, n2);
    if (n1 > 0)      { outBuffer[s1] = msg; outFifo.finishedWrite(1); }
    else if (n2 > 0) { outBuffer[s2] = msg; outFifo.finishedWrite(1); }
    else             { outFifo.finishedWrite(0); return; } // FIFO full — drop
    senderThread.notify();
}

// Runs on dedicated high-priority thread; drains the outgoing FIFO.
void ConnectionManager::SenderThread::run()
{
    while (!threadShouldExit())
    {
        wait(5); // sleep up to 5 ms; notify() wakes us immediately
        while (owner.outFifo.getNumReady() > 0 && !threadShouldExit())
        {
            int s1, n1, s2, n2;
            owner.outFifo.prepareToRead(1, s1, n1, s2, n2);
            const int idx  = (n1 > 0) ? s1 : s2;
            const int read = (n1 > 0 || n2 > 0) ? 1 : 0;
            if (read > 0)
            {
                juce::MidiMessage msg = owner.outBuffer[idx];
                owner.outFifo.finishedRead(1);
                std::lock_guard<std::mutex> lock(owner.midiOutputMutex);
                if (owner.midiOutput != nullptr)
                    owner.midiOutput->sendMessageNow(msg);
            }
            else
            {
                owner.outFifo.finishedRead(0);
            }
        }
    }
}

juce::String ConnectionManager::getConnectedInputName() const
{
    return midiInput != nullptr ? midiInput->getName() : juce::String{};
}

juce::String ConnectionManager::getConnectedOutputName() const
{
    return midiOutput != nullptr ? midiOutput->getName() : juce::String{};
}

juce::String ConnectionManager::getConnectedKeyboardName() const
{
    return keyboardInput != nullptr ? keyboardInput->getName() : juce::String{};
}

bool ConnectionManager::connectKeyboard(const juce::String& deviceId)
{
    disconnectKeyboard();
    if (deviceId.isEmpty()) return true;

    keyboardInput = juce::MidiInput::openDevice(deviceId, this);
    if (keyboardInput != nullptr)
    {
        keyboardInput->start();
        return true;
    }
    return false;
}

void ConnectionManager::disconnectKeyboard()
{
    if (keyboardInput != nullptr)
    {
        keyboardInput->stop();
        keyboardInput.reset();
    }
}

// ----------------------------------------------------------------------------
// Runs on MIDI callback thread — copy message, dispatch on message thread.
void ConnectionManager::handleIncomingMidiMessage(juce::MidiInput* source,
                                                  const juce::MidiMessage& msg)
{
    if (!active.load()) return;

    // Keyboard input: forward note/performance messages to the synth output.
    // Route through callAsync so the FIFO write happens on the message thread —
    // AbstractFifo is single-writer only, and sendMessage() is also called from
    // the message thread, so both writes must stay on the same thread.
    if (source == keyboardInput.get())
    {
        const bool shouldDispatchController = msg.isController();
        const bool shouldForward =
            msg.isNoteOnOrOff() ||
            msg.isPitchWheel() ||
            msg.isAftertouch() ||
            msg.isChannelPressure() ||
            (msg.isController() && shouldForwardKeyboardController(msg.getControllerNumber()));

        if (shouldForward)
        {
            juce::MidiMessage msgCopy(msg);
            msgCopy.setChannel(keyboardOutputChannel.load());

            {
                std::lock_guard<std::mutex> lock(midiOutputMutex);
                if (simulatorMode)
                {
                    // No hardware send in simulator mode, but still log below.
                }
                else if (midiOutput != nullptr)
                {
                    midiOutput->sendMessageNow(msgCopy);
                }
            }

            if (messageLoggingEnabled.load() && onMessageLogged)
            {
                const juce::WeakReference<ConnectionManager> safeThis(this);
                juce::MessageManager::callAsync([safeThis, msgCopy]()
                {
                    if (safeThis == nullptr) return;
                    if (!safeThis->active.load()) return;
                    if (safeThis->messageLoggingEnabled.load() && safeThis->onMessageLogged)
                        safeThis->onMessageLogged(msgCopy, true);
                });
            }
        }

        if (shouldDispatchController)
        {
            const juce::MidiMessage msgCopy(msg);
            const juce::WeakReference<ConnectionManager> safeThis(this);
            juce::MessageManager::callAsync([safeThis, msgCopy]()
            {
                if (safeThis == nullptr) return;
                if (!safeThis->active.load()) return;
                safeThis->listeners.call([&msgCopy](Listener& l) { l.midiMessageReceived(msgCopy); });
            });
        }

        return;
    }

    // Synth input: capture by value and dispatch to listeners on message thread.
    const bool shouldDispatchToListeners = msg.isController() || msg.isSysEx();
    const bool shouldLog = messageLoggingEnabled.load() && onMessageLogged != nullptr;
    if (!shouldDispatchToListeners && !shouldLog)
        return;

    const juce::MidiMessage msgCopy(msg);
    const juce::WeakReference<ConnectionManager> safeThis(this);
    juce::MessageManager::callAsync([safeThis, msgCopy, shouldDispatchToListeners]()
    {
        if (safeThis == nullptr) return;
        if (!safeThis->active.load()) return;
        if (safeThis->messageLoggingEnabled.load() && safeThis->onMessageLogged)
            safeThis->onMessageLogged(msgCopy, false);
        if (shouldDispatchToListeners)
            safeThis->listeners.call([&msgCopy](Listener& l) { l.midiMessageReceived(msgCopy); });
    });
}
