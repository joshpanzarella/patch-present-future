#include "DX7.h"

// DX7 VCED parameter numbers (0–154).
// Operators are numbered 1–6 (OP6 = params 0–20, OP1 = params 105–125).
// Operator n occupies params [(6-n)*21 … (6-n)*21+20].
//
// Per-operator offsets (add to operator base):
namespace OP {
    enum : int {
        EG_R1=0, EG_R2, EG_R3, EG_R4,
        EG_L1,   EG_L2, EG_L3, EG_L4,
        KLS_BP, KLS_LD, KLS_RD,
        KLS_LC, KLS_RC,
        RATE_SCALE,
        AMS,
        KVS,
        OUTPUT_LEVEL,
        OSC_MODE,
        FREQ_COARSE,
        FREQ_FINE,
        DETUNE
    };
}

// Global parameter numbers (base 126)
namespace GLOBAL {
    enum : int {
        PEG_R1=126, PEG_R2, PEG_R3, PEG_R4,
        PEG_L1,     PEG_L2, PEG_L3, PEG_L4,
        ALGORITHM,
        FEEDBACK,
        OSC_SYNC,
        LFO_SPEED,
        LFO_DELAY,
        LFO_PMD,
        LFO_AMD,
        LFO_SYNC,
        LFO_WAVE,
        LFO_PMS,
        TRANSPOSE,
        // 145–154: voice name (not editable as params here)
    };
}

// ----------------------------------------------------------------------------
DX7Profile::DX7Profile()
{
    buildParameterList();
}

void DX7Profile::buildParameterList()
{
    auto add = [&](int id, const char* name, juce::String section,
                   int mn, int mx, int def,
                   juce::StringArray labels = {},
                   std::function<juce::String(int)> displayText = {})
    {
        params.push_back({ id, name, section, mn, mx, def, labels, std::move(displayText) });
    };
    const auto formatTransposeNote = [](int value)
    {
        static const char* noteNames[] { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
        const int midi = juce::jlimit(0, 127, value + 36);
        return juce::String(noteNames[midi % 12]) + juce::String((midi / 12) - 1);
    };

    // Build all 6 operators
    static const char* opNames[] = { "OP 6","OP 5","OP 4","OP 3","OP 2","OP 1" };
    for (int op = 0; op < 6; ++op)
    {
        const int base    = op * 21;
        const juce::String opName = opNames[op];
        const auto egSection = opName + " EG";
        const auto scaleSection = opName + " SCALE";
        const auto levelSection = opName + " LEVEL";
        const auto oscSection = opName + " OSC";

        add(base+OP::EG_R1,       "EG Rate 1",    egSection, 0, 99, 99);
        add(base+OP::EG_L1,       "EG Level 1",   egSection, 0, 99, 99);
        add(base+OP::EG_R2,       "EG Rate 2",    egSection, 0, 99, 99);
        add(base+OP::EG_L2,       "EG Level 2",   egSection, 0, 99, 99);
        add(base+OP::EG_R3,       "EG Rate 3",    egSection, 0, 99, 99);
        add(base+OP::EG_L3,       "EG Level 3",   egSection, 0, 99, 0);
        add(base+OP::EG_R4,       "EG Rate 4",    egSection, 0, 99, 99);
        add(base+OP::EG_L4,       "EG Level 4",   egSection, 0, 99, 0);
        add(base+OP::KLS_BP,      "Scale BP",     scaleSection, 0, 99, 39);
        add(base+OP::KLS_LD,      "Scale L Dep",  scaleSection, 0, 99, 0);
        add(base+OP::KLS_RD,      "Scale R Dep",  scaleSection, 0, 99, 0);
        add(base+OP::KLS_LC,      "Scale L Crv",  scaleSection, 0, 3,  0,
            { "-Lin", "-Exp", "+Exp", "+Lin" });
        add(base+OP::KLS_RC,      "Scale R Crv",  scaleSection, 0, 3,  0,
            { "-Lin", "-Exp", "+Exp", "+Lin" });
        add(base+OP::RATE_SCALE,  "Rate Scale",   scaleSection, 0, 7,  0);
        add(base+OP::AMS,         "Amp Mod Sens", levelSection, 0, 3,  0);
        add(base+OP::KVS,         "Key Vel Sens", levelSection, 0, 7,  0);
        add(base+OP::OUTPUT_LEVEL,"Output Level", levelSection, 0, 99, op == 0 ? 99 : 0);
        add(base+OP::OSC_MODE,    "Osc Mode",     oscSection, 0, 1,  0,
            { "Ratio", "Fixed" });
        add(base+OP::FREQ_COARSE, "Freq Coarse",  oscSection, 0, 31, 1);
        add(base+OP::FREQ_FINE,   "Freq Fine",    oscSection, 0, 99, 0);
        add(base+OP::DETUNE,      "Detune",       oscSection, 0, 14, 7);
    }

    // Global
    add(GLOBAL::PEG_R1,  "PEG Rate 1",  "Pitch EG", 0, 99, 99);
    add(GLOBAL::PEG_L1,  "PEG Level 1", "Pitch EG", 0, 99, 50);
    add(GLOBAL::PEG_R2,  "PEG Rate 2",  "Pitch EG", 0, 99, 99);
    add(GLOBAL::PEG_L2,  "PEG Level 2", "Pitch EG", 0, 99, 50);
    add(GLOBAL::PEG_R3,  "PEG Rate 3",  "Pitch EG", 0, 99, 50);
    add(GLOBAL::PEG_L3,  "PEG Level 3", "Pitch EG", 0, 99, 50);
    add(GLOBAL::PEG_R4,  "PEG Rate 4",  "Pitch EG", 0, 99, 99);
    add(GLOBAL::PEG_L4,  "PEG Level 4", "Pitch EG", 0, 99, 50);

    add(GLOBAL::ALGORITHM,"Algorithm",  "Global",   0, 31,  0);
    add(GLOBAL::FEEDBACK,  "Feedback",  "Global",   0, 7,   0);
    add(GLOBAL::OSC_SYNC,  "Osc Sync",  "Global",   0, 1,   0,
        { "Off", "On" });

    add(GLOBAL::LFO_SPEED, "LFO Speed", "LFO",      0, 99,  35);
    add(GLOBAL::LFO_DELAY, "LFO Delay", "LFO",      0, 99,  0);
    add(GLOBAL::LFO_PMD,   "Pitch Mod", "LFO",      0, 99,  0);
    add(GLOBAL::LFO_AMD,   "Amp Mod",   "LFO",      0, 99,  0);
    add(GLOBAL::LFO_SYNC,  "LFO Sync",  "LFO",      0, 1,   0,
        { "Off", "On" });
    add(GLOBAL::LFO_WAVE,  "Waveform",  "LFO",      0, 5,   0,
        { "Tri", "Saw Down", "Saw Up", "Square", "Sine", "S&H" });
    add(GLOBAL::LFO_PMS,   "Pitch Sens","LFO",      0, 7,   0);

    add(GLOBAL::TRANSPOSE, "Transpose", "Global",   0, 48,  24, {}, formatTransposeNote);
}

// ----------------------------------------------------------------------------
std::vector<juce::String> DX7Profile::getSections() const
{
    return { "OP 1 EG", "OP 1 SCALE", "OP 1 LEVEL", "OP 1 OSC",
             "OP 2 EG", "OP 2 SCALE", "OP 2 LEVEL", "OP 2 OSC",
             "OP 3 EG", "OP 3 SCALE", "OP 3 LEVEL", "OP 3 OSC",
             "OP 4 EG", "OP 4 SCALE", "OP 4 LEVEL", "OP 4 OSC",
             "OP 5 EG", "OP 5 SCALE", "OP 5 LEVEL", "OP 5 OSC",
             "OP 6 EG", "OP 6 SCALE", "OP 6 LEVEL", "OP 6 OSC",
             "Pitch EG","LFO","Global" };
}

std::vector<PageDef> DX7Profile::getPages() const
{
    return {
        { "OP 1 & 2", { "OP 1 EG", "OP 1 SCALE", "OP 1 LEVEL", "OP 1 OSC",
                        "OP 2 EG", "OP 2 SCALE", "OP 2 LEVEL", "OP 2 OSC" } },
        { "OP 3 & 4", { "OP 3 EG", "OP 3 SCALE", "OP 3 LEVEL", "OP 3 OSC",
                        "OP 4 EG", "OP 4 SCALE", "OP 4 LEVEL", "OP 4 OSC" } },
        { "OP 5 & 6", { "OP 5 EG", "OP 5 SCALE", "OP 5 LEVEL", "OP 5 OSC",
                        "OP 6 EG", "OP 6 SCALE", "OP 6 LEVEL", "OP 6 OSC" } },
        { "Global",   { "Pitch EG", "LFO", "Global" } },
    };
}

// ----------------------------------------------------------------------------
juce::MidiMessage DX7Profile::buildParameterChange(int paramId, int value,
                                                    int deviceId) const
{
    // F0 43 1n 00 [param] [value] F7
    // n = deviceId (0-15, 0 = channel 1)
    const uint8_t ch = static_cast<uint8_t>(0x10 + (deviceId & 0x0F));
    const uint8_t data[] = {
        0xF0, 0x43, ch, 0x00,
        static_cast<uint8_t>(paramId & 0x7F),
        static_cast<uint8_t>(value  & 0x7F),
        0xF7
    };
    return juce::MidiMessage(data, sizeof(data));
}

juce::MidiMessage DX7Profile::buildDumpRequest(int deviceId) const
{
    // Request single-voice (current edit buffer) dump
    const uint8_t ch = static_cast<uint8_t>(0x20 + (deviceId & 0x0F));
    const uint8_t data[] = { 0xF0, 0x43, ch, 0x00, 0xF7 };
    return juce::MidiMessage(data, sizeof(data));
}

// ----------------------------------------------------------------------------
bool DX7Profile::isSysExForThisSynth(const juce::MidiMessage& msg) const
{
    if (!msg.isSysEx()) return false;
    const uint8_t* d  = msg.getSysExData();
    const int       sz = msg.getSysExDataSize();
    return sz >= 2 && d[0] == 0x43;
}

std::map<int, int> DX7Profile::parseSysEx(const juce::MidiMessage& msg) const
{
    std::map<int, int> result;
    if (!isSysExForThisSynth(msg)) return result;

    const uint8_t* d  = msg.getSysExData();
    const int       sz = msg.getSysExDataSize();

    // Single parameter change: 43 1n 00 [pp] [vv]  (5 bytes)
    if (sz == 5 && (d[1] & 0xF0) == 0x10 && d[2] == 0x00)
    {
        result[d[3]] = d[4];
        return result;
    }

    // VCED voice dump: 43 0n 00 01 1B [155 bytes] checksum  (161 bytes total)
    // F0 not counted; F7 not counted; getSysExData() returns bytes between them.
    if (sz >= 161 && (d[1] & 0xF0) == 0x00 && d[2] == 0x00 && d[3] == 0x01 && d[4] == 0x1B)
    {
        for (int i = 0; i < 155; ++i)
            result[i] = d[5 + i];
        return result;
    }

    return result;
}
