#include "Prophet10.h"

// ----------------------------------------------------------------------------
// Prophet-5/10 Rev4 NRPN parameter numbers.
// Source: Sequential Prophet-5/10 MIDI Implementation 1.4.
// ----------------------------------------------------------------------------
enum P10Param : int
{
    OSC_A_FREQUENCY          = 0,
    OSC_B_FREQUENCY          = 1,
    OSC_B_FINE_TUNE          = 2,
    OSC_A_SAW                = 3,
    OSC_A_SQUARE             = 4,
    OSC_B_SAW                = 5,
    OSC_B_TRI                = 6,
    OSC_B_SQUARE             = 7,
    OSC_A_PULSE_WIDTH        = 8,
    OSC_B_PULSE_WIDTH        = 9,
    OSC_SYNC                 = 10,
    OSC_B_LOW_FREQ           = 11,
    OSC_B_KEYBOARD           = 12,
    GLIDE_RATE               = 13,
    MIX_OSC_A                = 14,
    MIX_OSC_B                = 15,
    MIX_NOISE                = 16,
    FILTER_CUTOFF            = 17,
    FILTER_RESONANCE         = 18,
    FILTER_KEYBOARD_TRACK    = 19,
    FILTER_REV               = 20,
    LFO_FREQUENCY            = 21,
    LFO_INITIAL_AMOUNT       = 22,
    LFO_SAW                  = 23,
    LFO_TRI                  = 24,
    LFO_SQUARE               = 25,
    LFO_SOURCE_MIX           = 26,
    LFO_FREQ_A               = 27,
    LFO_FREQ_B               = 28,
    LFO_PW_A                 = 29,
    LFO_PW_B                 = 30,
    LFO_FILTER               = 31,
    POLY_MOD_FILTER_ENV_AMT  = 32,
    POLY_MOD_OSC_B_AMT       = 33,
    POLY_MOD_FREQ_A          = 34,
    POLY_MOD_PW              = 35,
    POLY_MOD_FILTER          = 36,
    VINTAGE                  = 37,
    AFTERTOUCH_FILTER        = 38,
    AFTERTOUCH_LFO           = 39,
    ENV_FILTER_AMOUNT        = 40,
    VELOCITY_FILTER          = 41,
    VELOCITY_AMP             = 42,
    ATTACK_FILTER            = 43,
    ATTACK_VCA               = 44,
    DECAY_FILTER             = 45,
    DECAY_VCA                = 46,
    SUSTAIN_FILTER           = 47,
    SUSTAIN_VCA              = 48,
    RELEASE_FILTER           = 49,
    RELEASE_VCA              = 50,
    RELEASE_SWITCH           = 51,
    UNISON_ENABLE            = 52,
    UNISON_VOICE_COUNT       = 53,

    UNISON_DETUNE            = 54,
    PITCH_WHEEL_RANGE        = 86,
    RETRIGGER_UNISON_ASSIGN  = 87,

    GLOBAL_TRANSPOSE         = 4096,
    GLOBAL_MIDI_CHANNEL      = 4097,
    GLOBAL_PARAM_XMIT        = 4098,
    GLOBAL_PARAM_RCV         = 4099,
    GLOBAL_MIDI_CONTROL      = 4100,
    GLOBAL_MIDI_SYSEX        = 4101,
    GLOBAL_MIDI_OUT          = 4102,
    GLOBAL_LOCAL_CONTROL     = 4103,
    GLOBAL_POT_MODE          = 4104,
    GLOBAL_SUSTAIN_MODE      = 4105,
    GLOBAL_PEDAL_MODE        = 4106,
    GLOBAL_ALT_TUNINGS       = 4107,
    GLOBAL_VELOCITY_RESPONSE = 4108,
    GLOBAL_AFTERTOUCH_RESP   = 4109,
};

// ----------------------------------------------------------------------------
Prophet10Profile::Prophet10Profile() { buildParameterList(); }

void Prophet10Profile::buildParameterList()
{
    auto add = [&](int id, const char* name, const char* section,
                   int mn, int mx, int def,
                   juce::StringArray labels = {},
                   std::function<juce::String(int)> displayText = {})
    {
        params.push_back({ id, name, section, mn, mx, def, labels, std::move(displayText) });
    };

    const juce::StringArray kOffOn      { "Off", "On" };
    const juce::StringArray kKeyTrack   { "Off", "Half", "Full" };
    const juce::StringArray kFilterRev  { "Rev 1", "Rev 2" };
    const juce::StringArray kTranspose  {
        "-12", "-11", "-10", "-9", "-8", "-7", "-6", "-5", "-4", "-3", "-2", "-1",
        "0",
        "+1", "+2", "+3", "+4", "+5", "+6", "+7", "+8", "+9", "+10", "+11", "+12"
    };
    const juce::StringArray kMidiChannel {
        "All",
        "Ch 1", "Ch 2", "Ch 3", "Ch 4", "Ch 5", "Ch 6", "Ch 7", "Ch 8",
        "Ch 9", "Ch 10", "Ch 11", "Ch 12", "Ch 13", "Ch 14", "Ch 15", "Ch 16"
    };
    const juce::StringArray kParamMode  { "Off", "CC", "NRPN" };
    const juce::StringArray kMidiSysEx  { "MIDI", "USB" };
    const juce::StringArray kMidiOut    { "MIDI", "USB", "All", "Off" };
    const juce::StringArray kLocalCtrl  { "Off", "On", "Off+MIDI Out" };
    const juce::StringArray kPotMode    { "Relative", "Passthru", "Jump" };
    const juce::StringArray kSustainMode{ "Normal", "Arp" };
    const juce::StringArray kPedalMode  { "Filter", "Volume" };
    const auto formatNote = [](int value)
    {
        static const char* noteNames[] { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
        const int midi = juce::jlimit(0, 127, value);
        return juce::String(noteNames[midi % 12]) + juce::String((midi / 12) - 1);
    };
    const auto formatApproxHz = [](int value, int maxValue)
    {
        const double norm = juce::jlimit(0.0, 1.0, (double) value / juce::jmax(1, maxValue));
        const double hz = 20.0 * std::pow(1000.0, norm);
        if (hz >= 1000.0)
            return "~" + juce::String(hz / 1000.0, hz >= 10000.0 ? 0 : 1) + "k";
        return "~" + juce::String((int) std::round(hz)) + "hz";
    };
    const auto formatSignedCents = [](int value)
    {
        const int cents = juce::jlimit(-63, 64, value - 64);
        return juce::String(cents > 0 ? "+" : "") + juce::String(cents) + "c";
    };

    add(OSC_A_FREQUENCY,   "Frequency",   "Osc A", 0, 120, 60, {}, formatNote);
    add(OSC_A_SAW,         "Saw",         "Osc A", 0, 1, 1, kOffOn);
    add(OSC_A_SQUARE,      "Square",      "Osc A", 0, 1, 0, kOffOn);
    add(OSC_A_PULSE_WIDTH, "Pulse Width", "Osc A", 0, 120, 60);

    add(OSC_B_FREQUENCY,   "Frequency",   "Osc B", 0, 120, 60, {}, formatNote);
    add(OSC_B_FINE_TUNE,   "Fine Tune",   "Osc B", 0, 127, 0, {}, formatSignedCents);
    add(OSC_B_SAW,         "Saw",         "Osc B", 0, 1, 1, kOffOn);
    add(OSC_B_TRI,         "Triangle",    "Osc B", 0, 1, 0, kOffOn);
    add(OSC_B_SQUARE,      "Square",      "Osc B", 0, 1, 0, kOffOn);
    add(OSC_B_PULSE_WIDTH, "Pulse Width", "Osc B", 0, 120, 60);
    add(OSC_SYNC,          "Sync",        "Osc B", 0, 1, 0, kOffOn);
    add(OSC_B_LOW_FREQ,    "Low Freq",    "Osc B", 0, 1, 0, kOffOn);
    add(OSC_B_KEYBOARD,    "Keyboard",    "Osc B", 0, 1, 1, kOffOn);

    add(MIX_OSC_A,         "Osc A",       "Mixer", 0, 120, 100);
    add(MIX_OSC_B,         "Osc B",       "Mixer", 0, 120, 100);
    add(MIX_NOISE,         "Noise",       "Mixer", 0, 120, 0);

    add(FILTER_CUTOFF,         "Cutoff",        "Filter", 0, 120, 120, {}, [formatApproxHz](int value) { return formatApproxHz(value, 120); });
    add(FILTER_RESONANCE,      "Resonance",     "Filter", 0, 120, 0);
    add(FILTER_KEYBOARD_TRACK, "Key Track",     "Filter", 0, 2, 2, kKeyTrack);
    add(FILTER_REV,            "Filter Rev",    "Filter", 0, 1, 1, kFilterRev);
    add(ENV_FILTER_AMOUNT,     "Env Amount",    "Filter", 0, 120, 60);
    add(VELOCITY_FILTER,       "Velocity",      "Filter", 0, 1, 0, kOffOn);

    add(LFO_FREQUENCY,         "Frequency",     "LFO", 0, 120, 40, {}, [formatApproxHz](int value) { return formatApproxHz(value, 120); });
    add(LFO_INITIAL_AMOUNT,    "Initial Amt",   "LFO", 0, 120, 0);
    add(LFO_SAW,               "Saw",           "LFO", 0, 1, 0, kOffOn);
    add(LFO_TRI,               "Triangle",      "LFO", 0, 1, 1, kOffOn);
    add(LFO_SQUARE,            "Square",        "LFO", 0, 1, 0, kOffOn);
    add(LFO_SOURCE_MIX,        "Source Mix",    "LFO", 0, 120, 60);
    add(LFO_FREQ_A,            "Freq A",        "LFO Dest", 0, 1, 0, kOffOn);
    add(LFO_FREQ_B,            "Freq B",        "LFO Dest", 0, 1, 0, kOffOn);
    add(LFO_PW_A,              "PW A",          "LFO Dest", 0, 1, 0, kOffOn);
    add(LFO_PW_B,              "PW B",          "LFO Dest", 0, 1, 0, kOffOn);
    add(LFO_FILTER,            "Filter",        "LFO Dest", 0, 1, 0, kOffOn);

    add(POLY_MOD_FILTER_ENV_AMT, "Filter Env Amt", "Poly Mod", 0, 127, 64);
    add(POLY_MOD_OSC_B_AMT,      "Osc B Amt",      "Poly Mod", 0, 120, 60);
    add(POLY_MOD_FREQ_A,         "Freq A",         "Poly Mod", 0, 1, 0, kOffOn);
    add(POLY_MOD_PW,             "PW",             "Poly Mod", 0, 1, 0, kOffOn);
    add(POLY_MOD_FILTER,         "Filter",         "Poly Mod", 0, 1, 0, kOffOn);

    add(ATTACK_FILTER,       "Attack",         "Filter Env", 0, 120, 0);
    add(DECAY_FILTER,        "Decay",          "Filter Env", 0, 120, 50);
    add(SUSTAIN_FILTER,      "Sustain",        "Filter Env", 0, 120, 80);
    add(RELEASE_FILTER,      "Release",        "Filter Env", 0, 120, 30);

    add(ATTACK_VCA,          "Attack",         "VCA Env", 0, 120, 0);
    add(DECAY_VCA,           "Decay",          "VCA Env", 0, 120, 50);
    add(SUSTAIN_VCA,         "Sustain",        "VCA Env", 0, 120, 80);
    add(RELEASE_VCA,         "Release",        "VCA Env", 0, 120, 30);
    add(VELOCITY_AMP,        "Velocity",       "VCA Env", 0, 1, 0, kOffOn);
    add(RELEASE_SWITCH,      "Release Sw.",    "VCA Env", 0, 1, 1, kOffOn);

    add(VINTAGE,             "Vintage",        "Performance", 0, 127, 0);
    add(AFTERTOUCH_FILTER,   "AT > Filter",    "Performance", 0, 1, 0, kOffOn);
    add(AFTERTOUCH_LFO,      "AT > LFO",       "Performance", 0, 1, 0, kOffOn);
    add(GLIDE_RATE,          "Glide Rate",     "Performance", 0, 120, 0);
    add(PITCH_WHEEL_RANGE,   "Pitch Bend",     "Performance", 0, 11, 2);
    add(RETRIGGER_UNISON_ASSIGN, "Retrig/Assign", "Performance", 0, 3, 0);

    add(UNISON_ENABLE,       "Unison",         "Unison", 0, 1, 0, kOffOn);
    add(UNISON_VOICE_COUNT,  "Voice Count",    "Unison", 0, 10, 0);
    add(UNISON_DETUNE,       "Detune",         "Unison", 0, 7, 0);

    add(GLOBAL_TRANSPOSE,         "Transpose",      "Global", 0, 24, 12, kTranspose);
    add(GLOBAL_MIDI_CHANNEL,      "MIDI Channel",   "Global", 0, 16, 0, kMidiChannel);
    add(GLOBAL_PARAM_XMIT,        "Param Xmit",     "Global", 0, 2, 2, kParamMode);
    add(GLOBAL_PARAM_RCV,         "Param Rcv",      "Global", 0, 2, 2, kParamMode);
    add(GLOBAL_MIDI_CONTROL,      "MIDI Control",   "Global", 0, 1, 1, kOffOn);
    add(GLOBAL_MIDI_SYSEX,        "MIDI SysEx",     "Global", 0, 1, 0, kMidiSysEx);
    add(GLOBAL_MIDI_OUT,          "MIDI Out",       "Global", 0, 3, 0, kMidiOut);
    add(GLOBAL_LOCAL_CONTROL,     "Local Control",  "Global", 0, 2, 1, kLocalCtrl);
    add(GLOBAL_POT_MODE,          "Pot Mode",       "Global", 0, 2, 1, kPotMode);
    add(GLOBAL_SUSTAIN_MODE,      "Sustain Mode",   "Global", 0, 1, 0, kSustainMode);
    add(GLOBAL_PEDAL_MODE,        "Pedal Mode",     "Global", 0, 1, 0, kPedalMode);
    add(GLOBAL_ALT_TUNINGS,       "Alt Tuning",     "Global", 0, 15, 0);
    add(GLOBAL_VELOCITY_RESPONSE, "Velocity Resp",  "Global", 0, 7, 4);
    add(GLOBAL_AFTERTOUCH_RESP,   "Aftertouch Resp","Global", 0, 7, 4);
}

// ----------------------------------------------------------------------------
std::vector<juce::String> Prophet10Profile::getSections() const
{
    return { "Osc A", "Osc B", "Mixer", "Filter", "LFO", "LFO Dest",
             "Poly Mod", "VCA Env", "Filter Env", "Performance", "Unison", "Global" };
}

std::vector<PageDef> Prophet10Profile::getPages() const
{
    return {
        { "Oscillators", { "Osc A", "Osc B", "Mixer" } },
        { "Filter",      { "Filter" } },
        { "Envelopes",   { "VCA Env", "Filter Env" } },
        { "Modulation",  { "LFO", "LFO Dest", "Poly Mod" } },
        { "Performance", { "Performance", "Unison" } },
        { "Global",      { "Global" } },
    };
}

std::vector<int> Prophet10Profile::getStartupSyncParamIds() const
{
    std::vector<int> ids;
    ids.reserve(params.size());

    for (const auto& param : params)
    {
        // Never push Prophet global settings on connect. Those live on the
        // synth itself, and sending profile defaults here can change the
        // hardware MIDI channel to "All".
        if (param.id >= GLOBAL_TRANSPOSE)
            continue;
        ids.push_back(param.id);
    }

    return ids;
}

namespace
{
std::vector<uint8_t> unpackPackedSequentialData(const uint8_t* packed, int packedSize)
{
    std::vector<uint8_t> unpacked;
    unpacked.reserve(static_cast<std::size_t>((packedSize / 8) * 7));

    for (int i = 0; i + 7 < packedSize; i += 8)
    {
        const uint8_t msbits = packed[i];
        for (int j = 0; j < 7; ++j)
        {
            const uint8_t value = static_cast<uint8_t>(packed[i + 1 + j] | (((msbits >> j) & 0x01) << 7));
            unpacked.push_back(value);
        }
    }

    return unpacked;
}
}

// ----------------------------------------------------------------------------
juce::MidiBuffer Prophet10Profile::buildNRPN(int paramId, int value,
                                              int midiChannel) const
{
    juce::MidiBuffer buf;
    const int ch = juce::jlimit(1, 16, midiChannel);
    const int nrpnMsb = (paramId >> 7) & 0x7F;
    const int nrpnLsb = paramId & 0x7F;
    const int value14 = juce::jlimit(0, 16383, value);
    const int valueMsb = (value14 >> 7) & 0x7F;
    const int valueLsb = value14 & 0x7F;
    int t = 0;
    buf.addEvent(juce::MidiMessage::controllerEvent(ch, 99, nrpnMsb), t++);
    buf.addEvent(juce::MidiMessage::controllerEvent(ch, 98, nrpnLsb), t++);
    buf.addEvent(juce::MidiMessage::controllerEvent(ch, 6, valueMsb), t++);
    buf.addEvent(juce::MidiMessage::controllerEvent(ch, 38, valueLsb), t++);
    return buf;
}

// For the single-message API required by parts of the app,
// we embed the four-part NRPN payload in a proprietary SysEx wrapper.
// MainComponent normally bypasses this and sends the four CC messages directly.
// See MainComponent::sendParameterChange() for the unwrapping logic.
juce::MidiMessage Prophet10Profile::buildParameterChange(int paramId, int value,
                                                          int deviceId) const
{
    const int value14 = juce::jlimit(0, 16383, value);
    // Proprietary wrapper: F0 7D 50 31 30 [ch] [paramMSB] [paramLSB] [valueMSB] [valueLSB] F7
    // 7D = non-commercial/research SysEx ID; 50 31 30 = "P10" in ASCII
    const uint8_t ch = static_cast<uint8_t>(deviceId & 0x0F);
    const uint8_t data[] = {
        0xF0, 0x7D, 0x50, 0x31, 0x30,
        ch,
        static_cast<uint8_t>((paramId >> 7) & 0x7F),
        static_cast<uint8_t>(paramId & 0x7F),
        static_cast<uint8_t>((value14 >> 7) & 0x7F),
        static_cast<uint8_t>(value14 & 0x7F),
        0xF7
    };
    return juce::MidiMessage(data, sizeof(data));
}

juce::MidiMessage Prophet10Profile::buildDumpRequest(int deviceId) const
{
    juce::ignoreUnused(deviceId);
    // Request edit-buffer dump: F0 01 31 06 F7
    const uint8_t data[] = {
        0xF0, 0x01, 0x31, 0x06, 0xF7
    };
    return juce::MidiMessage(data, sizeof(data));
}

// ----------------------------------------------------------------------------
bool Prophet10Profile::isSysExForThisSynth(const juce::MidiMessage& msg) const
{
    if (!msg.isSysEx()) return false;
    const uint8_t* d  = msg.getSysExData();
    const int       sz = msg.getSysExDataSize();
    // Sequential Rev4 dump: 01 31 ... or our internal wrapper: 7D 50 31 30
    return (sz >= 2 && d[0] == 0x01 && d[1] == 0x31) ||
           (sz >= 4 && d[0] == 0x7D && d[1] == 0x50 && d[2] == 0x31 && d[3] == 0x30);
}

std::map<int, int> Prophet10Profile::parseSysEx(const juce::MidiMessage& msg) const
{
    std::map<int, int> result;
    if (!isSysExForThisSynth(msg)) return result;

    const uint8_t* d  = msg.getSysExData();
    const int       sz = msg.getSysExDataSize();

    // Our NRPN wrapper: 7D 50 31 30 [ch] [paramMSB] [paramLSB] [valueMSB] [valueLSB]
    if (sz == 10 && d[0] == 0x7D)
    {
        const int paramId = ((d[6] & 0x7F) << 7) | (d[7] & 0x7F);
        result[paramId] = ((d[8] & 0x7F) << 7) | (d[9] & 0x7F);
        return result;
    }

    // Program edit buffer data: F0 01 31 03 [152 packed bytes] F7
    if (sz >= 4 && d[0] == 0x01 && d[1] == 0x31 && d[2] == 0x03)
    {
        const auto unpacked = unpackPackedSequentialData(d + 3, sz - 3);
        for (int i = 0; i <= UNISON_VOICE_COUNT && i < static_cast<int>(unpacked.size()); ++i)
            result[i] = unpacked[static_cast<size_t>(i)] & 0x7F;
        return result;
    }

    // Program dump: F0 01 31 02 [bank] [program] [152 packed bytes] F7
    if (sz >= 6 && d[0] == 0x01 && d[1] == 0x31 && d[2] == 0x02)
    {
        const auto unpacked = unpackPackedSequentialData(d + 5, sz - 5);
        for (int i = 0; i <= UNISON_VOICE_COUNT && i < static_cast<int>(unpacked.size()); ++i)
            result[i] = unpacked[static_cast<size_t>(i)] & 0x7F;
    }

    return result;
}
