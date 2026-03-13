#include "ConnectionPanel.h"
#include "PatchBaseLookAndFeel.h"

ConnectionPanel::ConnectionPanel(ConnectionManager& cm)
    : connectionManager(cm)
{
    auto setupLabel = [&](juce::Label& lbl, const char* text, juce::Colour colour)
    {
        lbl.setText(text, juce::dontSendNotification);
        lbl.getProperties().set("preserveCase", true);
        lbl.setFont(PatchBaseLookAndFeel::makeTrackedFont(juce::FontOptions(11.0f)));
        lbl.setColour(juce::Label::textColourId, colour);
        addAndMakeVisible(lbl);
    };

    const auto accentLabel = juce::Colour(PatchBaseLookAndFeel::COL_ACCENT);

    setupLabel(keyboardLabel, "KEYBOARD IN", accentLabel);
    setupLabel(inputLabel,    "SYNTH IN",    accentLabel);
    setupLabel(outputLabel,   "SYNTH OUT",   accentLabel);
    setupLabel(synthLabel,    "SYNTH",       accentLabel);
    setupLabel(deviceIdLabel, "MIDI CHANNEL", accentLabel);

    addAndMakeVisible(keyboardCombo);
    addAndMakeVisible(inputCombo);
    addAndMakeVisible(outputCombo);
    addAndMakeVisible(synthCombo);

    auto styleTopCombo = [](juce::ComboBox& combo)
    {
        combo.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xFF0B0D10));
        combo.setColour(juce::ComboBox::buttonColourId,     juce::Colour(0xFF060708));
        combo.setColour(juce::ComboBox::outlineColourId,    juce::Colour(PatchBaseLookAndFeel::COL_BORDER));
        combo.setColour(juce::ComboBox::textColourId,       juce::Colour(PatchBaseLookAndFeel::COL_TEXT));
        combo.setColour(juce::ComboBox::arrowColourId,      juce::Colours::white);
    };

    styleTopCombo(keyboardCombo);
    styleTopCombo(inputCombo);
    styleTopCombo(outputCombo);
    styleTopCombo(synthCombo);

    deviceIdSpinner.setSliderStyle(juce::Slider::IncDecButtons);
    deviceIdSpinner.setIncDecButtonsMode(juce::Slider::incDecButtonsNotDraggable);
    deviceIdSpinner.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 36, 22);
    deviceIdSpinner.setRange(1, 16, 1);
    deviceIdSpinner.setValue(1);
    addAndMakeVisible(deviceIdSpinner);

    connectButton.onClick = [this]()
    {
        if (connectionManager.isConnected())
        {
            if (onDisconnectClicked) onDisconnectClicked();
        }
        else
        {
            const auto kbdName    = keyboardCombo.getText();
            const auto inputName  = inputCombo.getText();
            const auto outputName = outputCombo.getText();
            const auto kbdId      = kbdName == "--none--"
                                        ? juce::String{}
                                        : connectionManager.getInputDeviceIdForName(kbdName);
            const auto inputId    = connectionManager.getInputDeviceIdForName(inputName);
            const auto outputId   = connectionManager.getOutputDeviceIdForName(outputName);

            if (onConnectClicked)
                onConnectClicked(kbdId, inputId, outputId, getSelectedDeviceId());
        }
    };
    addAndMakeVisible(connectButton);

    refreshButton.onClick = [this]() { refreshDeviceLists(); };
    addAndMakeVisible(refreshButton);

    statusLabel.setText({}, juce::dontSendNotification);
    statusLabel.setFont(PatchBaseLookAndFeel::makeTrackedFont(juce::FontOptions(11.5f)));
    statusLabel.setColour(juce::Label::textColourId,
                          juce::Colour(PatchBaseLookAndFeel::COL_DISCONNECTED));
    statusLabel.setJustificationType(juce::Justification::centredLeft);
    statusLabel.setInterceptsMouseClicks(false, false);
    addAndMakeVisible(statusLabel);

    synthCombo.onChange = [this]()
    {
        refreshTransportUi();
        if (onSynthChanged)
            onSynthChanged(getSelectedProfile());
    };

    buildSynthCombo();
    refreshDeviceLists();
    refreshTransportUi();

    connectionManager.addListener(this);
}

ConnectionPanel::~ConnectionPanel()
{
    connectionManager.removeListener(this);
}

// ----------------------------------------------------------------------------
void ConnectionPanel::refreshDeviceLists()
{
    const auto prevKbd = keyboardCombo.getText();
    const auto prevIn  = inputCombo.getText();
    const auto prevOut = outputCombo.getText();

    keyboardCombo.clear(juce::dontSendNotification);
    inputCombo.clear(juce::dontSendNotification);
    outputCombo.clear(juce::dontSendNotification);

    // Keyboard combo: first item is "--None--" so thru is optional.
    int id = 1;
    keyboardCombo.addItem("--none--", id++);
    for (const auto& name : connectionManager.getAvailableInputNames())
        keyboardCombo.addItem(name, id++);

    id = 1;
    for (const auto& name : connectionManager.getAvailableInputNames())
        inputCombo.addItem(name, id++);

    id = 1;
    for (const auto& name : connectionManager.getAvailableOutputNames())
        outputCombo.addItem(name, id++);
    outputCombo.addSeparator();
    outputCombo.addItem(ConnectionManager::kSimulatorName, id++);

    // Restore previous selections if still available.
    keyboardCombo.setText(prevKbd, juce::dontSendNotification);
    inputCombo.setText(prevIn,     juce::dontSendNotification);
    outputCombo.setText(prevOut,   juce::dontSendNotification);

    if (keyboardCombo.getSelectedId() == 0 && keyboardCombo.getNumItems() > 0)
        keyboardCombo.setSelectedItemIndex(0, juce::dontSendNotification); // "--none--"
    if (inputCombo.getSelectedId()  == 0 && inputCombo.getNumItems()  > 0)
        inputCombo.setSelectedItemIndex(0, juce::dontSendNotification);
    if (outputCombo.getSelectedId() == 0 && outputCombo.getNumItems() > 0)
        outputCombo.setSelectedItemIndex(0, juce::dontSendNotification);
}

void ConnectionPanel::buildSynthCombo()
{
    const auto previous = synthCombo.getText();
    synthCombo.clear(juce::dontSendNotification);
    const auto names = SynthProfileRegistry::getInstance().getProfileNames();
    for (int i = 0; i < names.size(); ++i)
        synthCombo.addItem(names[i], i + 1);

    if (synthCombo.getNumItems() <= 0)
        return;

    const int previousIndex = names.indexOf(previous);
    synthCombo.setSelectedItemIndex(previousIndex >= 0 ? previousIndex : 0, juce::dontSendNotification);
}

void ConnectionPanel::refreshSynthProfiles()
{
    buildSynthCombo();
    refreshTransportUi();
}

// ----------------------------------------------------------------------------
SynthProfile* ConnectionPanel::getSelectedProfile() const
{
    const auto name = synthCombo.getText();
    return SynthProfileRegistry::getInstance().getProfile(name);
}

int ConnectionPanel::getSelectedDeviceId() const
{
    return static_cast<int>(deviceIdSpinner.getValue()) - 1;
}

// ----------------------------------------------------------------------------
void ConnectionPanel::connectionStatusChanged(ConnectionManager::Status newStatus)
{
    connected = (newStatus == ConnectionManager::Status::Connected);
    updateStatus(connected, connected ? buildConnectionSummary() : juce::String{});

    connectButton.setButtonText(connected ? "disconnect" : "connect");
    refreshTransportUi();
}

void ConnectionPanel::refreshTransportUi()
{
    const auto* profile = getSelectedProfile();
    const bool hasTransport = (profile != nullptr && profile->hasTransportAdapter());

    if (connected)
    {
        keyboardCombo.setEnabled(false);
        inputCombo.setEnabled(false);
        outputCombo.setEnabled(false);
        refreshButton.setEnabled(false);
        deviceIdSpinner.setEnabled(false);
        connectButton.setEnabled(true);
        connectButton.setTooltip(connectionSummary.isNotEmpty() ? connectionSummary : "disconnect");
        return;
    }

    keyboardCombo.setEnabled(hasTransport);
    inputCombo.setEnabled(hasTransport);
    outputCombo.setEnabled(hasTransport);
    refreshButton.setEnabled(hasTransport);
    deviceIdSpinner.setEnabled(hasTransport);
    connectButton.setEnabled(hasTransport);

    if (!hasTransport && profile != nullptr)
        connectButton.setTooltip("definition-only profile: ui and presets work offline, but no live transport adapter is installed yet");
}

void ConnectionPanel::updateStatus(bool isConnected, const juce::String& detail)
{
    connectionSummary = detail;

    if (isConnected)
    {
        statusLabel.setText("connected", juce::dontSendNotification);
        statusLabel.setColour(juce::Label::textColourId,
                              juce::Colour(PatchBaseLookAndFeel::COL_CONNECTED));
    }
    else
    {
        statusLabel.setText("disconnected", juce::dontSendNotification);
        statusLabel.setColour(juce::Label::textColourId,
                              juce::Colour(PatchBaseLookAndFeel::COL_DISCONNECTED));
    }

    startTimer(STATUS_TEXT_TIMEOUT_MS);

    const auto tooltip = connectionSummary.isNotEmpty() ? connectionSummary : statusLabel.getText();
    statusLabel.setTooltip(tooltip);
    connectButton.setTooltip(tooltip);
    repaint();
}

juce::String ConnectionPanel::buildConnectionSummary() const
{
    juce::StringArray lines;

    const auto keyboardName = connectionManager.getConnectedKeyboardName();
    if (keyboardName.isNotEmpty())
        lines.add("keyboard in: " + keyboardName);

    const auto inputName = connectionManager.getConnectedInputName();
    if (inputName.isNotEmpty())
        lines.add("synth in: " + inputName);

    const auto outputName = connectionManager.isSimulatorMode()
                                ? ConnectionManager::kSimulatorName
                                : connectionManager.getConnectedOutputName();
    if (outputName.isNotEmpty())
        lines.add("synth out: " + outputName);

    lines.add("midi channel: " + juce::String(getSelectedDeviceId() + 1));
    return lines.joinIntoString("\n");
}

void ConnectionPanel::timerCallback()
{
    stopTimer();

    statusLabel.setText({}, juce::dontSendNotification);
    repaint();
}

// ----------------------------------------------------------------------------
void ConnectionPanel::resized()
{
    auto area = getLocalBounds().reduced(10, 8);
    const int labelH = 15;
    const int ctrlH  = 26;
    const int gap    = 8;
    const int statusW = 84;
    const int refreshW = 68;
    const int connectW = 84;

    auto placeLabeled = [&](juce::Label& lbl, juce::Component& ctrl, int width) -> int
    {
        auto col = area.removeFromLeft(width);
        lbl.setBounds(col.removeFromTop(labelH));
        ctrl.setBounds(col.removeFromTop(ctrlH));
        area.removeFromLeft(gap);
        return width + gap;
    };

    auto statusCol = area.removeFromRight(statusW);
    statusCol.removeFromTop(labelH);
    auto statusCtrl = statusCol.removeFromTop(ctrlH);
    statusCtrl.removeFromLeft(18); // reserve space for status dot
    statusLabel.setBounds(statusCtrl);

    area.removeFromRight(gap);

    auto refreshCol = area.removeFromRight(refreshW);
    refreshCol.removeFromTop(labelH);
    refreshButton.setBounds(refreshCol.removeFromTop(ctrlH));

    area.removeFromRight(gap);

    auto connectCol = area.removeFromRight(connectW);
    connectCol.removeFromTop(labelH);
    connectButton.setBounds(connectCol.removeFromTop(ctrlH));

    area.removeFromRight(gap);

    placeLabeled(keyboardLabel, keyboardCombo,   116);
    placeLabeled(inputLabel,    inputCombo,      116);
    placeLabeled(outputLabel,   outputCombo,     116);
    placeLabeled(synthLabel,    synthCombo,      136);
    placeLabeled(deviceIdLabel, deviceIdSpinner, 88);
}

void ConnectionPanel::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced(6.0f, 4.0f);
    juce::Path cardShape;
    cardShape.addRoundedRectangle(bounds, 12.0f);
    juce::DropShadow(juce::Colours::black.withAlpha(0.22f), 24, { 0, 2 }).drawForPath(g, cardShape);
    juce::DropShadow(juce::Colours::black.withAlpha(0.42f), 10, { 0, 8 }).drawForPath(g, cardShape);
    g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_PANEL_DARK).brighter(0.08f));
    g.fillRoundedRectangle(bounds, 12.0f);
    g.setColour(juce::Colour(0xFFFFFFFF).withAlpha(0.05f));
    g.drawLine(bounds.getX() + 16.0f, bounds.getY() + 0.75f,
               bounds.getRight() - 16.0f, bounds.getY() + 0.75f, 1.0f);

}

void ConnectionPanel::paintOverChildren(juce::Graphics& g)
{
    const bool isConnected = connectionManager.isConnected();
    const float dotSize = 10.0f;
    const float dotX = statusLabel.getX() - 14.0f;
    const float dotY = statusLabel.getBounds().getCentreY() - dotSize / 2.0f;
    g.setColour(isConnected ? juce::Colour(PatchBaseLookAndFeel::COL_CONNECTED)
                            : juce::Colour(PatchBaseLookAndFeel::COL_DISCONNECTED));
    g.fillEllipse(dotX, dotY, dotSize, dotSize);
    g.setColour(juce::Colour(PatchBaseLookAndFeel::COL_BORDER));
    g.drawEllipse(dotX, dotY, dotSize, dotSize, 1.0f);
}
