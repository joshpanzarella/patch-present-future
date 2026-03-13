#include "MainComponent.h"
#include "AppIdentity.h"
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
    parameterPanel.onRequestFitWindow = [this]()
    {
        fitWindowToControls();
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
    presetPanel.onDefinitionsChanged = [this]()
    {
        auto previousName = currentProfile != nullptr ? currentProfile->getName() : juce::String{};
        SynthProfileRegistry::getInstance().reloadExternalDefinitions();
        connectionPanel.refreshSynthProfiles();

        if (previousName.isNotEmpty())
            onSynthChanged(SynthProfileRegistry::getInstance().getProfile(previousName));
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
            midiLearnManager.startLearning();
        else
            midiLearnManager.stopLearning();

        refreshLearnButton();
        parameterPanel.setLearnMode(learnToggle.getToggleState());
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
    addAndMakeVisible(presetResizeHandle);
    addAndMakeVisible(learnToggle);
    addAndMakeVisible(monitorToggle);
    addAndMakeVisible(midiMonitor);
    monitorVisible = false;
    monitorToggle.setToggleState(false, juce::dontSendNotification);
    connectionManager.setMessageLoggingEnabled(false);
    midiMonitor.setActive(false);
    presetResizeHandle.onDragStarted = [this]()
    {
        presetPanelWidthAtDragStart = presetPanelWidth;
    };
    presetResizeHandle.onDragged = [this](int deltaX)
    {
        const int maxWidth = juce::jmin(PRESET_PANEL_MAX_W, getWidth() - 360);
        presetPanelWidth = juce::jlimit(PRESET_PANEL_MIN_W, juce::jmax(PRESET_PANEL_MIN_W, maxWidth),
                                        presetPanelWidthAtDragStart + deltaX);
        resized();
    };

    // Start with the first synth profile already selected in the combo box
    onSynthChanged(connectionPanel.getSelectedProfile());

    // Tabs are always browseable; only the controls themselves start disabled.
    refreshInteractionState();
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
    auto area = getLocalBounds().reduced(5, 5);

    // Connection bar (top)
    auto topBar = area.removeFromTop(CONNECTION_PANEL_H);
    constexpr int topBarGap = 8;
    constexpr int topToggleWidth = 104;
    constexpr int topToggleGap = 4;
    constexpr int connectionInsetY = 8;
    auto toggleColumn = topBar.removeFromRight(topToggleWidth);
    topBar.removeFromRight(topBarGap);
    auto toggleArea = toggleColumn.reduced(0, connectionInsetY);
    const int topToggleHeight = (toggleArea.getHeight() - topToggleGap) / 2;
    learnToggle.setBounds(toggleArea.removeFromTop(topToggleHeight));
    toggleArea.removeFromTop(topToggleGap);
    monitorToggle.setBounds(toggleArea);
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
    const int maxPresetWidth = juce::jmin(PRESET_PANEL_MAX_W, area.getWidth() - 360);
    presetPanelWidth = juce::jlimit(PRESET_PANEL_MIN_W, juce::jmax(PRESET_PANEL_MIN_W, maxPresetWidth),
                                    presetPanelWidth);
    auto presetArea = area.removeFromLeft(presetPanelWidth);
    presetPanel.setBounds(presetArea);
    presetResizeHandle.setBounds(area.removeFromLeft(PRESET_RESIZER_W));
    parameterPanel.setBounds(area);
}

void MainComponent::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    if (PatchBaseLookAndFeel::debugLayerOverlayEnabled())
    {
        g.fillAll(PatchBaseLookAndFeel::getDebugLayerColour(PatchBaseLookAndFeel::DebugLayer::appShell));
        PatchBaseLookAndFeel::drawDebugLayerLabel(g, bounds, PatchBaseLookAndFeel::DebugLayer::appShell);
        return;
    }

    g.fillAll(juce::Colour(PatchBaseLookAndFeel::activeTheme.pageBg).darker(0.4f));
}

// ----------------------------------------------------------------------------
// Connect / Disconnect
// ----------------------------------------------------------------------------
void MainComponent::onConnectClicked(const juce::String& keyboardInputId,
                                     const juce::String& inputId,
                                     const juce::String& outputId,
                                     int deviceId)
{
    if (currentProfile != nullptr && !currentProfile->hasTransportAdapter())
    {
        juce::AlertWindow::showMessageBoxAsync(
            juce::AlertWindow::InfoIcon, "definition-only profile",
            "this instrument definition does not include a live transport adapter yet.\n"
            "you can still edit controls and save presets offline.", "ok");
        return;
    }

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
    refreshInteractionState();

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

    refreshInteractionState();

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
                for (const auto& [paramId, value] : safeThis->currentParamValues)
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
    if (currentProfile == nullptr || !currentProfile->hasTransportAdapter())
        return;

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
            juce::Timer::callAfterDelay(KIWI_GLOBAL_DEBOUNCE_MS, [safeThis, generation, paramId]()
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
    if (!connectionManager.isConnected() || currentProfile == nullptr || !currentProfile->hasTransportAdapter()) return;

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
                    "this cz setup is output-only, so " + AppIdentity::displayName() + " cannot read the current patch back from the synth.\n\n"
                    "load or send a cz preset from " + AppIdentity::displayName() + " first, then parameter edits will work from that known state.",
                    "ok");
            }
            return;
        }

        // Rate-limit: CZ-101 buffer overflows ("MIDI Data is full") if tone dumps
        // arrive faster than ~100 bytes/sec. Coalesce rapid changes into one send.
        czSendPending = true;
        startTimer(CZ101_TONE_DEBOUNCE_MS);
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
    if (!connectionManager.isConnected() || currentProfile == nullptr || !currentProfile->hasTransportAdapter()) return;
    connectionManager.sendMessage(currentProfile->buildDumpRequest(currentDeviceId));
    // Also request global settings for the Kiwi-3P (stored separately from tone data)
    if (auto* jx3p = dynamic_cast<JX3PProfile*>(currentProfile))
        connectionManager.sendMessage(jx3p->buildGlobalDumpRequest());
}

void MainComponent::fitWindowToControls()
{
    auto* window = findParentComponentOfClass<juce::DocumentWindow>();
    auto* pluginEditor = findParentComponentOfClass<juce::AudioProcessorEditor>();

    if (window == nullptr && pluginEditor == nullptr)
        return;

    const auto parentBounds = window != nullptr ? window->getBounds()
                                                : pluginEditor->getBounds();
    const auto displayArea = juce::Desktop::getInstance().getDisplays().getDisplayForRect(parentBounds);
    const auto userArea = displayArea != nullptr ? displayArea->userArea
                                                 : juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()->userArea;
    constexpr int screenMargin = 48;
    constexpr int outerHorizontalMargin = 16;
    constexpr int outerVerticalMargin = 17;

    const int maxWindowWidth = juce::jmax(800, juce::jmin(3840, userArea.getWidth() - screenMargin));
    const int maxWindowHeight = juce::jmax(500, juce::jmin(2160, userArea.getHeight() - screenMargin));
    const int maxParameterPanelWidth = juce::jmax(240, maxWindowWidth
                                                       - outerHorizontalMargin
                                                       - presetPanelWidth
                                                       - PRESET_RESIZER_W);
    const int maxParameterPanelHeight = juce::jmax(220, maxWindowHeight
                                                        - outerVerticalMargin
                                                        - CONNECTION_PANEL_H
                                                        - (monitorVisible ? MONITOR_PANEL_H : 0));
    const auto preferredParameterBounds = parameterPanel.getPreferredContentBounds(maxParameterPanelWidth,
                                                                                   maxParameterPanelHeight);

    const int targetWidth = juce::jmax(800, outerHorizontalMargin + presetPanelWidth
                                            + PRESET_RESIZER_W + preferredParameterBounds.getWidth());
    const int targetHeight = juce::jmax(500, outerVerticalMargin + CONNECTION_PANEL_H
                                             + preferredParameterBounds.getHeight()
                                             + (monitorVisible ? MONITOR_PANEL_H : 0));

    const int clampedWidth = juce::jlimit(800,
                                          maxWindowWidth,
                                          targetWidth);
    const int clampedHeight = juce::jlimit(500,
                                           maxWindowHeight,
                                           targetHeight);

    if (window != nullptr)
        window->setSize(clampedWidth, clampedHeight);
    else if (pluginEditor != nullptr)
        pluginEditor->setSize(clampedWidth, clampedHeight);
}

void MainComponent::refreshInteractionState()
{
    const bool offlineEditable = (currentProfile != nullptr && currentProfile->supportsOfflineEditing());
    const bool controlsEnabled = connectionManager.isConnected() || offlineEditable;
    parameterPanel.setControlsEnabled(controlsEnabled);
    presetPanel.setConnected(controlsEnabled);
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
    int delay = PRESET_SEND_INITIAL_DELAY_MS;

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
        delay += PRESET_SEND_STEP_MS;
    }
}
