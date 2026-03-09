#include "MainComponent.h"
#include "Synths/Prophet10.h"
#include "Synths/CZ101.h"
#include "Synths/JX3P.h"
#include "UI/PatchBaseLookAndFeel.h"
#include <algorithm>

// ----------------------------------------------------------------------------
MainComponent::MainComponent()
{
    setSize(1100, 720);

    // Wire up ConnectionPanel callbacks
    connectionPanel.onConnectClicked    = [this](auto& kbd, auto& in, auto& out, int devId)
    {
        onConnectClicked(kbd, in, out, devId);
    };
    connectionPanel.onDisconnectClicked = [this]() { onDisconnectClicked(); };
    connectionPanel.onSynthChanged      = [this](SynthProfile* p) { onSynthChanged(p); };

    // Wire up ParameterPanel
    parameterPanel.onParameterChanged = [this](int pid, int val)
    {
        onParameterChanged(pid, val);
    };
    parameterPanel.onLearnClicked = [this](int pid)
    {
        onLearnParamClicked(pid);
    };

    // Wire up PresetPanel
    presetPanel.onPresetLoaded = [this](const Preset& p) { onPresetLoaded(p); };
    presetPanel.getCurrentParameters = [this]() -> std::map<int,int>
    {
        return currentParamValues;
    };
    presetPanel.getCurrentMidiMappings = [this]() -> std::map<int,int>
    {
        return midiLearnManager.getParamMappings();
    };

    connectionManager.addListener(this);
    connectionManager.setMessageLoggingEnabled(false);

    // Wire MIDI monitor
    connectionManager.onMessageLogged = [this](const juce::MidiMessage& msg, bool outgoing)
    {
        if (!monitorVisible)
            return;
        midiMonitor.logMessage(msg, outgoing);
    };

    learnToggle.setClickingTogglesState(true);
    learnToggle.setTooltip("left click to learn, right click for midi learn options");
    learnToggle.addMouseListener(this, false);
    learnToggle.onClick = [this]()
    {
        if (learnToggle.getToggleState())
        {
            midiLearnManager.startLearning();
            parameterPanel.setLearnMode(true);
        }
        else
        {
            midiLearnManager.stopLearning();
            parameterPanel.setLearnMode(false);
        }
        refreshLearnButton();
    };

    monitorToggle.setClickingTogglesState(true);
    monitorToggle.onClick = [this]()
    {
        monitorVisible = monitorToggle.getToggleState();
        connectionManager.setMessageLoggingEnabled(monitorVisible);
        midiMonitor.setActive(monitorVisible);
        resized();
    };

    addAndMakeVisible(connectionPanel);
    addAndMakeVisible(parameterPanel);
    addAndMakeVisible(presetPanel);
    addAndMakeVisible(learnToggle);
    addAndMakeVisible(monitorToggle);
    addAndMakeVisible(midiMonitor);
    monitorVisible = false;
    monitorToggle.setToggleState(false, juce::dontSendNotification);
    connectionManager.setMessageLoggingEnabled(false);
    midiMonitor.setActive(false);

    // Start with the first synth profile already selected in the combo box
    onSynthChanged(connectionPanel.getSelectedProfile());

    // Tabs are always browseable; only the controls themselves start disabled.
    parameterPanel.setControlsEnabled(false);
    presetPanel.setConnected(false);
    resized();

}

MainComponent::~MainComponent()
{
    connectionManager.onMessageLogged = nullptr;
    connectionManager.removeListener(this);
    stopTimer();
}

// ----------------------------------------------------------------------------
void MainComponent::resized()
{
    auto area = getLocalBounds();
    area.removeFromTop(10);

    // Connection bar (top)
    auto topBar = area.removeFromTop(CONNECTION_PANEL_H);
    constexpr int topToggleWidth = 92;
    constexpr int topToggleHeight = 22;
    constexpr int topToggleGap = 4;
    constexpr int connectionInsetY = 8;
    constexpr int connectionLabelH = 15;
    constexpr int connectionCtrlH = 26;
    auto toggleColumn = topBar.removeFromRight(topToggleWidth);
    const int totalToggleHeight = topToggleHeight * 2 + topToggleGap;
    const int connectionCtrlCentreY = toggleColumn.getY()
                                    + connectionInsetY
                                    + connectionLabelH
                                    + connectionCtrlH / 2;
    const int toggleStartY = connectionCtrlCentreY - totalToggleHeight / 2;
    learnToggle.setBounds(toggleColumn.getX(), toggleStartY, topToggleWidth, topToggleHeight);
    monitorToggle.setBounds(toggleColumn.getX(), toggleStartY + topToggleHeight + topToggleGap,
                            topToggleWidth, topToggleHeight);
    connectionPanel.setBounds(topBar);

    // MIDI monitor (bottom, when visible)
    if (monitorVisible)
    {
        midiMonitor.setVisible(true);
        midiMonitor.setBounds(area.removeFromBottom(MONITOR_PANEL_H));
    }
    else
    {
        midiMonitor.setVisible(false);
        midiMonitor.setBounds({});
    }

    // Main content
    presetPanel.setBounds(area.removeFromLeft(PRESET_PANEL_W));
    parameterPanel.setBounds(area);
}

void MainComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(PatchBaseLookAndFeel::COL_BG));
}

// ----------------------------------------------------------------------------
// Connect / Disconnect
// ----------------------------------------------------------------------------
void MainComponent::onConnectClicked(const juce::String& keyboardInputId,
                                     const juce::String& inputId,
                                     const juce::String& outputId,
                                     int deviceId)
{
    currentDeviceId = deviceId;
    czEditBufferLoaded = false;
    czPrimingNoticeShown = false;
    connectionManager.setKeyboardOutputChannel(currentDeviceId + 1);

    if (!connectionManager.connect(inputId, outputId))
    {
        juce::AlertWindow::showMessageBoxAsync(
            juce::AlertWindow::WarningIcon, "connection failed",
            "could not open the selected midi devices.\n"
            "check your connections and try again.", "ok");
        return;
    }

    connectionManager.connectKeyboard(keyboardInputId);
}

void MainComponent::onDisconnectClicked()
{
    czEditBufferLoaded = false;
    czPrimingNoticeShown = false;
    czSendPending = false;
    ++presetSendGeneration;
    ++globalSendGeneration;
    stopTimer();
    connectionManager.disconnect();
}

// ----------------------------------------------------------------------------
// Synth profile changed (from connection panel combo)
// ----------------------------------------------------------------------------
void MainComponent::onSynthChanged(SynthProfile* profile)
{
    ++globalSendGeneration;
    czPrimingNoticeShown = false;

    // Persist mappings for the outgoing synth before switching.
    if (currentProfile != nullptr)
        midiLearnManager.save(currentProfile->getName());

    currentProfile = profile;

    PatchBaseLookAndFeel::setThemeForSynth(profile != nullptr ? profile->getName() : juce::String{});
    connectionPanel.repaint();
    presetPanel.repaint();
    parameterPanel.rebuildForProfile(profile);
    parameterPanel.repaint();
    repaint();

    if (profile != nullptr)
    {
        currentParamValues = profile->getDefaults();
        presetPanel.setSynth(profile->getName());
        midiLearnManager.load(profile->getName());
        parameterPanel.setMidiMappings(midiLearnManager.getParamMappings());

        // Profile defaults seed the UI only; hardware state is pulled separately.
        czEditBufferLoaded = false;
    }
    else
    {
        czEditBufferLoaded = false;
        currentParamValues.clear();
        midiLearnManager.clearAll();
    }

    // Re-apply learn mode to freshly built controls.
    parameterPanel.setLearnMode(midiLearnManager.isLearning());

    if (profile != nullptr && connectionManager.isConnected() && !connectionManager.isSimulatorMode())
    {
        const auto safeThis = juce::Component::SafePointer<MainComponent>(this);
        juce::MessageManager::callAsync([safeThis]()
        {
            if (safeThis == nullptr) return;
            if (!safeThis->connectionManager.isConnected()) return;
            if (safeThis->currentProfile == nullptr) return;
            if (safeThis->connectionManager.isSimulatorMode()) return;
            safeThis->requestDump();
        });
    }
}

void MainComponent::onLearnParamClicked(int pid)
{
    if (pid >= 0)
    {
        // Positive pid → assign the pending CC.
        midiLearnManager.assignPending(pid);
    }
    else
    {
        // Negative sentinel from right-click → clear that param's assignment.
        const int realParamId = -pid - 1;
        midiLearnManager.clearParam(realParamId);
    }

    // Push updated indicators and persist.
    parameterPanel.setMidiMappings(midiLearnManager.getParamMappings());
    if (currentProfile != nullptr)
        midiLearnManager.save(currentProfile->getName());

    refreshLearnButton();
}

void MainComponent::clearAllMidiLearn()
{
    midiLearnManager.stopLearning();
    midiLearnManager.clearAll();
    parameterPanel.setLearnMode(false);
    parameterPanel.setMidiMappings(midiLearnManager.getParamMappings());
    if (currentProfile != nullptr)
        midiLearnManager.save(currentProfile->getName());
    refreshLearnButton();
}

void MainComponent::mouseUp(const juce::MouseEvent& event)
{
    if (event.eventComponent != &learnToggle || !event.mods.isPopupMenu())
        return;

    juce::PopupMenu menu;
    menu.addItem(1, "clear all midi learn", !midiLearnManager.getParamMappings().empty());
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&learnToggle),
                       [safeThis = juce::Component::SafePointer<MainComponent>(this)](int result)
    {
        if (safeThis == nullptr) return;
        if (result == 1)
            safeThis->clearAllMidiLearn();
    });
}

void MainComponent::refreshLearnButton()
{
    switch (midiLearnManager.getState())
    {
        case MidiLearnManager::State::Idle:
            learnToggle.setButtonText("midi learn");
            learnToggle.setToggleState(false, juce::dontSendNotification);
            break;
        case MidiLearnManager::State::WaitingForCC:
            learnToggle.setButtonText("move knob");
            learnToggle.setToggleState(true, juce::dontSendNotification);
            break;
        case MidiLearnManager::State::WaitingForParam:
            learnToggle.setButtonText("cc " + juce::String(midiLearnManager.getPendingCC()) + " -> param");
            learnToggle.setToggleState(true, juce::dontSendNotification);
            break;
    }
}

// ----------------------------------------------------------------------------
// Connection status listener
// ----------------------------------------------------------------------------
void MainComponent::connectionStatusChanged(ConnectionManager::Status newStatus)
{
    const bool connected = (newStatus == ConnectionManager::Status::Connected);
    ++globalSendGeneration;
    ++presetSendGeneration;

    parameterPanel.setControlsEnabled(connected);
    presetPanel.setConnected(connected);

    if (connected)
    {
        // Defer post-connect traffic until connect() fully unwinds.
        const auto safeThis = juce::Component::SafePointer<MainComponent>(this);
        juce::MessageManager::callAsync([safeThis]()
        {
            if (safeThis == nullptr) return;
            if (!safeThis->connectionManager.isConnected()) return;

            if (safeThis->connectionManager.isSimulatorMode())
            {
                auto snapshot = safeThis->currentParamValues;
                for (const auto& [paramId, value] : snapshot)
                    safeThis->sendParameterChange(paramId, value);
                return;
            }

            // Real hardware is pull-synchronised to avoid overwriting the live patch.
            safeThis->requestDump();
        });
    }
}

// ----------------------------------------------------------------------------
// Incoming MIDI from synth
// ----------------------------------------------------------------------------
void MainComponent::midiMessageReceived(const juce::MidiMessage& msg)
{
    // MIDI learn: capture the first incoming CC when waiting for one.
    if (msg.isController() && midiLearnManager.getState() == MidiLearnManager::State::WaitingForCC)
    {
        if (midiLearnManager.handleIncomingCC(msg.getControllerNumber()))
            refreshLearnButton();
        return;
    }

    // Apply any existing CC→param mappings regardless of learn mode.
    if (msg.isController() && currentProfile != nullptr)
    {
        const int paramId = midiLearnManager.getParamForCC(msg.getControllerNumber());
        if (paramId >= 0)
        {
            const auto& params = currentProfile->getParameters();
            auto it = std::find_if(params.begin(), params.end(),
                                   [paramId](const ParameterDef& d) { return d.id == paramId; });
            if (it != params.end())
            {
                const int val = juce::jmap(msg.getControllerValue(), 0, 127,
                                           it->minValue, it->maxValue);
                currentParamValues[paramId] = val;
                sendParameterChange(paramId, val);
                parameterPanel.updateParameter(paramId, val);
            }
        }
    }

    if (currentProfile == nullptr) return;

    // Handle our proprietary NRPN wrapper for the Prophet-10
    if (auto* p10 = dynamic_cast<Prophet10Profile*>(currentProfile))
    {
        // If it's actually a SysEx wrapper we sent, ignore the echo.
        if (p10->isSysExForThisSynth(msg) && msg.isSysEx())
        {
            const auto updated = p10->parseSysEx(msg);
            for (const auto& [id, val] : updated)
                currentParamValues[id] = val;
            parameterPanel.updateParameters(updated);
            return;
        }
    }

    if (!currentProfile->isSysExForThisSynth(msg)) return;

    const auto updated = currentProfile->parseSysEx(msg);
    if (updated.empty()) return;

    if (dynamic_cast<CZ101Profile*>(currentProfile) != nullptr)
        czEditBufferLoaded = true;

    for (const auto& [id, val] : updated)
        currentParamValues[id] = val;

    parameterPanel.updateParameters(updated);
}

// ----------------------------------------------------------------------------
// User moved a UI control — send to synth
// ----------------------------------------------------------------------------
void MainComponent::onParameterChanged(int paramId, int value)
{
    currentParamValues[paramId] = value;

    if (dynamic_cast<JX3PProfile*>(currentProfile) != nullptr)
    {
        if (paramId == 0x3009)
        {
            // Master Tune is handled as a live CC on the Kiwi. Avoid following
            // it with a stored global write, which can leave the synth
            // ignoring subsequent tune changes until reinitialised.
            sendParameterChange(paramId, value);
            return;
        }

        if (paramId >= 0x3000 && paramId <= 0x30FF)
        {
            // Kiwi global SysEx writes are sensitive to rapid knob drags.
            // Coalesce them so the synth sees the final settled value.
            const int generation = ++globalSendGeneration;
            const auto safeThis = juce::Component::SafePointer<MainComponent>(this);
            juce::Timer::callAfterDelay(90, [safeThis, generation, paramId]()
            {
                if (safeThis == nullptr) return;
                if (!safeThis->connectionManager.isConnected()) return;
                if (generation != safeThis->globalSendGeneration) return;

                auto it = safeThis->currentParamValues.find(paramId);
                if (it == safeThis->currentParamValues.end()) return;
                safeThis->sendParameterChange(paramId, it->second);
            });
            return;
        }
    }

    sendParameterChange(paramId, value);
}

void MainComponent::sendParameterChange(int paramId, int value)
{
    if (!connectionManager.isConnected() || currentProfile == nullptr) return;

    // Prophet-10 uses NRPN — send the four CC messages from the NRPN buffer.
    if (auto* p10 = dynamic_cast<Prophet10Profile*>(currentProfile))
    {
        const int midiChannel = currentDeviceId + 1;
        auto buf = p10->buildNRPN(paramId, value, midiChannel);
        for (const auto meta : buf)
            connectionManager.sendMessage(meta.getMessage());
        return;
    }

    // CZ-101 requires a full patch re-send for every parameter change.
    if (dynamic_cast<CZ101Profile*>(currentProfile) != nullptr)
    {
        if (!czEditBufferLoaded)
        {
            if (!czPrimingNoticeShown)
            {
                czPrimingNoticeShown = true;
                juce::AlertWindow::showMessageBoxAsync(
                    juce::AlertWindow::InfoIcon,
                    "cz-101 needs a starting patch",
                    "this cz setup is output-only, so patch present future cannot read the current patch back from the synth.\n\n"
                    "load or send a cz preset from patch present future first, then parameter edits will work from that known state.",
                    "ok");
            }
            return;
        }

        // Rate-limit: CZ-101 buffer overflows ("MIDI Data is full") if tone dumps
        // arrive faster than ~100 bytes/sec. Coalesce rapid changes into one send.
        czSendPending = true;
        startTimer(80);
        return;
    }

    // All other synths: standard SysEx parameter change
    const auto msg = currentProfile->buildParameterChange(paramId, value, currentDeviceId);
    connectionManager.sendMessage(msg);
}

void MainComponent::timerCallback()
{
    stopTimer();
    if (!czSendPending) return;
    czSendPending = false;

    if (auto* cz = dynamic_cast<CZ101Profile*>(currentProfile))
        connectionManager.sendMessage(cz->buildToneSend(currentParamValues, 0x60, currentDeviceId));
}

void MainComponent::requestDump()
{
    if (!connectionManager.isConnected() || currentProfile == nullptr) return;
    connectionManager.sendMessage(currentProfile->buildDumpRequest(currentDeviceId));
    // Also request global settings for the Kiwi-3P (stored separately from tone data)
    if (auto* jx3p = dynamic_cast<JX3PProfile*>(currentProfile))
        connectionManager.sendMessage(jx3p->buildGlobalDumpRequest());
}

// ----------------------------------------------------------------------------
// Preset loaded — send all parameters to synth
// ----------------------------------------------------------------------------
void MainComponent::onPresetLoaded(const Preset& preset)
{
    if (currentProfile == nullptr) return;
    if (preset.synthName != currentProfile->getName()) return;

    ++presetSendGeneration;
    currentParamValues = preset.parameters;
    parameterPanel.updateParameters(preset.parameters);

    if (preset.midiMappings.has_value())
    {
        midiLearnManager.setMappings(*preset.midiMappings);
        parameterPanel.setMidiMappings(midiLearnManager.getParamMappings());
        midiLearnManager.save(currentProfile->getName());
        refreshLearnButton();
    }

    if (!connectionManager.isConnected()) return;

    if (auto* jx3p = dynamic_cast<JX3PProfile*>(currentProfile))
    {
        // Kiwi-3P presets are safest as a single tone edit-buffer dump.
        // This restores the full tone, matrix, and LFO sync state without
        // touching the synth's global MIDI settings.
        connectionManager.sendMessage(jx3p->buildToneEditBufferDump(preset.parameters, preset.name));
        return;
    }

    if (auto* cz = dynamic_cast<CZ101Profile*>(currentProfile))
    {
        czEditBufferLoaded = true;
        czPrimingNoticeShown = false;
        connectionManager.sendMessage(cz->buildToneSend(preset.parameters, 0x60, currentDeviceId));
        return;
    }

    const int generation = presetSendGeneration;

    // Only send CC-addressable tone params (id < 0x1000).
    //
    // SysEx $0E params (matrix routing 0x1000+, LFO sync 0x2000+) and global
    // settings (0x3000+) are intentionally skipped:
    //   - Matrix routing / LFO sync $0E writes cause the Kiwi to stop accepting
    //     CC messages for the remainder of the session (firmware behaviour).
    //   - Global params change MIDI channel / CC-accept mode, which breaks all
    //     subsequent communication.
    //
    // All core tone parameters (DCO, VCF, VCA, ENV, voice mode, arp, chorus,
    // etc.) are CC-addressable and are fully restored by this loop.
    int delay = 20;  // small initial offset so no lambda fires at t=0

    for (const auto& kv : preset.parameters)
    {
        if (kv.first >= 0x1000) continue;  // skip SysEx-only and global params

        const int id  = kv.first;
        const int val = kv.second;
        const auto safeThis = juce::Component::SafePointer<MainComponent>(this);
        juce::Timer::callAfterDelay(delay, [safeThis, generation, id, val]()
        {
            if (safeThis == nullptr) return;
            if (!safeThis->connectionManager.isConnected()) return;
            if (generation != safeThis->presetSendGeneration) return;
            safeThis->sendParameterChange(id, val);
        });
        delay += 10;
    }
}
