#include "MidiMonitorPanel.h"
#include "PatchBaseLookAndFeel.h"

namespace
{
constexpr int kMonitorFlushHz = 10;
constexpr int kMonitorMaxChars = 24000;
}

MidiMonitorPanel::MidiMonitorPanel()
{
    log.setMultiLine(true);
    log.setReadOnly(true);
    log.setScrollbarsShown(true);
    log.setFont(PatchBaseLookAndFeel::makeTrackedFont(juce::FontOptions(11.5f)));
    log.setColour(juce::TextEditor::backgroundColourId, juce::Colour(PatchBaseLookAndFeel::COL_PANEL));
    log.setColour(juce::TextEditor::textColourId,       juce::Colour(PatchBaseLookAndFeel::COL_TEXT));
    log.setColour(juce::TextEditor::outlineColourId,    juce::Colour(PatchBaseLookAndFeel::COL_BORDER));
    addAndMakeVisible(log);

    clearButton.onClick = [this]()
    {
        pendingText.clear();
        log.clear();
    };
    addAndMakeVisible(clearButton);

    startTimerHz(kMonitorFlushHz);
}

// ----------------------------------------------------------------------------
void MidiMonitorPanel::setActive(bool shouldBeActive)
{
    if (!shouldBeActive)
    {
        pendingText.clear();
        if (log.hasKeyboardFocus(true))
            log.giveAwayKeyboardFocus();
        stopTimer();
        setVisible(false);
        return;
    }

    setVisible(true);
    if (!isTimerRunning())
        startTimerHz(kMonitorFlushHz);
}

// ----------------------------------------------------------------------------
void MidiMonitorPanel::logMessage(const juce::MidiMessage& msg, bool outgoing)
{
    if (!isVisible())
        return;

    const juce::String direction = outgoing ? "-> out" : "<- in ";
    const juce::String hex       = hexBytes(msg);
    const juce::String decoded   = decodeMessage(msg);

    const juce::String line = direction + "  " + hex.paddedRight(' ', 30) + "  " + decoded + "\n";
    pendingText += line;
}

void MidiMonitorPanel::timerCallback()
{
    if (!isVisible() || pendingText.isEmpty())
        return;

    const auto text = pendingText;
    pendingText.clear();

    log.moveCaretToEnd();
    log.insertTextAtCaret(text);

    const auto currentText = log.getText();
    if (currentText.length() > kMonitorMaxChars)
    {
        const auto trimmed = currentText.substring(currentText.length() - kMonitorMaxChars);
        log.setText(trimmed, false);
        log.moveCaretToEnd();
    }
}

// ----------------------------------------------------------------------------
juce::String MidiMonitorPanel::hexBytes(const juce::MidiMessage& msg)
{
    const uint8_t* data = msg.getRawData();
    const int sz = msg.getRawDataSize();
    juce::String s;
    for (int i = 0; i < juce::jmin(sz, 16); ++i)
    {
        if (i > 0) s += " ";
        s += juce::String::toHexString(data[i]).paddedLeft('0', 2);
    }
    if (sz > 16) s += " ...";
    return s;
}

// ----------------------------------------------------------------------------
juce::String MidiMonitorPanel::decodeMessage(const juce::MidiMessage& msg)
{
    if (msg.isController())
    {
        const int cc  = msg.getControllerNumber();
        const int val = msg.getControllerValue();
        juce::String name;
        switch (cc)
        {
            case 0x56: name = "arp mode";       break;
            case 0x57: name = "arp range";      break;
            case 0x58: name = "arp divide";     break;
            case 0x59: name = "seq divide";     break;
            case 0x67: name = "arp start/stop"; break;
            case 0x68: name = "seq start/stop"; break;
            default:   name = juce::String::formatted("cc 0x%02x", cc); break;
        }
        return juce::String::formatted("%-16s  val %3d", name.toRawUTF8(), val);
    }

    if (msg.isSysEx())
    {
        const uint8_t* d  = msg.getSysExData();
        const int       sz = msg.getSysExDataSize();

        // Kiwi-3P Matrix: 00 21 16 60 08 [cmd] ...
        if (sz >= 6 && d[0] == 0x00 && d[1] == 0x21 && d[2] == 0x16
                    && d[3] == 0x60 && d[4] == 0x08)
        {
            const int cmd = d[5];
            switch (cmd)
            {
                case 0x03: return "kiwi: request edit buffer dump";
                case 0x04: return juce::String::formatted("kiwi: tone dump (%d bytes)", sz - 8);
                case 0x0D: return juce::String::formatted("kiwi: request param  offset=0x%02x", sz > 6 ? d[6] : 0);
                case 0x0E:
                    if (sz >= 8)
                        return juce::String::formatted("kiwi: set param  offset=0x%02x  val=%d (0x%02x)",
                                                       d[6], d[7], d[7]);
                    return "kiwi: param change (short)";
                case 0x01: return "kiwi: request global dump";
                case 0x02: return "kiwi: global dump";
                default:   return juce::String::formatted("kiwi: cmd=0x%02x", cmd);
            }
        }

        // Yamaha DX7: 43 ...
        if (sz >= 1 && d[0] == 0x43)
            return juce::String::formatted("dx7 sysex (%d bytes)", sz);

        // Roland: 41 ...
        if (sz >= 1 && d[0] == 0x41)
            return juce::String::formatted("roland sysex (%d bytes)", sz);

        // Casio: 44 ...
        if (sz >= 1 && d[0] == 0x44)
            return juce::String::formatted("casio sysex (%d bytes)", sz);

        return juce::String::formatted("sysex (%d bytes)", sz);
    }

    if (msg.isNoteOn())
        return juce::String::formatted("note on  ch%d  note=%d  vel=%d",
                                       msg.getChannel(), msg.getNoteNumber(), msg.getVelocity());
    if (msg.isNoteOff())
        return juce::String::formatted("note off ch%d  note=%d",
                                       msg.getChannel(), msg.getNoteNumber());
    if (msg.isProgramChange())
        return juce::String::formatted("program change %d", msg.getProgramChangeNumber());

    return "midi message";
}

// ----------------------------------------------------------------------------
void MidiMonitorPanel::resized()
{
    if (getWidth() <= 12 || getHeight() <= 24)
    {
        clearButton.setBounds({});
        log.setBounds(getLocalBounds());
        return;
    }

    auto area = getLocalBounds().reduced(8, 8);
    const int btnH = 24;
    clearButton.setBounds(area.removeFromTop(btnH).removeFromRight(60));
    area.removeFromTop(6);
    log.setBounds(area);
}

void MidiMonitorPanel::paint(juce::Graphics& g)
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
