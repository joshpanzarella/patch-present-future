#include "CZ101.h"

namespace
{
constexpr int kCzWorkingMemory = 0x60;
constexpr int kCzPackedToneBytes = 128;
constexpr int kCzNibbleBodyBytes = kCzPackedToneBytes * 2;

enum CZ101Param : int
{
    // --- DCO Line 1 ---
    L1_DCO_WAVE      = 0,
    L1_DCO_OCTAVE    = 1,
    L1_RING_MOD      = 2,
    L1_NOISE         = 3,
    L1_KEY_TRACK     = 4,
    L1_DETUNE        = 5,
    L1_VIBRATO_WAVE  = 6,
    L1_VIBRATO_DELAY = 7,
    L1_VIBRATO_RATE  = 8,
    L1_VIBRATO_DEPTH = 9,

    L1_DCO_ENV_R1=10, L1_DCO_ENV_L1=11,
    L1_DCO_ENV_R2=12, L1_DCO_ENV_L2=13,
    L1_DCO_ENV_R3=14, L1_DCO_ENV_L3=15,
    L1_DCO_ENV_R4=16, L1_DCO_ENV_L4=17,
    L1_DCO_ENV_R5=18, L1_DCO_ENV_L5=19,
    L1_DCO_ENV_R6=20, L1_DCO_ENV_L6=21,
    L1_DCO_ENV_R7=22, L1_DCO_ENV_L7=23,
    L1_DCO_ENV_R8=24, L1_DCO_ENV_L8=25,
    L1_DCO_ENV_LOOP  = 26,

    L1_DCA_ENV_R1=27, L1_DCA_ENV_L1=28,
    L1_DCA_ENV_R2=29, L1_DCA_ENV_L2=30,
    L1_DCA_ENV_R3=31, L1_DCA_ENV_L3=32,
    L1_DCA_ENV_R4=33, L1_DCA_ENV_L4=34,
    L1_DCA_ENV_R5=35, L1_DCA_ENV_L5=36,
    L1_DCA_ENV_R6=37, L1_DCA_ENV_L6=38,
    L1_DCA_ENV_R7=39, L1_DCA_ENV_L7=40,
    L1_DCA_ENV_R8=41, L1_DCA_ENV_L8=42,
    L1_DCA_ENV_LOOP  = 43,
    L1_DCA_KEY_TRACK = 44,

    // --- DCO Line 2 ---
    L2_DCO_WAVE      = 45,
    L2_DCO_OCTAVE    = 46,
    DETUNE_NOTE      = 47,   // coarse detune semitones 0-11 (replaces L2_DETUNE)
    L2_KEY_TRACK     = 48,

    L2_DCO_ENV_R1=49,  L2_DCO_ENV_L1=50,
    L2_DCO_ENV_R2=51,  L2_DCO_ENV_L2=52,
    L2_DCO_ENV_R3=53,  L2_DCO_ENV_L3=54,
    L2_DCO_ENV_R4=55,  L2_DCO_ENV_L4=56,
    L2_DCO_ENV_R5=57,  L2_DCO_ENV_L5=58,
    L2_DCO_ENV_R6=59,  L2_DCO_ENV_L6=60,
    L2_DCO_ENV_R7=61,  L2_DCO_ENV_L7=62,
    L2_DCO_ENV_R8=63,  L2_DCO_ENV_L8=64,
    L2_DCO_ENV_LOOP   = 65,

    L2_DCA_ENV_R1=66,  L2_DCA_ENV_L1=67,
    L2_DCA_ENV_R2=68,  L2_DCA_ENV_L2=69,
    L2_DCA_ENV_R3=70,  L2_DCA_ENV_L3=71,
    L2_DCA_ENV_R4=72,  L2_DCA_ENV_L4=73,
    L2_DCA_ENV_R5=74,  L2_DCA_ENV_L5=75,
    L2_DCA_ENV_R6=76,  L2_DCA_ENV_L6=77,
    L2_DCA_ENV_R7=78,  L2_DCA_ENV_L7=79,
    L2_DCA_ENV_R8=80,  L2_DCA_ENV_L8=81,
    L2_DCA_ENV_LOOP   = 82,
    L2_DCA_KEY_TRACK  = 83,

    // --- DCW (tone color) envelopes ---
    L1_DCW_ENV_R1=89,  L1_DCW_ENV_L1=90,
    L1_DCW_ENV_R2=91,  L1_DCW_ENV_L2=92,
    L1_DCW_ENV_R3=93,  L1_DCW_ENV_L3=94,
    L1_DCW_ENV_R4=95,  L1_DCW_ENV_L4=96,
    L1_DCW_ENV_R5=97,  L1_DCW_ENV_L5=98,
    L1_DCW_ENV_R6=99,  L1_DCW_ENV_L6=100,
    L1_DCW_ENV_R7=101, L1_DCW_ENV_L7=102,
    L1_DCW_ENV_R8=103, L1_DCW_ENV_L8=104,
    L1_DCW_ENV_LOOP=105,

    L2_DCW_ENV_R1=106, L2_DCW_ENV_L1=107,
    L2_DCW_ENV_R2=108, L2_DCW_ENV_L2=109,
    L2_DCW_ENV_R3=110, L2_DCW_ENV_L3=111,
    L2_DCW_ENV_R4=112, L2_DCW_ENV_L4=113,
    L2_DCW_ENV_R5=114, L2_DCW_ENV_L5=115,
    L2_DCW_ENV_R6=116, L2_DCW_ENV_L6=117,
    L2_DCW_ENV_R7=118, L2_DCW_ENV_L7=119,
    L2_DCW_ENV_R8=120, L2_DCW_ENV_L8=121,
    L2_DCW_ENV_LOOP=122,

    // --- Global ---
    DETUNE_SIGN       = 84,
    MIX_L1_LEVEL      = 85,
    MIX_L2_LEVEL      = 86,
    LINE_SELECT       = 87,
    DETUNE_OCT        = 88,  // coarse detune octaves 0-3
};

struct LineParamIds
{
    int waveId;
    int dcoKeyTrackId;
    int dcoEnvRateStartId;
    int dcoEnvLevelStartId;
    int dcoEnvLoopId;
    int dcwEnvRateStartId;
    int dcwEnvLevelStartId;
    int dcwEnvLoopId;
    int dcaEnvRateStartId;
    int dcaEnvLevelStartId;
    int dcaEnvLoopId;
    int dcaKeyTrackId;
};

constexpr LineParamIds kLine1 {
    L1_DCO_WAVE, L1_KEY_TRACK,
    L1_DCO_ENV_R1, L1_DCO_ENV_L1, L1_DCO_ENV_LOOP,
    L1_DCW_ENV_R1, L1_DCW_ENV_L1, L1_DCW_ENV_LOOP,
    L1_DCA_ENV_R1, L1_DCA_ENV_L1, L1_DCA_ENV_LOOP, L1_DCA_KEY_TRACK
};

constexpr LineParamIds kLine2 {
    L2_DCO_WAVE, L2_KEY_TRACK,
    L2_DCO_ENV_R1, L2_DCO_ENV_L1, L2_DCO_ENV_LOOP,
    L2_DCW_ENV_R1, L2_DCW_ENV_L1, L2_DCW_ENV_LOOP,
    L2_DCA_ENV_R1, L2_DCA_ENV_L1, L2_DCA_ENV_LOOP, L2_DCA_KEY_TRACK
};

constexpr std::array<std::array<uint8_t, 2>, 10> kDcaKeyFollow {{
    { 0x00, 0x00 }, { 0x01, 0x08 }, { 0x02, 0x11 }, { 0x03, 0x1A }, { 0x04, 0x24 },
    { 0x05, 0x2F }, { 0x06, 0x3A }, { 0x07, 0x45 }, { 0x08, 0x52 }, { 0x09, 0x5F },
}};

constexpr std::array<std::array<uint8_t, 2>, 10> kDcwKeyFollow {{
    { 0x00, 0x00 }, { 0x01, 0x1F }, { 0x02, 0x2C }, { 0x03, 0x39 }, { 0x04, 0x46 },
    { 0x05, 0x53 }, { 0x06, 0x60 }, { 0x07, 0x6E }, { 0x08, 0x92 }, { 0x09, 0xFF },
}};

int getValue(const std::map<int, int>& values, int id, int fallback = 0)
{
    const auto it = values.find(id);
    return it != values.end() ? it->second : fallback;
}

int scaleValue(int value, int srcMax, int dstMax)
{
    if (srcMax <= 0)
        return 0;
    return juce::jlimit(0, dstMax, (value * dstMax + srcMax / 2) / srcMax);
}

int descaleValue(int value, int srcMax, int dstMax)
{
    if (dstMax <= 0)
        return 0;
    return juce::jlimit(0, srcMax, (value * srcMax + dstMax / 2) / dstMax);
}

uint8_t encodeDcoRate(int uiValue)
{
    return static_cast<uint8_t>(scaleValue(juce::jlimit(0, 15, uiValue), 15, 127));
}

uint8_t encodeDcoLevel(int uiValue)
{
    const int alpha = scaleValue(juce::jlimit(0, 15, uiValue), 15, 123);
    return static_cast<uint8_t>(alpha > 63 ? alpha + 4 : alpha);
}

uint8_t encodeDcaRate(int uiValue)
{
    return static_cast<uint8_t>(scaleValue(juce::jlimit(0, 15, uiValue), 15, 119));
}

uint8_t encodeDcaLevel(int uiValue)
{
    const int alpha = scaleValue(juce::jlimit(0, 15, uiValue), 15, 99);
    return static_cast<uint8_t>(alpha == 0 ? 0 : alpha + 28);
}

int decodeDcoRate(uint8_t sysex)
{
    return descaleValue(sysex, 15, 127);
}

int decodeDcoLevel(uint8_t sysex)
{
    const int alpha = (sysex > 63 ? sysex - 4 : sysex);
    return descaleValue(alpha, 15, 123);
}

int decodeDcaRate(uint8_t sysex)
{
    return descaleValue(sysex, 15, 119);
}

int decodeDcaLevel(uint8_t sysex)
{
    const int alpha = (sysex == 0 ? 0 : juce::jmax(0, static_cast<int>(sysex) - 28));
    return descaleValue(alpha, 15, 99);
}

void appendNybblized(std::vector<uint8_t>& msg, uint8_t value)
{
    msg.push_back(static_cast<uint8_t>(value & 0x0F));
    msg.push_back(static_cast<uint8_t>((value >> 4) & 0x0F));
}

uint8_t unnybblize(const uint8_t low, const uint8_t high)
{
    return static_cast<uint8_t>((low & 0x0F) | ((high & 0x0F) << 4));
}

uint8_t encodeLineSelect(int uiValue)
{
    switch (juce::jlimit(0, 2, uiValue))
    {
        case 0: return 0;
        case 1: return 1;
        default: return 3;
    }
}

int decodeLineSelect(uint8_t value)
{
    return value <= 1 ? static_cast<int>(value) : 2;
}

uint8_t encodeModulation(const std::map<int, int>& values)
{
    const bool ring  = getValue(values, L1_RING_MOD) != 0;
    const bool noise = getValue(values, L1_NOISE) != 0;

    if (ring && noise) return 7;
    if (ring)          return 4;
    if (noise)         return 3;
    return 0;
}

void decodeModulation(const uint8_t modulation, std::map<int, int>& result)
{
    result[L1_RING_MOD] = (modulation == 2 || modulation == 4 || modulation == 5 || modulation == 6) ? 1 : 0;
    result[L1_NOISE]    = (modulation == 3 || modulation == 7) ? 1 : 0;
}

void encodeApproxTriplet(std::array<uint8_t, kCzPackedToneBytes>& data, int offset, int uiValue)
{
    const int scaled = scaleValue(juce::jlimit(0, 15, uiValue), 15, 255);
    data[static_cast<size_t>(offset)]     = static_cast<uint8_t>(scaled);
    data[static_cast<size_t>(offset + 1)] = static_cast<uint8_t>(scaled);
    data[static_cast<size_t>(offset + 2)] = 0;
}

int decodeApproxTriplet(const std::array<uint8_t, kCzPackedToneBytes>& data, int offset)
{
    return descaleValue(data[static_cast<size_t>(offset)], 15, 255);
}

int encodeKeyFollow(int uiValue, int uiMax)
{
    return scaleValue(juce::jlimit(0, uiMax, uiValue), 9, uiMax);
}

int decodeKeyFollow(int value, int uiMax)
{
    return descaleValue(juce::jlimit(0, 9, value), uiMax, 9);
}

uint8_t decodeVibratoWave(uint8_t raw)
{
    if ((raw & 0x20) != 0) return 0;
    if ((raw & 0x02) != 0) return 1;
    return 2;
}

void packLine(std::array<uint8_t, kCzPackedToneBytes>& data,
              int offset,
              const LineParamIds& ids,
              const std::map<int, int>& values,
              uint8_t modulation)
{
    uint16_t mfw = static_cast<uint16_t>((getValue(values, ids.waveId) & 0x07) << 13);
    if (offset == 14)
        mfw |= static_cast<uint16_t>(modulation << 3);

    data[static_cast<size_t>(offset)]     = static_cast<uint8_t>((mfw >> 8) & 0xFF);
    data[static_cast<size_t>(offset + 1)] = static_cast<uint8_t>(mfw & 0xFF);

    const int dcaFollow = encodeKeyFollow(getValue(values, ids.dcaKeyTrackId), 7);
    data[static_cast<size_t>(offset + 2)] = kDcaKeyFollow[static_cast<size_t>(dcaFollow)][0];
    data[static_cast<size_t>(offset + 3)] = kDcaKeyFollow[static_cast<size_t>(dcaFollow)][1];

    const int dcwFollow = (getValue(values, ids.dcoKeyTrackId) != 0) ? 9 : 0;
    data[static_cast<size_t>(offset + 4)] = kDcaKeyFollow[static_cast<size_t>(dcwFollow)][0];
    data[static_cast<size_t>(offset + 5)] = kDcwKeyFollow[static_cast<size_t>(dcwFollow)][1];

    // Loop byte encodes: 7=no loop, 5=loop1-3, 6=loop1-4, 3=loop1-2
    static constexpr uint8_t kLoopBytes[] = { 7, 5, 6, 3 };
    const int dcaLoop = juce::jlimit(0, 3, getValue(values, ids.dcaEnvLoopId));
    data[static_cast<size_t>(offset + 6)] = kLoopBytes[static_cast<size_t>(dcaLoop)];

    const int sustainStage = 4;
    for (int i = 0; i < 8; ++i)
    {
        uint8_t rate  = encodeDcaRate(getValue(values, ids.dcaEnvRateStartId + i * 2));
        uint8_t level = encodeDcaLevel(getValue(values, ids.dcaEnvLevelStartId + i * 2));

        if (i > 0 && getValue(values, ids.dcaEnvLevelStartId + i * 2) <
                     getValue(values, ids.dcaEnvLevelStartId + (i - 1) * 2))
            rate |= 0x80;
        if (i + 1 == sustainStage)
            level |= 0x80;

        data[static_cast<size_t>(offset + 7 + i * 2)] = rate;
        data[static_cast<size_t>(offset + 8 + i * 2)] = level;
    }

    // DCW (phase-distortion waveshape) envelope — previously hardcoded, now param-driven
    const int dcwLoop = juce::jlimit(0, 3, getValue(values, ids.dcwEnvLoopId));
    data[static_cast<size_t>(offset + 23)] = kLoopBytes[static_cast<size_t>(dcwLoop)];
    for (int i = 0; i < 8; ++i)
    {
        int uiR = getValue(values, ids.dcwEnvRateStartId  + i * 2);
        int uiL = getValue(values, ids.dcwEnvLevelStartId + i * 2);

        uint8_t rate  = static_cast<uint8_t>(scaleValue(juce::jlimit(0, 15, uiR), 15, 127));
        uint8_t level = static_cast<uint8_t>(scaleValue(juce::jlimit(0, 15, uiL), 15, 127));

        if (i > 0 && uiL < getValue(values, ids.dcwEnvLevelStartId + (i - 1) * 2))
            rate |= 0x80;
        if (i + 1 == sustainStage)
            level |= 0x80;

        data[static_cast<size_t>(offset + 24 + i * 2)] = rate;
        data[static_cast<size_t>(offset + 25 + i * 2)] = level;
    }

    const int dcoLoop = juce::jlimit(0, 3, getValue(values, ids.dcoEnvLoopId));
    data[static_cast<size_t>(offset + 40)] = kLoopBytes[static_cast<size_t>(dcoLoop)];
    for (int i = 0; i < 8; ++i)
    {
        uint8_t rate  = encodeDcoRate(getValue(values, ids.dcoEnvRateStartId + i * 2));
        uint8_t level = encodeDcoLevel(getValue(values, ids.dcoEnvLevelStartId + i * 2));

        if (i > 0 && getValue(values, ids.dcoEnvLevelStartId + i * 2) <
                     getValue(values, ids.dcoEnvLevelStartId + (i - 1) * 2))
            rate |= 0x80;
        if (i + 1 == sustainStage)
            level |= 0x80;

        data[static_cast<size_t>(offset + 41 + i * 2)] = rate;
        data[static_cast<size_t>(offset + 42 + i * 2)] = level;
    }
}

void unpackLine(const std::array<uint8_t, kCzPackedToneBytes>& data,
                int offset,
                const LineParamIds& ids,
                std::map<int, int>& result,
                bool decodeMod)
{
    const uint16_t mfw =
        static_cast<uint16_t>((data[static_cast<size_t>(offset)] << 8) |
                              data[static_cast<size_t>(offset + 1)]);

    result[ids.waveId] = static_cast<int>((mfw >> 13) & 0x07);
    if (decodeMod)
        decodeModulation(static_cast<uint8_t>((mfw >> 3) & 0x07), result);

    result[ids.dcaKeyTrackId] = decodeKeyFollow(data[static_cast<size_t>(offset + 2)] & 0x0F, 7);
    result[ids.dcoKeyTrackId] = ((data[static_cast<size_t>(offset + 4)] & 0x0F) > 0) ? 1 : 0;

    for (int i = 0; i < 8; ++i)
    {
        result[ids.dcaEnvRateStartId + i * 2]  = decodeDcaRate(static_cast<uint8_t>(data[static_cast<size_t>(offset + 7  + i * 2)] & 0x7F));
        result[ids.dcaEnvLevelStartId + i * 2] = decodeDcaLevel(static_cast<uint8_t>(data[static_cast<size_t>(offset + 8  + i * 2)] & 0x7F));
    }
    result[ids.dcaEnvLoopId] = 0; // loop decode not yet mapped from sysex

    for (int i = 0; i < 8; ++i)
    {
        result[ids.dcwEnvRateStartId  + i * 2] = descaleValue(static_cast<int>(data[static_cast<size_t>(offset + 24 + i * 2)] & 0x7F), 15, 127);
        result[ids.dcwEnvLevelStartId + i * 2] = descaleValue(static_cast<int>(data[static_cast<size_t>(offset + 25 + i * 2)] & 0x7F), 15, 127);
    }
    result[ids.dcwEnvLoopId] = 0;

    for (int i = 0; i < 8; ++i)
    {
        result[ids.dcoEnvRateStartId + i * 2]  = decodeDcoRate(static_cast<uint8_t>(data[static_cast<size_t>(offset + 41 + i * 2)] & 0x7F));
        result[ids.dcoEnvLevelStartId + i * 2] = decodeDcoLevel(static_cast<uint8_t>(data[static_cast<size_t>(offset + 42 + i * 2)] & 0x7F));
    }
    result[ids.dcoEnvLoopId] = 0;
}
} // namespace

CZ101Profile::CZ101Profile() { buildParameterList(); }

void CZ101Profile::buildParameterList()
{
    auto add = [&](int id, juce::String name, juce::String section,
                   int mn, int mx, int def,
                   juce::StringArray labels = {},
                   std::function<juce::String(int)> displayText = {})
    {
        params.push_back({ id, name, section, mn, mx, def, labels, std::move(displayText) });
    };

    juce::StringArray dcoWaves { "Saw","Sq+Noise","Pulse","D.Pulse",
                                 "Saw+Tri","Reso 1","Reso 2","Reso 3" };
    juce::StringArray loopModes { "Off","Loop 1-3","Loop 1-4","Loop 1-2" };

    add(L1_DCO_WAVE,    "Waveform",   "Line 1 DCO", 0, 7,  0, dcoWaves);
    add(L1_DCO_OCTAVE,  "Octave",     "Line 1 DCO", 0, 2,  1, { "16'","8'","4'" });
    add(L1_RING_MOD,    "Ring Mod",   "Line 1 DCO", 0, 1,  0, { "Off","On" });
    add(L1_NOISE,       "Noise Mix",  "Line 1 DCO", 0, 1,  0, { "Off","On" });
    add(L1_KEY_TRACK,   "Key Track",  "Line 1 DCO", 0, 1,  1, { "Off","On" });
    add(L1_DETUNE,      "Detune",     "Line 1 DCO", 0, 15, 7);
    add(L1_VIBRATO_WAVE,"Vib Wave",   "Line 1 DCO", 0, 2,  2, { "Saw","Square","Sine" });
    add(L1_VIBRATO_DELAY,"Vib Delay", "Line 1 DCO", 0, 15, 0);
    add(L1_VIBRATO_RATE, "Vib Rate",  "Line 1 DCO", 0, 15, 8);
    add(L1_VIBRATO_DEPTH,"Vib Depth", "Line 1 DCO", 0, 15, 0);

    for (int i = 0; i < 8; ++i)
    {
        add(L1_DCO_ENV_R1 + i * 2, juce::String("Stage ") + juce::String(i + 1) + " Rate",
            "Line 1 DCO Env", 0, 15, 8);
        add(L1_DCO_ENV_L1 + i * 2, juce::String("Stage ") + juce::String(i + 1) + " Level",
            "Line 1 DCO Env", 0, 15, 0);
    }
    add(L1_DCO_ENV_LOOP, "Loop", "Line 1 DCO Env", 0, 3, 0, loopModes);

    // Brass ENS.1 DCA Line 1: attack/decay to zero (sustain at stage 4 = 0)
    static constexpr int kDca1Rates[]  = { 12, 5, 12, 9, 8, 8, 8, 8 };
    static constexpr int kDca1Levels[] = { 15, 14, 8, 0, 0, 0, 0, 0 };
    for (int i = 0; i < 8; ++i)
    {
        add(L1_DCA_ENV_R1 + i * 2, juce::String("Stage ") + juce::String(i + 1) + " Rate",
            "Line 1 DCA Env", 0, 15, kDca1Rates[i]);
        add(L1_DCA_ENV_L1 + i * 2, juce::String("Stage ") + juce::String(i + 1) + " Level",
            "Line 1 DCA Env", 0, 15, kDca1Levels[i]);
    }
    add(L1_DCA_ENV_LOOP, "Loop",      "Line 1 DCA Env", 0, 3, 0, loopModes);
    add(L1_DCA_KEY_TRACK,"Vel Track", "Line 1 DCA Env", 0, 7, 2);

    // Line 1 DCW (phase-distortion waveshaper) envelope — controls tone color over time
    // Brass ENS.1 approximation: bright attack, moderate sustain
    static constexpr int kDcw1Rates[]  = { 8, 6, 5, 4, 8, 8, 8, 8 };
    static constexpr int kDcw1Levels[] = { 15, 15, 8, 0, 0, 0, 0, 0 };
    for (int i = 0; i < 8; ++i)
    {
        add(L1_DCW_ENV_R1 + i * 2, juce::String("Stage ") + juce::String(i + 1) + " Rate",
            "Line 1 DCW Env", 0, 15, kDcw1Rates[i]);
        add(L1_DCW_ENV_L1 + i * 2, juce::String("Stage ") + juce::String(i + 1) + " Level",
            "Line 1 DCW Env", 0, 15, kDcw1Levels[i]);
    }
    add(L1_DCW_ENV_LOOP, "Loop", "Line 1 DCW Env", 0, 3, 0, loopModes);

    add(L2_DCO_WAVE,    "Waveform",   "Line 2 DCO", 0, 7, 0, dcoWaves);
    add(L2_DCO_OCTAVE,  "Octave",     "Line 2 DCO", 0, 2, 1, { "16'","8'","4'" });
    add(L2_KEY_TRACK,   "Key Track",  "Line 2 DCO", 0, 1, 1, { "Off","On" });

    for (int i = 0; i < 8; ++i)
    {
        add(L2_DCO_ENV_R1 + i * 2, juce::String("Stage ") + juce::String(i + 1) + " Rate",
            "Line 2 DCO Env", 0, 15, 8);
        add(L2_DCO_ENV_L1 + i * 2, juce::String("Stage ") + juce::String(i + 1) + " Level",
            "Line 2 DCO Env", 0, 15, 0);
    }
    add(L2_DCO_ENV_LOOP, "Loop", "Line 2 DCO Env", 0, 3, 0, loopModes);

    // Brass ENS.1 DCA Line 2: full sustain approximation (Sus=Stage1 → hold L=15 through stage 4)
    static constexpr int kDca2Rates[]  = { 12, 8, 8, 8, 5, 12, 9, 8 };
    static constexpr int kDca2Levels[] = { 15, 15, 15, 15, 14, 8, 0, 0 };
    for (int i = 0; i < 8; ++i)
    {
        add(L2_DCA_ENV_R1 + i * 2, juce::String("Stage ") + juce::String(i + 1) + " Rate",
            "Line 2 DCA Env", 0, 15, kDca2Rates[i]);
        add(L2_DCA_ENV_L1 + i * 2, juce::String("Stage ") + juce::String(i + 1) + " Level",
            "Line 2 DCA Env", 0, 15, kDca2Levels[i]);
    }
    add(L2_DCA_ENV_LOOP, "Loop",      "Line 2 DCA Env", 0, 3, 0, loopModes);
    add(L2_DCA_KEY_TRACK,"Vel Track", "Line 2 DCA Env", 0, 7, 2);

    // Line 2 DCW envelope — sustained at full level to match Brass ENS.1 Line 2 behaviour
    static constexpr int kDcw2Rates[]  = { 8, 8, 8, 8, 6, 8, 8, 8 };
    static constexpr int kDcw2Levels[] = { 15, 15, 15, 15, 8, 0, 0, 0 };
    for (int i = 0; i < 8; ++i)
    {
        add(L2_DCW_ENV_R1 + i * 2, juce::String("Stage ") + juce::String(i + 1) + " Rate",
            "Line 2 DCW Env", 0, 15, kDcw2Rates[i]);
        add(L2_DCW_ENV_L1 + i * 2, juce::String("Stage ") + juce::String(i + 1) + " Level",
            "Line 2 DCW Env", 0, 15, kDcw2Levels[i]);
    }
    add(L2_DCW_ENV_LOOP, "Loop", "Line 2 DCW Env", 0, 3, 0, loopModes);

    add(LINE_SELECT,  "Line Select", "Global", 0, 2,  2, { "Line 1","Line 2","Both" });
    add(DETUNE_SIGN,  "Det. Sign",  "Global", 0, 1,  0, { "+","-" });
    add(DETUNE_OCT,   "Det. Oct",   "Global", 0, 3,  0, { "0","1","2","3" });
    add(DETUNE_NOTE,  "Det. Note",  "Global", 0, 11, 7);
}

std::vector<juce::String> CZ101Profile::getSections() const
{
    return { "Line 1 DCO","Line 1 DCO Env","Line 1 DCW Env","Line 1 DCA Env",
             "Line 2 DCO","Line 2 DCO Env","Line 2 DCW Env","Line 2 DCA Env",
             "Global" };
}

std::vector<PageDef> CZ101Profile::getPages() const
{
    return {
        { "Line 1", { "Line 1 DCO", "Line 1 DCO Env", "Line 1 DCW Env", "Line 1 DCA Env" } },
        { "Line 2", { "Line 2 DCO", "Line 2 DCO Env", "Line 2 DCW Env", "Line 2 DCA Env" } },
        { "Global", { "Global" } },
    };
}

std::array<uint8_t, kCzPackedToneBytes> CZ101Profile::packToneData(const std::map<int, int>& values) const
{
    std::array<uint8_t, kCzPackedToneBytes> data{};

    data[0] = static_cast<uint8_t>((encodeLineSelect(getValue(values, LINE_SELECT)) & 0x03)
                                   | ((getValue(values, L1_DCO_OCTAVE) & 0x03) << 2));
    data[1] = static_cast<uint8_t>(getValue(values, DETUNE_SIGN) != 0 ? 1 : 0);

    int fine = scaleValue(juce::jlimit(0, 15, getValue(values, L1_DETUNE)), 15, 60);
    if (fine >= 46) fine += 3;
    else if (fine >= 31) fine += 2;
    else if (fine >= 16) fine += 1;
    data[2] = static_cast<uint8_t>(juce::jlimit(0, 255, fine << 2));

    const int detuneOct  = juce::jlimit(0, 3,  getValue(values, DETUNE_OCT));
    const int detuneNote = juce::jlimit(0, 11, getValue(values, DETUNE_NOTE));
    data[3] = static_cast<uint8_t>(detuneOct * 12 + detuneNote);

    switch (getValue(values, L1_VIBRATO_WAVE))
    {
        case 0: data[4] = 0x04; break;
        case 1: data[4] = 0x02; break;
        default: data[4] = 0x08; break;
    }

    encodeApproxTriplet(data, 5, getValue(values, L1_VIBRATO_DELAY));
    encodeApproxTriplet(data, 8, getValue(values, L1_VIBRATO_RATE));
    encodeApproxTriplet(data, 11, getValue(values, L1_VIBRATO_DEPTH));

    const uint8_t modulation = encodeModulation(values);
    packLine(data, 14, kLine1, values, modulation);
    packLine(data, 71, kLine2, values, 0);

    return data;
}

juce::MidiMessage CZ101Profile::buildParameterChange(int /*paramId*/, int /*value*/, int /*deviceId*/) const
{
    jassertfalse;
    return buildDumpRequest();
}

juce::MidiMessage CZ101Profile::buildToneSend(const std::map<int,int>& paramValues,
                                              int toneNum,
                                              int deviceId) const
{
    auto toneData = packToneData(paramValues);
    const uint8_t channelByte = static_cast<uint8_t>(0x70 + juce::jlimit(0, 15, deviceId));

    std::vector<uint8_t> msg;
    msg.reserve(static_cast<size_t>(8 + kCzNibbleBodyBytes));
    msg.insert(msg.end(), {
        0xF0, 0x44, 0x00, 0x00,
        channelByte,
        0x20,
        static_cast<uint8_t>(toneNum & 0x7F)
    });

    for (const auto raw : toneData)
        appendNybblized(msg, raw);

    msg.push_back(0xF7);
    return juce::MidiMessage(msg.data(), static_cast<int>(msg.size()));
}

juce::MidiMessage CZ101Profile::buildDumpRequest(int deviceId) const
{
    const uint8_t channelByte = static_cast<uint8_t>(0x70 + juce::jlimit(0, 15, deviceId));
    const uint8_t data[] = {
        0xF0, 0x44, 0x00, 0x00,
        channelByte, 0x10, kCzWorkingMemory,
        channelByte, 0x31, 0xF7
    };
    return juce::MidiMessage(data, sizeof(data));
}

bool CZ101Profile::isSysExForThisSynth(const juce::MidiMessage& msg) const
{
    if (!msg.isSysEx()) return false;
    const uint8_t* d = msg.getSysExData();
    const int sz = msg.getSysExDataSize();
    return sz >= 5
        && d[0] == 0x44
        && d[1] == 0x00
        && d[2] == 0x00
        && d[3] >= 0x70
        && d[3] <= 0x7F;
}

std::map<int, int> CZ101Profile::parseSysEx(const juce::MidiMessage& msg) const
{
    std::map<int, int> result;
    if (!isSysExForThisSynth(msg)) return result;

    const uint8_t* d = msg.getSysExData();
    const int sz = msg.getSysExDataSize();

    int payloadStart = -1;
    if (sz >= (5 + kCzNibbleBodyBytes) && d[4] == 0x30)
        payloadStart = 5;
    else if (sz >= (6 + kCzNibbleBodyBytes) && (d[4] == 0x20 || d[4] == 0x21))
        payloadStart = 6;
    else
        return result;

    std::array<uint8_t, kCzPackedToneBytes> tone{};
    for (int i = 0; i < kCzPackedToneBytes; ++i)
        tone[static_cast<size_t>(i)] = unnybblize(d[payloadStart + i * 2], d[payloadStart + i * 2 + 1]);

    result[LINE_SELECT]   = decodeLineSelect(static_cast<uint8_t>(tone[0] & 0x03));
    result[L1_DCO_OCTAVE] = (tone[0] >> 2) & 0x03;
    result[L2_DCO_OCTAVE] = result[L1_DCO_OCTAVE];
    result[DETUNE_SIGN]   = tone[1] & 0x01;

    int fine = tone[2] >> 2;
    if (fine >= 49) fine -= 3;
    else if (fine >= 33) fine -= 2;
    else if (fine >= 17) fine -= 1;
    result[L1_DETUNE] = descaleValue(juce::jlimit(0, 60, fine), 15, 60);
    const int raw3 = juce::jlimit(0, 47, static_cast<int>(tone[3]));
    result[DETUNE_OCT]  = raw3 / 12;
    result[DETUNE_NOTE] = raw3 % 12;

    result[L1_VIBRATO_WAVE]  = decodeVibratoWave(tone[4]);
    result[L1_VIBRATO_DELAY] = decodeApproxTriplet(tone, 5);
    result[L1_VIBRATO_RATE]  = decodeApproxTriplet(tone, 8);
    result[L1_VIBRATO_DEPTH] = decodeApproxTriplet(tone, 11);

    unpackLine(tone, 14, kLine1, result, true);
    unpackLine(tone, 71, kLine2, result, false);

    // Loop params are set to 0 inside unpackLine (decode not yet implemented)

    return result;
}
