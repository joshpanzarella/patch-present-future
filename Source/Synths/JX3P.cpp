#include "JX3P.h"
#include <array>
#include <unordered_map>

// ---------------------------------------------------------------------------
// MIDI CC numbers — used as paramIds throughout.
// Source: Kiwi-3P Matrix User Manual v3.2, Continuous Controllers table.
// ---------------------------------------------------------------------------
enum KiwiCC : int
{
    // --- Performance ---
    CC_PORTAMENTO    = 0x05,
    CC_VOLUME        = 0x07,   // VCA Level (overall)

    // --- DCO-1 continuous ---
    CC_DCO1_TUNE     = 0x08,   // Coarse tune 0–24 (12 = centre, ±1 octave)
    CC_DCO1_LFO      = 0x09,   // LFO mod depth
    CC_DCO1_ENV      = 0x0A,   // ENV mod depth
    CC_DCO1_PW       = 0x0B,   // Pulse width
    CC_DCO1_PWM      = 0x0C,   // PWM amount
    CC_DCO1_DYN      = 0x0D,   // Velocity/dynamics depth

    // --- DCO-2 continuous ---
    CC_DCO2_TUNE     = 0x0E,   // Coarse tune 0–24
    CC_DCO2_FINE     = 0x0F,   // Fine tune 0–100 (~−50 → +50 cents)
    CC_DCO2_LFO      = 0x10,
    CC_DCO2_ENV      = 0x11,
    CC_DCO2_PW       = 0x12,
    CC_DCO2_PWM      = 0x13,
    CC_DCO2_DYN      = 0x14,

    // --- Mixer continuous ---
    CC_DCO_DETUNE    = 0x15,   // Note/unison detune
    CC_DCO_MIX       = 0x16,   // 0=all DCO1, 64=50/50, 127=all DCO2
    CC_MIX_ENV       = 0x17,   // Mix ENV depth
    CC_MIX_DYN       = 0x18,   // Mix dynamics depth

    // --- Chorus rate ---
    CC_CHORUS_RATE   = 0x19,

    // --- VCA continuous ---
    CC_VCA_DYN       = 0x1A,

    // --- VCF continuous ---
    CC_VCF_CUTOFF    = 0x1B,   // 0–127 (128 steps via CC; 4096 via SysEx)
    CC_VCF_RES       = 0x1C,
    CC_VCF_LFO       = 0x1D,
    CC_VCF_ENV       = 0x1E,
    CC_VCF_KEY       = 0x1F,
    CC_VCF_HPF       = 0x21,   // High-pass filter level
    CC_VCF_DYN       = 0x22,

    // --- ENV 1 ---
    CC_ENV1_ATK      = 0x23,
    CC_ENV1_DEC      = 0x24,
    CC_ENV1_SUS      = 0x25,
    // 0x26 = NRPN LSB (not supported)
    CC_ENV1_REL      = 0x27,

    // --- ENV 2 ---
    CC_ENV2_ATK      = 0x28,
    CC_ENV2_DEC      = 0x29,
    CC_ENV2_SUS      = 0x2A,
    CC_ENV2_REL      = 0x2B,

    // --- LFO 1 & 2 rate/delay ---
    CC_LFO1_RATE     = 0x2C,
    CC_LFO1_DELAY    = 0x2D,
    CC_LFO2_RATE     = 0x2E,
    CC_LFO2_DELAY    = 0x2F,

    // --- LFO 3 rate/delay ---
    CC_LFO3_RATE     = 0x30,
    CC_LFO3_DELAY    = 0x31,

    // --- VCA LFO level + ENV 3 ---
    CC_VCA_LFO_LVL   = 0x3A,
    CC_ENV3_ATK      = 0x3B,
    CC_ENV3_DEC      = 0x3C,
    CC_ENV3_SUS      = 0x3D,
    CC_ENV3_REL      = 0x3E,
    CC_ANALOG_FEEL   = 0x3F,

    // --- Stepped: DCO-1 ---
    // Range:   0–31=16', 32–63=8', 64–127=4'
    CC_DCO1_RANGE    = 0x41,
    // Wave:    0–31=Saw, 32–47=Pulse, 48–63=Square, 64–79=Saw+Pulse,
    //          80–95=Saw+Square, 96–127=Saw+Pulse+Square
    CC_DCO1_WAVE     = 0x42,
    // LFO Src: 0–31=LFO1, 32–63=LFO2, 64–127=LFO3
    CC_DCO1_LFO_SRC  = 0x43,
    // ENV Src: 0–15=ENV1, 16–31=ENV1 Inv, 32–47=ENV2, 48–63=ENV2 Inv,
    //          64–79=ENV3, 80–127=ENV3 Inv
    CC_DCO1_ENV_SRC  = 0x44,

    // --- Stepped: DCO-2 ---
    CC_DCO2_RANGE    = 0x46,
    // Wave:    0–31=Saw, 32–47=Pulse, 48–63=Square, 64–79=Noise,
    //          80–95=Saw+Pulse, 96–111=Saw+Square, 112–127=Saw+Pulse+Square
    CC_DCO2_WAVE     = 0x47,
    CC_DCO2_LFO_SRC  = 0x48,
    CC_DCO2_ENV_SRC  = 0x49,

    // --- Stepped: VCF ---
    // LFO Src: 0–31=LFO1, 32–63=LFO2, 64–127=LFO3
    CC_VCF_LFO_SRC   = 0x4B,
    // ENV Src: same encoding as DCO1_ENV_SRC
    CC_VCF_ENV_SRC   = 0x4C,

    // --- Stepped: VCA ---
    // Mode:    0–31=Gate, 32–63=ENV1, 64–95=ENV2, 96–127=ENV3
    CC_VCA_MODE      = 0x4D,
    // LFO Src: 0–31=LFO1, 32–63=LFO2, 64–127=LFO3
    CC_VCA_LFO_SRC   = 0x4E,

    // --- Stepped: LFO waveforms ---
    // Wave: 0–15=Sine, 16–31=Tri, 32–47=Square, 48–63=Saw,
    //       64–79=Rev Saw, 80–95=Random, 96–127=Fast Random
    CC_LFO1_WAVE     = 0x4F,
    CC_LFO2_WAVE     = 0x50,
    CC_LFO3_WAVE     = 0x51,

    // --- Stepped: misc ---
    // XMod:  0–31=Off, 32–63=Sync1, 64–95=Sync2, 96–127=Metal
    CC_XMOD          = 0x54,
    // Voice: 0–15=Poly Single, 16–31=Poly Dual, 32–47=Poly Triple,
    //        48–63=Unison, 64–127=Solo
    CC_VOICE_MODE    = 0x55,

    // --- Stepped: PWM sources ---
    // 0–31=ENV1, 32–63=ENV3, 64–95=LFO1, 96–127=LFO2
    CC_DCO1_PWM_SRC  = 0x5C,
    CC_DCO2_PWM_SRC  = 0x5D,

    // --- Stepped: voice behaviour ---
    // Steal: 0–15=Oldest, 16–31=Newest, 32–47=Highest,
    //        48–63=Lowest, 64–79=Quietest, 80–127=No Steal
    CC_VOICE_STEAL   = 0x5F,
    // Env:   0–63=Staccato, 64–127=Legato
    CC_VOICE_LEGATO  = 0x66,

    // --- Stepped: mix / chorus ---
    // Mix ENV Src: same encoding as DCO1_ENV_SRC
    CC_MIX_ENV_SRC   = 0x69,
    // Chorus: 0–31=Off, 32–63=Auto, 64–127=Manual
    CC_CHORUS        = 0x6A,

    // --- Linked Sequence ---
    // Value 0=None, 1–8=Load Seq 1–8 when tone is selected.  Stored in dump $6C.
    CC_LOAD_SEQ      = 0x52,

    // --- Arpeggiator ---
    // Mode:   0–15=Up, 16–31=Down, 32–47=U+D, 48–63=Random, 64–127=As Played
    CC_ARP_MODE      = 0x56,
    // Range:  0–31=1Oct, 32–63=2Oct, 64–95=3Oct, 96–127=4Oct
    CC_ARP_RANGE     = 0x57,
    // Divide: 0–9=Half, 10–19=Qtr, 20–29=8th, 30–39=8th½Sw, 40–49=8thFSw,
    //         50–59=8thTrip, 60–69=16th, 70–79=16th½Sw, 80–89=16thFSw,
    //         90–99=16thTrip, 100–109=32nd, 110–119=32ndTrip, 120–127=64thTrip
    CC_ARP_DIV       = 0x58,

    // --- Sequencer ---
    // Same divide encoding as CC_ARP_DIV
    CC_SEQ_DIV       = 0x59,
};

// ---------------------------------------------------------------------------
// Direct SysEx $0E mappings: CC paramId → tone-dump byte offset.
// For these params, buildParameterChange() sends:
//   F0 00 21 16 60 08 0E [offset] [value] F7
// The logical value IS the dump byte value (0–127 for continuous,
// 0–N for simple bit-fields that are not packed with other params).
// ---------------------------------------------------------------------------
static const std::unordered_map<int, int> kCCToDumpOffset =
{
    // continuous 0–127
    { CC_PORTAMENTO,   0x6B },
    { CC_VOLUME,       0x31 },
    { CC_DCO1_TUNE,    0x11 },
    { CC_DCO1_LFO,     0x12 },
    { CC_DCO1_ENV,     0x13 },
    { CC_DCO1_PW,      0x14 },
    { CC_DCO1_PWM,     0x15 },
    { CC_DCO1_DYN,     0x16 },
    { CC_DCO2_TUNE,    0x19 },
    { CC_DCO2_FINE,    0x1A },
    { CC_DCO2_LFO,     0x1B },
    { CC_DCO2_ENV,     0x1C },
    { CC_DCO2_PW,      0x1D },
    { CC_DCO2_PWM,     0x1E },
    { CC_DCO2_DYN,     0x1F },
    { CC_DCO_DETUNE,   0x22 },
    { CC_DCO_MIX,      0x23 },
    { CC_MIX_ENV,      0x24 },
    { CC_MIX_DYN,      0x25 },
    { CC_CHORUS_RATE,  0x73 },
    { CC_VCA_DYN,      0x33 },
    { CC_VCA_LFO_LVL,  0x32 },
    { CC_VCF_LFO,      0x2C },
    { CC_VCF_ENV,      0x2D },
    { CC_VCF_KEY,      0x2E },
    { CC_VCF_HPF,      0x27 },
    { CC_VCF_DYN,      0x2F },
    // ENV ADSR stages use CC for real-time control, not SysEx $0E.
    // $0E writes to stored tone memory only; CC modulates the live engine.
    // CC_ENV1_ATK/DEC/SUS/REL = 0x23-0x27, ENV2 = 0x28-0x2B, ENV3 = 0x3B-0x3E
    { CC_LFO1_RATE,    0x60 },
    { CC_LFO1_DELAY,   0x61 },
    { CC_LFO2_RATE,    0x64 },
    { CC_LFO2_DELAY,   0x65 },
    { CC_LFO3_RATE,    0x68 },
    { CC_LFO3_DELAY,   0x69 },
    { CC_ANALOG_FEEL,  0x72 },
    { CC_LOAD_SEQ,     0x6C },   // 0=None, 1–8=Seq 1–8
    // Stepped but NOT packed with other params — logical index == dump byte value
    { CC_XMOD,         0x20 },   // 0–3: Off / Sync1 / Sync2 / Metal
    { CC_VOICE_STEAL,  0x6E },   // 0–5: steal modes
    { CC_CHORUS,       0x74 },   // 0–2: Off / Auto / Manual
    { CC_LFO1_WAVE,    0x5F },   // 0–6: wave types
    { CC_LFO2_WAVE,    0x63 },
    { CC_LFO3_WAVE,    0x67 },
};

// ---------------------------------------------------------------------------
// CC value to send for each logical step index (for packed CC parameters).
// These params share a dump byte with others, so we fall back to CC.
// ---------------------------------------------------------------------------
static const std::unordered_map<int, std::vector<int>> kStepCC =
{
    { CC_DCO1_RANGE,   { 0, 32, 64 } },
    { CC_DCO1_WAVE,    { 0, 32, 48, 64, 80, 96 } },
    { CC_DCO1_LFO_SRC, { 0, 32, 64 } },
    { CC_DCO1_ENV_SRC, { 0, 16, 32, 48, 64, 80 } },
    { CC_DCO2_RANGE,   { 0, 32, 64 } },
    { CC_DCO2_WAVE,    { 0, 32, 48, 64, 80, 96, 112 } },
    { CC_DCO2_LFO_SRC, { 0, 32, 64 } },
    { CC_DCO2_ENV_SRC, { 0, 16, 32, 48, 64, 80 } },
    { CC_VCF_LFO_SRC,  { 0, 32, 64 } },
    { CC_VCF_ENV_SRC,  { 0, 16, 32, 48, 64, 80 } },
    { CC_VCA_MODE,     { 0, 32, 64, 96 } },
    { CC_VCA_LFO_SRC,  { 0, 32, 64 } },
    { CC_LFO1_WAVE,    { 0, 16, 32, 48, 64, 80, 96 } },
    { CC_LFO2_WAVE,    { 0, 16, 32, 48, 64, 80, 96 } },
    { CC_LFO3_WAVE,    { 0, 16, 32, 48, 64, 80, 96 } },
    { CC_XMOD,         { 0, 32, 64, 96 } },
    { CC_VOICE_MODE,   { 0, 16, 32, 48, 64 } },
    { CC_DCO1_PWM_SRC, { 0, 32, 64, 96 } },
    { CC_DCO2_PWM_SRC, { 0, 32, 64, 96 } },
    { CC_VOICE_STEAL,  { 0, 16, 32, 48, 64, 80 } },
    { CC_VOICE_LEGATO, { 0, 64 } },
    { CC_MIX_ENV_SRC,  { 0, 16, 32, 48, 64, 80 } },
    { CC_CHORUS,       { 0, 32, 64 } },
    // Arp / Seq
    { CC_ARP_MODE,     { 0, 16, 32, 48, 64 } },
    { CC_ARP_RANGE,    { 0, 32, 64, 96 } },
    // 13 clock divisions; each range spans 10 CC values → use start of each range
    { CC_ARP_DIV,      { 0, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 110, 120 } },
    { CC_SEQ_DIV,      { 0, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 110, 120 } },
};

// ---------------------------------------------------------------------------
// Matrix routing label sets.
// Sources: 14 options (0–13).  Destinations: 24 options (0–23).
// Values stored as raw index in the tone dump byte.
// ---------------------------------------------------------------------------
// Matrix Source Types — Table 2, indices 0–28 (29 sources)
static const juce::StringArray kMatrixSrc {
    "Off",                     //  0
    "Bend Up",                 //  1
    "Bend Down",               //  2
    "Bend Full",               //  3
    "Midi Mod",                //  4
    "Key Down Vel",            //  5
    "Key Up Vel",              //  6
    "Key Note",                //  7
    "LFO1 (bipolar)",          //  8
    "LFO1 (unipolar)",         //  9
    "LFO2 (bipolar)",          // 10
    "LFO2 (unipolar)",         // 11
    "LFO3 (bipolar)",          // 12
    "LFO3 (unipolar)",         // 13
    "ENV 1",                   // 14
    "ENV 2",                   // 15
    "ENV 3",                   // 16
    "MidiCC #1",               // 17
    "MidiCC #2",               // 18
    "MidiCC #3",               // 19
    "MidiCC #4",               // 20
    "MidiCC #5",               // 21
    "MidiCC #6",               // 22
    "Chan Aftertouch",         // 23
    "Note Aftertouch",         // 24
    "Keyboard Gate",           // 25
    "Midi Hold",               // 26
    "Hold Pedal",              // 27
    "LFO Trig Button"          // 28
};

// Matrix Destination Types — Table 2, indices 0–39 (40 destinations)
static const juce::StringArray kMatrixDst {
    "Off",                     //  0
    "DCO1 Freq",               //  1
    "DCO2 Freq",               //  2
    "All DCO Freq",            //  3
    "DCO1 Range",              //  4
    "DCO1 Wave",               //  5
    "DCO1 LFO Level",          //  6
    "DCO1 ENV Level",          //  7
    "DCO1 PW",                 //  8
    "DCO1 PWM",                //  9
    "DCO2 Range",              // 10
    "DCO2 Wave",               // 11
    "DCO2 LFO Level",          // 12
    "DCO2 ENV Level",          // 13
    "DCO2 PW",                 // 14
    "DCO2 PWM",                // 15
    "Mix Level",               // 16
    "DCO Detune",              // 17
    "VCF High Pass",           // 18
    "VCF Cutoff",              // 19
    "VCF Resonance",           // 20
    "VCF LFO Level",           // 21
    "VCF ENV Level",           // 22
    "VCF Key Level",           // 23
    "VCA Level",               // 24
    "VCA LFO Level",           // 25
    "Portamento Rate",         // 26
    "LFO1 Rate",               // 27
    "LFO2 Rate",               // 28
    "LFO3 Rate",               // 29
    "ENV1 Attack",             // 30
    "ENV1 Decay",              // 31
    "ENV1 Release",            // 32
    "ENV2 Attack",             // 33
    "ENV2 Decay",              // 34
    "ENV2 Release",            // 35
    "ENV3 Attack",             // 36
    "ENV3 Decay",              // 37
    "ENV3 Release",            // 38
    "Chorus Rate"              // 39
};

// ---------------------------------------------------------------------------
// Reverse map: tone-dump byte offset → (CC number, step-decode function)
// Used in parseSysEx for command $04 and $0E.
// For continuous params, value passes through directly.
// For packed/stepped params, we decode the CC-equivalent logical value.
// ---------------------------------------------------------------------------
static int dumpByteToLogical(int dumpOffset, int rawByte)
{
    switch (dumpOffset)
    {
        // DCO1 Wave/Range: 000wxyzz  (zz=range, y=saw, x=pulse, w=square)
        case 0x10:
        {
            int range = rawByte & 0x03;         // 0=16', 1=8', 2=4'
            // We return range as the "last set" — wave and range are separate params
            // We can't decode both from one call; caller handles via CC_DCO1_RANGE only.
            return range;
        }
        // DCO1 Coarse Tune
        case 0x11: return rawByte & 0x7F;
        // DCO1 LFO Depth
        case 0x12: return rawByte & 0x7F;
        // DCO1 ENV Depth
        case 0x13: return rawByte & 0x7F;
        // DCO1 PW
        case 0x14: return rawByte & 0x7F;
        // DCO1 PWM Depth
        case 0x15: return rawByte & 0x7F;
        // DCO1 DYN
        case 0x16: return rawByte & 0x7F;
        // DCO2 Coarse Tune
        case 0x19: return rawByte & 0x7F;
        // DCO2 Fine Tune
        case 0x1A: return rawByte & 0x7F;
        // DCO2 LFO Depth
        case 0x1B: return rawByte & 0x7F;
        // DCO2 ENV Depth
        case 0x1C: return rawByte & 0x7F;
        // DCO2 PW
        case 0x1D: return rawByte & 0x7F;
        // DCO2 PWM Depth
        case 0x1E: return rawByte & 0x7F;
        // DCO2 DYN
        case 0x1F: return rawByte & 0x7F;
        // DCO Cross Mod: 00=Off, 01=Sync1, 10=Sync2, 11=Metal
        case 0x20: return rawByte & 0x03;
        // Detune
        case 0x22: return rawByte & 0x7F;
        // DCO Mix
        case 0x23: return rawByte & 0x7F;
        // Mix ENV Depth
        case 0x24: return rawByte & 0x7F;
        // Mix DYN
        case 0x25: return rawByte & 0x7F;
        // HPF
        case 0x27: return rawByte & 0x7F;
        // VCF Cutoff (Hi byte of 12-bit pair, treat as 5 MSBs → scale to 0-127)
        case 0x28: return ((rawByte & 0x1F) << 2);
        // VCF Resonance Hi
        case 0x2A: return ((rawByte & 0x1F) << 2);
        // VCF LFO Depth
        case 0x2C: return rawByte & 0x7F;
        // VCF ENV Depth
        case 0x2D: return rawByte & 0x7F;
        // VCF Key Mod
        case 0x2E: return rawByte & 0x7F;
        // VCF DYN
        case 0x2F: return rawByte & 0x7F;
        // VCA Level
        case 0x31: return rawByte & 0x7F;
        // VCA LFO Level
        case 0x32: return rawByte & 0x7F;
        // VCA DYN
        case 0x33: return rawByte & 0x7F;
        // ENV 1
        case 0x53: return rawByte & 0x7F;
        case 0x54: return rawByte & 0x7F;
        case 0x55: return rawByte & 0x7F;
        case 0x56: return rawByte & 0x7F;
        // ENV 2
        case 0x57: return rawByte & 0x7F;
        case 0x58: return rawByte & 0x7F;
        case 0x59: return rawByte & 0x7F;
        case 0x5A: return rawByte & 0x7F;
        // ENV 3
        case 0x5B: return rawByte & 0x7F;
        case 0x5C: return rawByte & 0x7F;
        case 0x5D: return rawByte & 0x7F;
        case 0x5E: return rawByte & 0x7F;
        // LFO 1 Wave (000=Sine,001=Tri,010=Square,011=Saw,100=RevSaw,101=Rnd,110=FastRnd)
        case 0x5F: return rawByte & 0x07;
        // LFO 1 Rate
        case 0x60: return rawByte & 0x7F;
        // LFO 1 Delay
        case 0x61: return rawByte & 0x7F;
        // LFO 2 Wave
        case 0x63: return rawByte & 0x07;
        // LFO 2 Rate
        case 0x64: return rawByte & 0x7F;
        // LFO 2 Delay
        case 0x65: return rawByte & 0x7F;
        // LFO 3 Wave
        case 0x67: return rawByte & 0x07;
        // LFO 3 Rate
        case 0x68: return rawByte & 0x7F;
        // LFO 3 Delay
        case 0x69: return rawByte & 0x7F;
        // Portamento
        case 0x6B: return rawByte & 0x7F;
        // Voice Mode 1: yyy=mode, w=legato
        case 0x6D: return rawByte & 0x07;  // voice mode only
        // Voice Mode 2: steal
        case 0x6E: return rawByte & 0x07;
        // Analog Feel
        case 0x72: return rawByte & 0x7F;
        // Chorus Rate
        case 0x73: return rawByte & 0x7F;
        // Chorus Control: 00=Off, 01=Auto, 10=Manual
        case 0x74: return rawByte & 0x03;
        default:   return rawByte & 0x7F;
    }
}

// Map tone-dump byte offset → CC number (best-effort; packed fields map to
// the primary parameter they contain)
static int dumpOffsetToCC(int offset)
{
    switch (offset)
    {
        case 0x10: return CC_DCO1_RANGE;   // range bits; wave requires separate handling
        case 0x11: return CC_DCO1_TUNE;
        case 0x12: return CC_DCO1_LFO;
        case 0x13: return CC_DCO1_ENV;
        case 0x14: return CC_DCO1_PW;
        case 0x15: return CC_DCO1_PWM;
        case 0x16: return CC_DCO1_DYN;
        case 0x18: return CC_DCO2_RANGE;   // range bits
        case 0x19: return CC_DCO2_TUNE;
        case 0x1A: return CC_DCO2_FINE;
        case 0x1B: return CC_DCO2_LFO;
        case 0x1C: return CC_DCO2_ENV;
        case 0x1D: return CC_DCO2_PW;
        case 0x1E: return CC_DCO2_PWM;
        case 0x1F: return CC_DCO2_DYN;
        case 0x20: return CC_XMOD;
        case 0x22: return CC_DCO_DETUNE;
        case 0x23: return CC_DCO_MIX;
        case 0x24: return CC_MIX_ENV;
        case 0x25: return CC_MIX_DYN;
        case 0x27: return CC_VCF_HPF;
        case 0x28: return CC_VCF_CUTOFF;
        case 0x2A: return CC_VCF_RES;
        case 0x2C: return CC_VCF_LFO;
        case 0x2D: return CC_VCF_ENV;
        case 0x2E: return CC_VCF_KEY;
        case 0x2F: return CC_VCF_DYN;
        case 0x31: return CC_VOLUME;
        case 0x32: return CC_VCA_LFO_LVL;
        case 0x33: return CC_VCA_DYN;
        case 0x53: return CC_ENV1_ATK;
        case 0x54: return CC_ENV1_DEC;
        case 0x55: return CC_ENV1_SUS;
        case 0x56: return CC_ENV1_REL;
        case 0x57: return CC_ENV2_ATK;
        case 0x58: return CC_ENV2_DEC;
        case 0x59: return CC_ENV2_SUS;
        case 0x5A: return CC_ENV2_REL;
        case 0x5B: return CC_ENV3_ATK;
        case 0x5C: return CC_ENV3_DEC;
        case 0x5D: return CC_ENV3_SUS;
        case 0x5E: return CC_ENV3_REL;
        case 0x5F: return CC_LFO1_WAVE;
        case 0x60: return CC_LFO1_RATE;
        case 0x61: return CC_LFO1_DELAY;
        case 0x63: return CC_LFO2_WAVE;
        case 0x64: return CC_LFO2_RATE;
        case 0x65: return CC_LFO2_DELAY;
        case 0x67: return CC_LFO3_WAVE;
        case 0x68: return CC_LFO3_RATE;
        case 0x69: return CC_LFO3_DELAY;
        case 0x6B: return CC_PORTAMENTO;
        case 0x6C: return CC_LOAD_SEQ;
        case 0x6D: return CC_VOICE_MODE;
        case 0x6E: return CC_VOICE_STEAL;
        case 0x72: return CC_ANALOG_FEEL;
        case 0x73: return CC_CHORUS_RATE;
        case 0x74: return CC_CHORUS;
        default:   return -1;
    }
}

// ---------------------------------------------------------------------------
JX3PProfile::JX3PProfile()
{
    buildParameterList();
}

void JX3PProfile::buildParameterList()
{
    auto add = [&](int id, const char* name, const char* section,
                   int mn, int mx, int def,
                   juce::StringArray labels = {},
                   std::function<juce::String(int)> displayText = {})
    {
        params.push_back({ id, name, section, mn, mx, def, labels, std::move(displayText) });
    };

    static const juce::StringArray kLFOSrc   { "LFO 1", "LFO 2", "LFO 3" };
    static const juce::StringArray kENVSrc   { "ENV1", "ENV1 Inv", "ENV2", "ENV2 Inv", "ENV3", "ENV3 Inv" };
    static const juce::StringArray kLFOWave  { "Sine", "Tri", "Square", "Saw", "Rev Saw", "Random", "Fast Rnd" };
    // LFO Sync+Mode — 34 options.
    // Values 0–16 = sync 0–16 with Mode=Normal; 17–33 = same syncs with Mode=Plus (+).
    // Raw byte = (value < 17) ? (value << 1) : (((value-17) << 1) | 1)
    // Mode=Plus means LFO only modulates above the base note (unipolar positive).
    // paramIds 0x2000–0x2002 are SysEx-only; handled in buildParameterChange().
    static const juce::StringArray kLFOSync  {
        // Normal mode (bit 0 = 0)
        "Free Running",   "Sync 2 Notes",  "Sync Dot Whole", "Sync Whole",
        "Sync Dot Half",  "Sync Half",     "Sync Dot 1/4",   "Sync 1/4",
        "Sync Dot 1/8",   "Sync 1/4 Trip", "Sync 1/8",       "Sync 1/8 Trip",
        "Sync 1/16",      "Sync 1/16 Trip","Sync 1/32",      "Sync 1/32 Trip",
        "Sync 1/64 Trip",
        // Plus mode (bit 0 = 1) — LFO only modulates above base note
        "Free+ Running",  "Sync+ 2 Notes", "Sync+ Dot Whole","Sync+ Whole",
        "Sync+ Dot Half", "Sync+ Half",    "Sync+ Dot 1/4",  "Sync+ 1/4",
        "Sync+ Dot 1/8",  "Sync+ 1/4 Trip","Sync+ 1/8",     "Sync+ 1/8 Trip",
        "Sync+ 1/16",     "Sync+ 1/16 Trip","Sync+ 1/32",   "Sync+ 1/32 Trip",
        "Sync+ 1/64 Trip"
    };
    static const juce::StringArray kArpMode  { "Up", "Down", "Up+Down", "Random", "As Played" };
    static const juce::StringArray kArpRange { "1 Oct", "2 Oct", "3 Oct", "4 Oct" };
    static const juce::StringArray kClkDiv   {
        "Half", "Quarter", "8th",
        "8th ½Sw", "8th FSw", "8th Trip",
        "16th", "16th ½Sw", "16th FSw", "16th Trip",
        "32nd", "32nd Trip", "64th Trip"
    };
    static const juce::StringArray kLinkedSeq {
        "None",
        "Seq 1", "Seq 2", "Seq 3", "Seq 4",
        "Seq 5", "Seq 6", "Seq 7", "Seq 8"
    };
    // Global parameter label sets
    static const juce::StringArray kMidiInCh {
        "Ch 1","Ch 2","Ch 3","Ch 4","Ch 5","Ch 6","Ch 7","Ch 8",
        "Ch 9","Ch 10","Ch 11","Ch 12","Ch 13","Ch 14","Ch 15","Ch 16","Omni"
    };
    static const juce::StringArray kMidiCh {
        "Ch 1","Ch 2","Ch 3","Ch 4","Ch 5","Ch 6","Ch 7","Ch 8",
        "Ch 9","Ch 10","Ch 11","Ch 12","Ch 13","Ch 14","Ch 15","Ch 16"
    };
    static const juce::StringArray kRxTx   { "Off", "RX Only", "TX Only", "RX+TX" };
    static const juce::StringArray kOnOff  { "Off", "On" };
    static const juce::StringArray kClkSrc { "Internal", "MIDI" };
    static const juce::StringArray kSoftThru {
        "Stop All", "Pass All", "Pass nonCC", "Stop used CC"
    };
    static const juce::StringArray kGuitarMode {
        "Off",
        "On (Ch 1)", "On (Ch 2)", "On (Ch 3)", "On (Ch 4)", "On (Ch 5)",
        "On (Ch 6)", "On (Ch 7)", "On (Ch 8)", "On (Ch 9)", "On (Ch 10)"
    };
    static const juce::StringArray kWaveBoard {
        "None", "Kiwi-PW v1", "Kiwi-PW v2", "Reserved"
    };
    const auto formatSignedSemitones = [](int value)
    {
        const int semitones = value - 12;
        return juce::String(semitones > 0 ? "+" : "") + juce::String(semitones) + "st";
    };
    const auto formatSignedCents = [](int value)
    {
        const int cents = value - 50;
        return juce::String(cents > 0 ? "+" : "") + juce::String(cents) + "c";
    };
    const auto formatApproxHz = [](int value, int maxValue)
    {
        const double norm = juce::jlimit(0.0, 1.0, (double) value / juce::jmax(1, maxValue));
        const double hz = 20.0 * std::pow(1000.0, norm);
        if (hz >= 1000.0)
            return "~" + juce::String(hz / 1000.0, hz >= 10000.0 ? 0 : 1) + "k";
        return "~" + juce::String((int) std::round(hz)) + "hz";
    };
    const auto formatMasterTune = [](int value)
    {
        const int cents = value - 64;
        return juce::String(cents > 0 ? "+" : "") + juce::String(cents) + "c";
    };

    // ---- DCO-1 ----
    add(CC_DCO1_RANGE,   "Range",        "DCO-1", 0, 2,  1, { "16'", "8'", "4'" });
    add(CC_DCO1_WAVE,    "Wave",         "DCO-1", 0, 5,  1,
        { "Saw", "Pulse", "Square", "Saw+Pulse", "Saw+Sq", "Saw+P+Sq" });
    add(CC_DCO1_TUNE,    "Coarse Tune",  "DCO-1", 0, 24, 12, {}, formatSignedSemitones);
    add(CC_DCO1_LFO,     "LFO Depth",   "DCO-1", 0, 127, 0);
    add(CC_DCO1_LFO_SRC, "LFO Source",  "DCO-1", 0, 2,  0, kLFOSrc);
    add(CC_DCO1_ENV,     "ENV Depth",   "DCO-1", 0, 127, 0);
    add(CC_DCO1_ENV_SRC, "ENV Source",  "DCO-1", 0, 5,  0, kENVSrc);
    add(CC_DCO1_PW,      "PW",          "DCO-1", 0, 127, 64);
    add(CC_DCO1_PWM,     "PWM Depth",   "DCO-1", 0, 127, 0);
    add(CC_DCO1_PWM_SRC, "PWM Source",  "DCO-1", 0, 3,  0,
        { "ENV1", "ENV3", "LFO1", "LFO2" });
    add(CC_DCO1_DYN,     "DYN Depth",   "DCO-1", 0, 127, 0);

    // ---- DCO-2 ----
    add(CC_DCO2_RANGE,   "Range",        "DCO-2", 0, 2,  1, { "16'", "8'", "4'" });
    add(CC_DCO2_WAVE,    "Wave",         "DCO-2", 0, 6,  1,
        { "Saw", "Pulse", "Square", "Noise", "Saw+Pulse", "Saw+Sq", "Saw+P+Sq" });
    add(CC_DCO2_TUNE,    "Coarse Tune",  "DCO-2", 0, 24, 12, {}, formatSignedSemitones);
    add(CC_DCO2_FINE,    "Fine Tune",    "DCO-2", 0, 100, 50, {}, formatSignedCents);
    add(CC_DCO2_LFO,     "LFO Depth",   "DCO-2", 0, 127, 0);
    add(CC_DCO2_LFO_SRC, "LFO Source",  "DCO-2", 0, 2,  0, kLFOSrc);
    add(CC_DCO2_ENV,     "ENV Depth",   "DCO-2", 0, 127, 0);
    add(CC_DCO2_ENV_SRC, "ENV Source",  "DCO-2", 0, 5,  0, kENVSrc);
    add(CC_DCO2_PW,      "PW",          "DCO-2", 0, 127, 64);
    add(CC_DCO2_PWM,     "PWM Depth",   "DCO-2", 0, 127, 0);
    add(CC_DCO2_PWM_SRC, "PWM Source",  "DCO-2", 0, 3,  0,
        { "ENV1", "ENV3", "LFO1", "LFO2" });
    add(CC_DCO2_DYN,     "DYN Depth",   "DCO-2", 0, 127, 0);

    // ---- Cross & Mix ----
    add(CC_XMOD,         "Cross Mod",   "Mix", 0, 3,  0,
        { "Off", "Sync 1", "Sync 2", "Metal" });
    add(CC_DCO_MIX,      "DCO Mix",     "Mix", 0, 127, 64);
    add(CC_MIX_ENV,      "Mix ENV Dep", "Mix", 0, 127, 0);
    add(CC_MIX_ENV_SRC,  "Mix ENV Src", "Mix", 0, 5,  0, kENVSrc);
    add(CC_MIX_DYN,      "Mix DYN",     "Mix", 0, 127, 0);
    add(CC_DCO_DETUNE,   "Detune",      "Mix", 0, 127, 0);
    add(CC_ANALOG_FEEL,  "Analog Feel", "Mix", 0, 127, 0);

    // ---- VCF ----
    add(CC_VCF_HPF,      "HPF",         "VCF", 0, 127, 0);
    add(CC_VCF_CUTOFF,   "Cutoff",      "VCF", 0, 127, 80, {}, [formatApproxHz](int value) { return formatApproxHz(value, 127); });
    add(CC_VCF_RES,      "Resonance",   "VCF", 0, 127, 0);
    add(CC_VCF_LFO,      "LFO Depth",  "VCF", 0, 127, 0);
    add(CC_VCF_LFO_SRC,  "LFO Source", "VCF", 0, 2,  0, kLFOSrc);
    add(CC_VCF_ENV,      "ENV Depth",  "VCF", 0, 127, 60);
    add(CC_VCF_ENV_SRC,  "ENV Source", "VCF", 0, 5,  0, kENVSrc);
    add(CC_VCF_KEY,      "Key Follow", "VCF", 0, 127, 0);
    add(CC_VCF_DYN,      "DYN Depth",  "VCF", 0, 127, 0);

    // ---- VCA ----
    add(CC_VOLUME,       "Level",       "VCA", 0, 127, 100);
    add(CC_VCA_MODE,     "ENV Source",  "VCA", 0, 3,  1,
        { "Gate", "ENV1", "ENV2", "ENV3" });
    add(CC_VCA_LFO_LVL,  "LFO Depth",  "VCA", 0, 127, 0);
    add(CC_VCA_LFO_SRC,  "LFO Source", "VCA", 0, 2,  0, kLFOSrc);
    add(CC_VCA_DYN,      "DYN Depth",  "VCA", 0, 127, 0);

    // ---- ENV 1 ----
    add(CC_ENV1_ATK,  "Attack",  "ENV 1", 0, 127, 20);
    add(CC_ENV1_DEC,  "Decay",   "ENV 1", 0, 127, 40);
    add(CC_ENV1_SUS,  "Sustain", "ENV 1", 0, 127, 80);
    add(CC_ENV1_REL,  "Release", "ENV 1", 0, 127, 30);

    // ---- ENV 2 ----
    add(CC_ENV2_ATK,  "Attack",  "ENV 2", 0, 127, 10);
    add(CC_ENV2_DEC,  "Decay",   "ENV 2", 0, 127, 50);
    add(CC_ENV2_SUS,  "Sustain", "ENV 2", 0, 127, 70);
    add(CC_ENV2_REL,  "Release", "ENV 2", 0, 127, 40);

    // ---- ENV 3 ----
    add(CC_ENV3_ATK,  "Attack",  "ENV 3", 0, 127, 10);
    add(CC_ENV3_DEC,  "Decay",   "ENV 3", 0, 127, 50);
    add(CC_ENV3_SUS,  "Sustain", "ENV 3", 0, 127, 70);
    add(CC_ENV3_REL,  "Release", "ENV 3", 0, 127, 40);

    // ---- LFO 1 ----
    add(CC_LFO1_WAVE,  "Waveform", "LFO 1", 0, 6, 0, kLFOWave);
    add(CC_LFO1_RATE,  "Rate",     "LFO 1", 0, 127, 50);
    add(CC_LFO1_DELAY, "Delay",    "LFO 1", 0, 127, 0);
    add(0x2000,        "Sync/Mode", "LFO 1", 0, 33, 0, kLFOSync);

    // ---- LFO 2 ----
    add(CC_LFO2_WAVE,  "Waveform", "LFO 2", 0, 6, 0, kLFOWave);
    add(CC_LFO2_RATE,  "Rate",     "LFO 2", 0, 127, 50);
    add(CC_LFO2_DELAY, "Delay",    "LFO 2", 0, 127, 0);
    add(0x2001,        "Sync/Mode", "LFO 2", 0, 33, 0, kLFOSync);

    // ---- LFO 3 ----
    add(CC_LFO3_WAVE,  "Waveform", "LFO 3", 0, 6, 0, kLFOWave);
    add(CC_LFO3_RATE,  "Rate",     "LFO 3", 0, 127, 50);
    add(CC_LFO3_DELAY, "Delay",    "LFO 3", 0, 127, 0);
    add(0x2002,        "Sync/Mode", "LFO 3", 0, 33, 0, kLFOSync);

    // ---- Chorus ----
    add(CC_CHORUS,      "Chorus",  "Chorus", 0, 2, 0,
        { "Off", "Auto", "Manual" });
    add(CC_CHORUS_RATE, "Rate",    "Chorus", 0, 127, 64);

    // ---- Voice / Performance ----
    add(CC_VOICE_MODE,   "Voice Mode",  "Voice", 0, 4, 0,
        { "Poly 1", "Poly 2", "Poly 3", "Unison", "Solo" });
    add(CC_VOICE_STEAL,  "Steal Mode",  "Voice", 0, 5, 0,
        { "Oldest", "Newest", "Highest", "Lowest", "Quietest", "No Steal" });
    add(CC_VOICE_LEGATO, "Envelope",    "Voice", 0, 1, 0,
        { "Staccato", "Legato" });
    add(CC_PORTAMENTO,   "Portamento",  "Voice", 0, 127, 0);

    // ---- Arp / Seq ----
    add(CC_ARP_MODE,   "Mode",        "Arp/Seq", 0, 4,  0, kArpMode);
    add(CC_ARP_RANGE,  "Range",       "Arp/Seq", 0, 3,  0, kArpRange);
    add(CC_ARP_DIV,    "Arp Divide",  "Arp/Seq", 0, 12, 2, kClkDiv);
    add(CC_SEQ_DIV,    "Seq Divide",  "Arp/Seq", 0, 12, 2, kClkDiv);
    add(CC_LOAD_SEQ,   "Linked Seq",  "Arp/Seq", 0, 8,  0, kLinkedSeq);

    // ---- Global Settings (0x3000+, sent via SysEx $10) ----
    // These are stored globally (not per-tone) and are NOT reset on tone load.
    add(0x3000, "MIDI In",      "Global", 0, 16, 0,  kMidiInCh);
    add(0x3001, "MIDI Out",     "Global", 0, 15, 0,  kMidiCh);
    add(0x3002, "Seq Out Ch",   "Global", 0, 15, 0,  kMidiCh);
    add(0x3003, "MIDI CC",      "Global", 0, 3,  1,  kRxTx);
    add(0x3004, "Sysex RX",     "Global", 0, 1,  1,  kOnOff);
    add(0x3005, "Prog Change",  "Global", 0, 3,  1,  kRxTx);
    add(0x3006, "Soft Through", "Global", 0, 3,  1,  kSoftThru);
    add(0x3007, "Clock Out",    "Global", 0, 1,  0,  kOnOff);
    add(0x3008, "Clock Source", "Global", 0, 1,  0,  kClkSrc);
    add(0x3009, "Master Tune",  "Global", 0, 127, 64, {}, formatMasterTune);
    add(0x300A, "Clock Disp",   "Global", 0, 1,  0,  kOnOff);
    add(0x300B, "Guitar Mode",  "Global", 0, 10, 0,  kGuitarMode);
    add(0x300D, "Wave Board",   "Global", 0, 3,  2,  kWaveBoard);

    // ---- Modulation Matrix (10 slots) ----
    // paramIds: Source = 0x1000+n, Level = 0x1010+n, Dest = 0x1020+n
    // Dump offsets: slot n → 0x35+n*3 (src), 0x36+n*3 (lvl), 0x37+n*3 (dst)
    for (int n = 0; n < 10; ++n)
    {
        const juce::String sec = "Slot " + juce::String(n + 1);
        const char* secC = sec.toRawUTF8();
        add(0x1000 + n, "Source", secC, 0, 28, 0, kMatrixSrc);
        add(0x1010 + n, "Level",  secC, 0, 127, 0);
        add(0x1020 + n, "Dest",   secC, 0, 39,  0, kMatrixDst);
    }
}

// ----------------------------------------------------------------------------
std::vector<juce::String> JX3PProfile::getSections() const
{
    return { "DCO-1", "DCO-2", "Mix",
             "VCF",   "VCA",
             "ENV 1", "ENV 2", "ENV 3",
             "LFO 1", "LFO 2", "LFO 3",
             "Chorus", "Voice", "Arp/Seq", "Global",
             "Slot 1", "Slot 2", "Slot 3", "Slot 4", "Slot 5",
             "Slot 6", "Slot 7", "Slot 8", "Slot 9", "Slot 10" };
}

std::vector<PageDef> JX3PProfile::getPages() const
{
    return {
        { "Oscillators",  { "DCO-1", "DCO-2", "Mix" } },
        { "Filter",       { "VCF" } },
        { "Amp",          { "VCA" } },
        { "Envelopes",    { "ENV 1", "ENV 2", "ENV 3" } },
        { "Modulation",   { "LFO 1", "LFO 2", "LFO 3", "Chorus" } },
        { "Performance",  { "Voice", "Arp/Seq" } },
        { "Global",       { "Global" } },
        { "Matrix",       { "Slot 1", "Slot 2", "Slot 3", "Slot 4", "Slot 5",
                            "Slot 6", "Slot 7", "Slot 8", "Slot 9", "Slot 10" } },
    };
}

std::vector<int> JX3PProfile::getStartupSyncParamIds() const
{
    return {
        // Voice/performance first so keyboard behaviour is correct immediately.
        CC_VOICE_MODE,
        CC_VOICE_STEAL,
        CC_VOICE_LEGATO,
        CC_PORTAMENTO,

        // VCA routing next.
        CC_VCA_MODE,
        CC_VCA_LFO_SRC,
        CC_VCA_LFO_LVL,
        CC_VCA_DYN,

        // Envelope generators.
        CC_ENV1_ATK, CC_ENV1_DEC, CC_ENV1_SUS, CC_ENV1_REL,
        CC_ENV2_ATK, CC_ENV2_DEC, CC_ENV2_SUS, CC_ENV2_REL,
        CC_ENV3_ATK, CC_ENV3_DEC, CC_ENV3_SUS, CC_ENV3_REL,

        // LFO state (wave/rate/delay only — LFO Sync uses SysEx $0E which
        // causes the Kiwi to stop accepting CC messages for the session).
        CC_LFO1_WAVE, CC_LFO1_RATE, CC_LFO1_DELAY,
        CC_LFO2_WAVE, CC_LFO2_RATE, CC_LFO2_DELAY,
        CC_LFO3_WAVE, CC_LFO3_RATE, CC_LFO3_DELAY,

        // Modulation routing that affects how the above behaves.
        CC_DCO1_LFO_SRC, CC_DCO1_ENV_SRC, CC_DCO1_PWM_SRC,
        CC_DCO2_LFO_SRC, CC_DCO2_ENV_SRC, CC_DCO2_PWM_SRC,
        CC_VCF_LFO_SRC, CC_VCF_ENV_SRC,
        CC_MIX_ENV_SRC
    };
}

// ----------------------------------------------------------------------------
juce::MidiMessage JX3PProfile::buildToneEditBufferDump(const std::map<int, int>& parameters,
                                                       const juce::String& toneName) const
{
    auto values = getDefaults();
    for (const auto& [paramId, value] : parameters)
    {
        if (paramId < 0x3000 || paramId > 0x30FF)
            values[paramId] = value;
    }

    std::array<uint8_t, 128> tone {};
    tone.fill(0);

    const auto safeValue = [&values](int paramId, int fallback) -> int
    {
        auto it = values.find(paramId);
        return (it != values.end()) ? it->second : fallback;
    };

    auto clamp7 = [&](int paramId, int fallback = 0) -> uint8_t
    {
        return static_cast<uint8_t>(juce::jlimit(0, 127, safeValue(paramId, fallback)));
    };

    auto setName = [&](const juce::String& name)
    {
        juce::String label = name.substring(0, 16);
        while (label.length() < 16)
            label << ' ';

        for (int i = 0; i < 16; ++i)
        {
            auto ch = label[i];
            tone[(size_t) i] = static_cast<uint8_t>(juce::jlimit(32, 126, static_cast<int>(ch)));
        }
    };

    setName(toneName);

    {
        const int range = juce::jlimit(0, 2, safeValue(CC_DCO1_RANGE, 1));
        const int wave  = juce::jlimit(0, 5, safeValue(CC_DCO1_WAVE, 0));
        uint8_t bits = static_cast<uint8_t>(range);
        switch (wave)
        {
            case 0: bits |= (1u << 2); break;
            case 1: bits |= (1u << 3); break;
            case 2: bits |= (1u << 4); break;
            case 3: bits |= (1u << 2) | (1u << 3); break;
            case 4: bits |= (1u << 2) | (1u << 4); break;
            case 5: bits |= (1u << 2) | (1u << 3) | (1u << 4); break;
            default: break;
        }
        tone[0x10] = bits;
    }

    tone[0x11] = clamp7(CC_DCO1_TUNE, 12);
    tone[0x12] = clamp7(CC_DCO1_LFO);
    tone[0x13] = clamp7(CC_DCO1_ENV);
    tone[0x14] = clamp7(CC_DCO1_PW, 64);
    tone[0x15] = clamp7(CC_DCO1_PWM);
    tone[0x16] = clamp7(CC_DCO1_DYN);
    {
        const int envSrc = juce::jlimit(0, 5, safeValue(CC_DCO1_ENV_SRC, 0));
        const int lfoSrc = juce::jlimit(0, 2, safeValue(CC_DCO1_LFO_SRC, 0));
        const int pwmSrc = juce::jlimit(0, 3, safeValue(CC_DCO1_PWM_SRC, 0));
        tone[0x17] = static_cast<uint8_t>((envSrc / 2) | (lfoSrc << 2) | ((envSrc & 1) << 4) | (pwmSrc << 5));
    }

    {
        const int range = juce::jlimit(0, 2, safeValue(CC_DCO2_RANGE, 1));
        const int wave  = juce::jlimit(0, 6, safeValue(CC_DCO2_WAVE, 0));
        uint8_t bits = static_cast<uint8_t>(range);
        switch (wave)
        {
            case 0: bits |= (1u << 2); break;
            case 1: bits |= (1u << 3); break;
            case 2: bits |= (1u << 4); break;
            case 3: bits |= (1u << 5); break;
            case 4: bits |= (1u << 2) | (1u << 3); break;
            case 5: bits |= (1u << 2) | (1u << 4); break;
            case 6: bits |= (1u << 2) | (1u << 3) | (1u << 4); break;
            default: break;
        }
        tone[0x18] = bits;
    }

    tone[0x19] = clamp7(CC_DCO2_TUNE, 12);
    tone[0x1A] = clamp7(CC_DCO2_FINE, 50);
    tone[0x1B] = clamp7(CC_DCO2_LFO);
    tone[0x1C] = clamp7(CC_DCO2_ENV);
    tone[0x1D] = clamp7(CC_DCO2_PW, 64);
    tone[0x1E] = clamp7(CC_DCO2_PWM);
    tone[0x1F] = clamp7(CC_DCO2_DYN);
    tone[0x20] = static_cast<uint8_t>(juce::jlimit(0, 3, safeValue(CC_XMOD, 0)));
    {
        const int envSrc = juce::jlimit(0, 5, safeValue(CC_DCO2_ENV_SRC, 0));
        const int lfoSrc = juce::jlimit(0, 2, safeValue(CC_DCO2_LFO_SRC, 0));
        const int pwmSrc = juce::jlimit(0, 3, safeValue(CC_DCO2_PWM_SRC, 0));
        tone[0x21] = static_cast<uint8_t>((envSrc / 2) | (lfoSrc << 2) | ((envSrc & 1) << 4) | (pwmSrc << 5));
    }

    tone[0x22] = clamp7(CC_DCO_DETUNE);
    tone[0x23] = clamp7(CC_DCO_MIX, 64);
    tone[0x24] = clamp7(CC_MIX_ENV);
    tone[0x25] = clamp7(CC_MIX_DYN);
    tone[0x26] = static_cast<uint8_t>(juce::jlimit(0, 2, safeValue(CC_MIX_ENV_SRC, 0) / 2));
    tone[0x27] = clamp7(CC_VCF_HPF);

    {
        const int cutoff12 = juce::jlimit(0, 4095, safeValue(CC_VCF_CUTOFF, 80) << 5);
        tone[0x28] = static_cast<uint8_t>((cutoff12 >> 7) & 0x1F);
        tone[0x29] = static_cast<uint8_t>(cutoff12 & 0x7F);
    }
    {
        const int res12 = juce::jlimit(0, 4095, safeValue(CC_VCF_RES, 0) << 5);
        tone[0x2A] = static_cast<uint8_t>((res12 >> 7) & 0x1F);
        tone[0x2B] = static_cast<uint8_t>(res12 & 0x7F);
    }

    tone[0x2C] = clamp7(CC_VCF_LFO);
    tone[0x2D] = clamp7(CC_VCF_ENV, 60);
    tone[0x2E] = clamp7(CC_VCF_KEY);
    tone[0x2F] = clamp7(CC_VCF_DYN);
    {
        const int envSrc = juce::jlimit(0, 5, safeValue(CC_VCF_ENV_SRC, 0));
        const int lfoSrc = juce::jlimit(0, 2, safeValue(CC_VCF_LFO_SRC, 0));
        tone[0x30] = static_cast<uint8_t>((envSrc / 2) | (lfoSrc << 2) | ((envSrc & 1) << 4));
    }

    tone[0x31] = clamp7(CC_VOLUME, 100);
    tone[0x32] = clamp7(CC_VCA_LFO_LVL);
    tone[0x33] = clamp7(CC_VCA_DYN);
    tone[0x34] = static_cast<uint8_t>(juce::jlimit(0, 3, safeValue(CC_VCA_MODE, 1))
                                    | (juce::jlimit(0, 2, safeValue(CC_VCA_LFO_SRC, 0)) << 2));

    for (int slot = 0; slot < 10; ++slot)
    {
        tone[(size_t) (0x35 + slot * 3)] = static_cast<uint8_t>(juce::jlimit(0, 28, safeValue(0x1000 + slot, 0)));
        tone[(size_t) (0x36 + slot * 3)] = static_cast<uint8_t>(juce::jlimit(0, 127, safeValue(0x1010 + slot, 0)));
        tone[(size_t) (0x37 + slot * 3)] = static_cast<uint8_t>(juce::jlimit(0, 39, safeValue(0x1020 + slot, 0)));
    }

    tone[0x53] = clamp7(CC_ENV1_ATK, 20);
    tone[0x54] = clamp7(CC_ENV1_DEC, 40);
    tone[0x55] = clamp7(CC_ENV1_SUS, 80);
    tone[0x56] = clamp7(CC_ENV1_REL, 30);
    tone[0x57] = clamp7(CC_ENV2_ATK, 10);
    tone[0x58] = clamp7(CC_ENV2_DEC, 50);
    tone[0x59] = clamp7(CC_ENV2_SUS, 70);
    tone[0x5A] = clamp7(CC_ENV2_REL, 40);
    tone[0x5B] = clamp7(CC_ENV3_ATK, 10);
    tone[0x5C] = clamp7(CC_ENV3_DEC, 50);
    tone[0x5D] = clamp7(CC_ENV3_SUS, 70);
    tone[0x5E] = clamp7(CC_ENV3_REL, 40);

    tone[0x5F] = static_cast<uint8_t>(juce::jlimit(0, 6, safeValue(CC_LFO1_WAVE, 0)));
    tone[0x60] = clamp7(CC_LFO1_RATE, 50);
    tone[0x61] = clamp7(CC_LFO1_DELAY);
    tone[0x62] = static_cast<uint8_t>(juce::jlimit(0, 33, safeValue(0x2000, 0)));
    tone[0x62] = (tone[0x62] < 17) ? static_cast<uint8_t>(tone[0x62] << 1)
                                   : static_cast<uint8_t>(((tone[0x62] - 17) << 1) | 1);

    tone[0x63] = static_cast<uint8_t>(juce::jlimit(0, 6, safeValue(CC_LFO2_WAVE, 0)));
    tone[0x64] = clamp7(CC_LFO2_RATE, 50);
    tone[0x65] = clamp7(CC_LFO2_DELAY);
    tone[0x66] = static_cast<uint8_t>(juce::jlimit(0, 33, safeValue(0x2001, 0)));
    tone[0x66] = (tone[0x66] < 17) ? static_cast<uint8_t>(tone[0x66] << 1)
                                   : static_cast<uint8_t>(((tone[0x66] - 17) << 1) | 1);

    tone[0x67] = static_cast<uint8_t>(juce::jlimit(0, 6, safeValue(CC_LFO3_WAVE, 0)));
    tone[0x68] = clamp7(CC_LFO3_RATE, 50);
    tone[0x69] = clamp7(CC_LFO3_DELAY);
    tone[0x6A] = static_cast<uint8_t>(juce::jlimit(0, 33, safeValue(0x2002, 0)));
    tone[0x6A] = (tone[0x6A] < 17) ? static_cast<uint8_t>(tone[0x6A] << 1)
                                   : static_cast<uint8_t>(((tone[0x6A] - 17) << 1) | 1);

    tone[0x6B] = clamp7(CC_PORTAMENTO);
    tone[0x6C] = static_cast<uint8_t>(juce::jlimit(0, 8, safeValue(CC_LOAD_SEQ, 0)));
    tone[0x6D] = static_cast<uint8_t>(juce::jlimit(0, 4, safeValue(CC_VOICE_MODE, 0))
                                    | (juce::jlimit(0, 1, safeValue(CC_VOICE_LEGATO, 0)) << 3));
    tone[0x6E] = static_cast<uint8_t>(juce::jlimit(0, 5, safeValue(CC_VOICE_STEAL, 0)));
    tone[0x6F] = static_cast<uint8_t>((juce::jlimit(0, 4, safeValue(CC_ARP_MODE, 0)) << 2)
                                    | juce::jlimit(0, 3, safeValue(CC_ARP_RANGE, 0)));
    tone[0x70] = static_cast<uint8_t>(juce::jlimit(0, 12, safeValue(CC_ARP_DIV, 2)));
    tone[0x71] = static_cast<uint8_t>(juce::jlimit(0, 12, safeValue(CC_SEQ_DIV, 2)));
    tone[0x72] = clamp7(CC_ANALOG_FEEL);
    tone[0x73] = clamp7(CC_CHORUS_RATE, 64);
    tone[0x74] = static_cast<uint8_t>(juce::jlimit(0, 2, safeValue(CC_CHORUS, 0)));

    std::vector<uint8_t> data;
    data.reserve(1 + 9 + tone.size() + 1);
    data.push_back(0xF0);
    data.push_back(0x00);
    data.push_back(0x21);
    data.push_back(0x16);
    data.push_back(0x60);
    data.push_back(0x08);
    data.push_back(0x04);
    data.push_back(0x00);
    data.push_back(0x00);
    data.insert(data.end(), tone.begin(), tone.end());
    data.push_back(0xF7);
    return juce::MidiMessage(data.data(), static_cast<int>(data.size()));
}

// ----------------------------------------------------------------------------
juce::MidiMessage JX3PProfile::buildParameterChange(int paramId, int value,
                                                      int deviceId) const
{
    // NOTE: SysEx $0E (kCCToDumpOffset) is intentionally NOT used for real-time
    // parameter changes.  $0E writes to stored tone memory but does not update
    // the Kiwi's live voice engine.  All CC-addressable params fall through to
    // the CC path below.  $0E is still used by parseSysEx() for dump parsing.

    // LFO Sync+Mode params (0x2000–0x2002): SysEx $0E to the LFO control byte.
    // Value 0–16 = sync 0–16 with Mode=Normal; 17–33 = sync 0–16 with Mode=Plus.
    // Raw byte format: 00xxxxxy (y=mode bit, xxxxx=sync index)
    if (paramId >= 0x2000 && paramId <= 0x2002)
    {
        constexpr uint8_t kLFOCtrlOffsets[] = { 0x62, 0x66, 0x6A };
        const uint8_t dumpOff = kLFOCtrlOffsets[paramId - 0x2000];
        const int v = juce::jlimit(0, 33, value);
        const uint8_t rawByte = (v < 17) ? static_cast<uint8_t>(v << 1)
                                          : static_cast<uint8_t>(((v - 17) << 1) | 1);
        const uint8_t data[] = {
            0xF0, 0x00, 0x21, 0x16, 0x60, 0x08, 0x0E,
            dumpOff, 0x00, rawByte, 0xF7
        };
        return juce::MidiMessage(data, sizeof(data));
    }

    // Global params (0x3000+): SysEx $10 — Transmit/Receive Global Parameter.
    // Format: F0 00 21 16 60 08 10 [global_offset] [value] F7
    if (paramId >= 0x3000 && paramId <= 0x30FF)
    {
        const uint8_t globalOff = static_cast<uint8_t>(paramId & 0xFF);
        const int midiChannel = juce::jlimit(1, 16, deviceId + 1);

        // The Kiwi exposes Master Fine Tune as live MIDI CC 118 ($76). Avoid the
        // stored global write path here because it can leave the synth
        // unresponsive to further tune changes in-session.
        if (globalOff == 0x09)
            return juce::MidiMessage::controllerEvent(midiChannel, 0x76,
                                                      juce::jlimit(0, 127, value));
        uint8_t rawByte = static_cast<uint8_t>(juce::jlimit(0, 127, value));
        // MIDI In Channel: encode omni bit (value 16 -> byte 0x10)
        if (globalOff == 0x00)
            rawByte = (value == 16) ? 0x10 : static_cast<uint8_t>(value & 0x0F);
        const uint8_t data[] = {
            0xF0, 0x00, 0x21, 0x16, 0x60, 0x08, 0x10,
            globalOff, rawByte, 0xF7
        };
        return juce::MidiMessage(data, sizeof(data));
    }

    // Matrix routing params (0x1000–0x102F): always SysEx $0E.
    // slot 0–9: source @ 0x35+slot*3, level @ 0x36+slot*3, dest @ 0x37+slot*3
    if (paramId >= 0x1000 && paramId < 0x1030)
    {
        const int matIdx = paramId & 0x0FFF;
        int slot, field;
        if      (matIdx < 0x10) { slot = matIdx;        field = 0; }   // source
        else if (matIdx < 0x20) { slot = matIdx - 0x10; field = 1; }   // level
        else                    { slot = matIdx - 0x20; field = 2; }   // dest

        const uint8_t dumpOffset = static_cast<uint8_t>(0x35 + slot * 3 + field);
        const uint8_t byteValue  = static_cast<uint8_t>(juce::jlimit(0, 127, value));
        const uint8_t data[] = {
            0xF0, 0x00, 0x21, 0x16, 0x60, 0x08, 0x0E,
            dumpOffset, 0x00, byteValue, 0xF7
        };
        return juce::MidiMessage(data, sizeof(data));
    }

    // Packed multi-param bytes and 12-bit VCF params fall back to MIDI CC.
    // Use the selected MIDI channel so patch-base can target one synth on a
    // shared MIDI output chain.
    const int cc = paramId & 0x7F;
    const int midiChannel = juce::jlimit(1, 16, deviceId + 1);

    auto stepIt = kStepCC.find(paramId);
    if (stepIt != kStepCC.end())
    {
        const auto& steps = stepIt->second;
        const int idx = juce::jlimit(0, (int)steps.size() - 1, value);
        return juce::MidiMessage::controllerEvent(midiChannel, cc, steps[(size_t)idx]);
    }

    return juce::MidiMessage::controllerEvent(midiChannel, cc, juce::jlimit(0, 127, value));
}

juce::MidiMessage JX3PProfile::buildDumpRequest(int /*deviceId*/) const
{
    // Request tone edit-buffer dump (command $03)
    const uint8_t data[] = { 0xF0, 0x00, 0x21, 0x16, 0x60, 0x08, 0x03, 0xF7 };
    return juce::MidiMessage(data, sizeof(data));
}

juce::MidiMessage JX3PProfile::buildGlobalDumpRequest() const
{
    // Request global dump (command $01)
    const uint8_t data[] = { 0xF0, 0x00, 0x21, 0x16, 0x60, 0x08, 0x01, 0xF7 };
    return juce::MidiMessage(data, sizeof(data));
}

// ----------------------------------------------------------------------------
bool JX3PProfile::isSysExForThisSynth(const juce::MidiMessage& msg) const
{
    if (!msg.isSysEx()) return false;
    const uint8_t* d  = msg.getSysExData();
    const int       sz = msg.getSysExDataSize();
    // Kiwi-3P Matrix: 00 21 16 60 08 [cmd] ...
    return sz >= 6
        && d[0] == 0x00 && d[1] == 0x21 && d[2] == 0x16
        && d[3] == 0x60 && d[4] == 0x08;
}

std::map<int, int> JX3PProfile::parseSysEx(const juce::MidiMessage& msg) const
{
    std::map<int, int> result;
    if (!isSysExForThisSynth(msg)) return result;

    const uint8_t* d  = msg.getSysExData();
    const int       sz = msg.getSysExDataSize();
    const int       cmd = d[5];

    // Command $02: Global dump — F0 00 21 16 60 08 02 [32 bytes] F7
    // getSysExData(): d[0..5]=header, d[6..37]=32 global bytes
    if (cmd == 0x02 && sz >= 38)
    {
        const uint8_t* g = d + 6;
        result[0x3000] = (g[0x00] & 0x10) ? 16 : (g[0x00] & 0x0F);
        result[0x3001] = g[0x01] & 0x0F;
        result[0x3002] = g[0x02] & 0x0F;
        result[0x3003] = g[0x03] & 0x03;
        result[0x3004] = g[0x04] & 0x01;
        result[0x3005] = g[0x05] & 0x03;
        result[0x3006] = g[0x06] & 0x03;
        result[0x3007] = g[0x07] & 0x01;
        result[0x3008] = g[0x08] & 0x01;
        result[0x3009] = g[0x09] & 0x7F;
        result[0x300A] = g[0x0A] & 0x01;
        result[0x300B] = g[0x0B] & 0x0F;
        result[0x300D] = g[0x0D] & 0x03;
        return result;
    }

    // Command $10: Individual global parameter — F0 00 21 16 60 08 10 [offset] [value] F7
    if (cmd == 0x10 && sz >= 8)
    {
        const int globalOff = d[6];
        const int rawValue  = d[7];
        const int logical   = (globalOff == 0x00)
                                ? ((rawValue & 0x10) ? 16 : (rawValue & 0x0F))
                                : rawValue;
        result[0x3000 + globalOff] = juce::jlimit(0, 127, logical);
        return result;
    }

    // Command $04: Tone edit-buffer dump — F0 00 21 16 60 08 04 00 00 [128] F7
    // getSysExData() gives bytes after F0: [00 21 16 60 08 04 00 00 <128 bytes>]
    // tone data starts at d[8], offset within tone data = dumpOffset (0x00–0x7F)
    if (cmd == 0x04 && sz >= (8 + 128))
    {
        const uint8_t* tone = d + 8;  // pointer to the 128 tone bytes

        for (int offset = 0x10; offset <= 0x7F; ++offset)
        {
            int cc = dumpOffsetToCC(offset);
            if (cc < 0) continue;

            int logical = dumpByteToLogical(offset, tone[offset]);

            // VCF Cutoff and Resonance require Hi+Lo pair (12-bit → 7-bit)
            if (offset == 0x28)
            {
                // Combine Hi (d[0x28]) and Lo (d[0x29]) into 12-bit, scale to 7-bit
                int hi12 = ((tone[0x28] & 0x1F) << 7) | (tone[0x29] & 0x7F);
                logical = hi12 >> 5;  // 12-bit to 7-bit
                result[CC_VCF_CUTOFF] = juce::jlimit(0, 127, logical);
                continue;
            }
            if (offset == 0x29) continue;  // handled above with 0x28

            if (offset == 0x2A)
            {
                int hi12 = ((tone[0x2A] & 0x1F) << 7) | (tone[0x2B] & 0x7F);
                logical = hi12 >> 5;
                result[CC_VCF_RES] = juce::jlimit(0, 127, logical);
                continue;
            }
            if (offset == 0x2B) continue;

            // DCO1/2 wave: decode from Wave/Range packed byte
            if (offset == 0x10)
            {
                uint8_t b = tone[0x10];
                // zz=range, y=saw, x=pulse, w=square
                int range = b & 0x03;
                result[CC_DCO1_RANGE] = range;
                // Determine wave combo (bits 2,3,4 = saw, pulse, square)
                int saw   = (b >> 2) & 1;
                int pulse = (b >> 3) & 1;
                int sq    = (b >> 4) & 1;
                int wave  = 0;
                if      (!saw && !pulse && !sq) wave = 0; // default = Saw
                else if ( saw && !pulse && !sq) wave = 0; // Saw
                else if (!saw &&  pulse && !sq) wave = 1; // Pulse
                else if (!saw && !pulse &&  sq) wave = 2; // Square
                else if ( saw &&  pulse && !sq) wave = 3; // Saw+Pulse
                else if ( saw && !pulse &&  sq) wave = 4; // Saw+Square
                else                           wave = 5; // Saw+Pulse+Square
                result[CC_DCO1_WAVE] = wave;
                continue;
            }
            if (offset == 0x18)
            {
                uint8_t b = tone[0x18];
                int range = b & 0x03;
                result[CC_DCO2_RANGE] = range;
                int noise = (b >> 5) & 1;
                int saw   = (b >> 2) & 1;
                int pulse = (b >> 3) & 1;
                int sq    = (b >> 4) & 1;
                int wave  = 0;
                if      (noise)                wave = 3; // Noise
                else if (!saw && !pulse && !sq) wave = 0;
                else if ( saw && !pulse && !sq) wave = 0;
                else if (!saw &&  pulse && !sq) wave = 1;
                else if (!saw && !pulse &&  sq) wave = 2;
                else if ( saw &&  pulse && !sq) wave = 4;
                else if ( saw && !pulse &&  sq) wave = 5;
                else                           wave = 6;
                result[CC_DCO2_WAVE] = wave;
                continue;
            }

            // DCO1 Control byte ($17): zz=ENV src, yy=LFO src, x=ENV pol, ww=PWM src
            if (offset == 0x17)
            {
                uint8_t b = tone[0x17];
                int env_idx = (b & 0x03);        // 0=ENV1,1=ENV2,2=ENV3
                int lfo_idx = (b >> 2) & 0x03;   // 0=LFO1,1=LFO2,2=LFO3
                int env_pol = (b >> 4) & 0x01;   // 0=Normal,1=Inv
                int pwm_src = (b >> 5) & 0x03;   // 0=ENV1,1=ENV3,2=LFO2,3=LFO3
                result[CC_DCO1_ENV_SRC] = env_idx * 2 + env_pol;
                result[CC_DCO1_LFO_SRC] = lfo_idx;
                result[CC_DCO1_PWM_SRC] = pwm_src;
                continue;
            }
            // DCO2 Control byte ($21)
            if (offset == 0x21)
            {
                uint8_t b = tone[0x21];
                int env_idx = (b & 0x03);
                int lfo_idx = (b >> 2) & 0x03;
                int env_pol = (b >> 4) & 0x01;
                int pwm_src = (b >> 5) & 0x03;
                result[CC_DCO2_ENV_SRC] = env_idx * 2 + env_pol;
                result[CC_DCO2_LFO_SRC] = lfo_idx;
                result[CC_DCO2_PWM_SRC] = pwm_src;
                continue;
            }
            // VCF Control byte ($30): zz=ENV src, yy=LFO src, x=ENV pol
            if (offset == 0x30)
            {
                uint8_t b = tone[0x30];
                int env_idx = (b & 0x03);
                int lfo_idx = (b >> 2) & 0x03;
                int env_pol = (b >> 4) & 0x01;
                result[CC_VCF_ENV_SRC] = env_idx * 2 + env_pol;
                result[CC_VCF_LFO_SRC] = lfo_idx;
                continue;
            }
            // VCA Control byte ($34): zz=ENV src, yy=LFO src
            if (offset == 0x34)
            {
                uint8_t b = tone[0x34];
                result[CC_VCA_MODE]    = b & 0x03;  // 0=Gate,1=ENV1,2=ENV2,3=ENV3
                result[CC_VCA_LFO_SRC] = (b >> 2) & 0x03;
                continue;
            }
            // Mix Control byte ($26): zz=Mix ENV src
            if (offset == 0x26)
            {
                result[CC_MIX_ENV_SRC] = tone[0x26] & 0x03;
                continue;
            }
            // Voice Mode 1 ($6D): yyy=mode, w=legato
            if (offset == 0x6D)
            {
                uint8_t b = tone[0x6D];
                result[CC_VOICE_MODE]   = juce::jlimit(0, 4, (int)(b & 0x07));
                result[CC_VOICE_LEGATO] = (b >> 3) & 0x01;
                continue;
            }
            // Voice Mode 2 ($6E): steal
            if (offset == 0x6E)
            {
                result[CC_VOICE_STEAL] = juce::jlimit(0, 5, (int)(tone[0x6E] & 0x07));
                continue;
            }
            // Chorus Control ($74): 00=Off,01=Auto,10=Manual
            if (offset == 0x74)
            {
                result[CC_CHORUS] = tone[0x74] & 0x03;
                continue;
            }
            // LFO Control bytes — format: 00xxxxxy (y=Mode bit, xxxxx=sync index)
            // Logical: mode=0→value=sync; mode=1→value=17+sync
            if (offset == 0x62 || offset == 0x66 || offset == 0x6A)
            {
                const int lfoIdx = (offset == 0x62) ? 0 : (offset == 0x66) ? 1 : 2;
                const int mode = tone[offset] & 1;
                const int sync = (tone[offset] >> 1) & 0x1F;
                result[0x2000 + lfoIdx] = (mode == 0) ? sync : 17 + sync;
                continue;
            }
            // Arp Control ($6F): 00yyy0zz — yyy=mode (bits 4:2), zz=range (bits 1:0)
            if (offset == 0x6F)
            {
                result[CC_ARP_MODE]  = (tone[0x6F] >> 2) & 0x07;
                result[CC_ARP_RANGE] = tone[0x6F] & 0x03;
                continue;
            }
            // Arp Clock Divide ($70): lower nibble 0–12
            if (offset == 0x70)
            {
                result[CC_ARP_DIV] = juce::jlimit(0, 12, (int)(tone[0x70] & 0x0F));
                continue;
            }
            // Seq Clock Divide ($71): lower nibble 0–12
            if (offset == 0x71)
            {
                result[CC_SEQ_DIV] = juce::jlimit(0, 12, (int)(tone[0x71] & 0x0F));
                continue;
            }

            result[cc] = juce::jlimit(0, 127, logical);
        }

        // Matrix routing: 10 slots × 3 bytes (source, level, dest) starting at 0x35
        for (int n = 0; n < 10; ++n)
        {
            result[0x1000 + n] = juce::jlimit(0, 127, (int)tone[0x35 + n * 3]);
            result[0x1010 + n] = juce::jlimit(0, 127, (int)tone[0x36 + n * 3]);
            result[0x1020 + n] = juce::jlimit(0, 127, (int)tone[0x37 + n * 3]);
        }
        return result;
    }

    // Command $0E: Individual tone parameter
    // F0 00 21 16 60 08 0E [dump_offset] [value_hi] [value_lo] F7
    if (cmd == 0x0E && sz >= 8)
    {
        const int dumpOffset = d[6];
        const int rawValue   = (sz >= 9)
                                 ? (((d[7] & 0x1F) << 7) | (d[8] & 0x7F))
                                 : d[7];

        // Matrix routing offsets 0x35–0x52
        if (dumpOffset >= 0x35 && dumpOffset <= 0x52)
        {
            const int n     = (dumpOffset - 0x35) / 3;
            const int field = (dumpOffset - 0x35) % 3;
            const int matParamId = (field == 0) ? 0x1000 + n :
                                   (field == 1) ? 0x1010 + n :
                                                  0x1020 + n;
            result[matParamId] = juce::jlimit(0, 127, rawValue);
            return result;
        }
        // LFO Control bytes 0x62, 0x66, 0x6A (Mode+Sync packed)
        if (dumpOffset == 0x62 || dumpOffset == 0x66 || dumpOffset == 0x6A)
        {
            const int lfoIdx = (dumpOffset == 0x62) ? 0 : (dumpOffset == 0x66) ? 1 : 2;
            const int mode = rawValue & 1;
            const int sync = (rawValue >> 1) & 0x1F;
            result[0x2000 + lfoIdx] = (mode == 0) ? sync : 17 + sync;
            return result;
        }
        if (dumpOffset == 0x28)
        {
            result[CC_VCF_CUTOFF] = juce::jlimit(0, 127, rawValue >> 5);
            return result;
        }
        if (dumpOffset == 0x2A)
        {
            result[CC_VCF_RES] = juce::jlimit(0, 127, rawValue >> 5);
            return result;
        }
        // Arp Control byte 0x6F
        if (dumpOffset == 0x6F)
        {
            result[CC_ARP_MODE]  = (rawValue >> 2) & 0x07;
            result[CC_ARP_RANGE] = rawValue & 0x03;
            return result;
        }
        // Arp/Seq clock divides
        if (dumpOffset == 0x70) { result[CC_ARP_DIV] = juce::jlimit(0, 12, rawValue & 0x0F); return result; }
        if (dumpOffset == 0x71) { result[CC_SEQ_DIV] = juce::jlimit(0, 12, rawValue & 0x0F); return result; }

        const int cc = dumpOffsetToCC(dumpOffset);
        if (cc >= 0)
            result[cc] = juce::jlimit(0, 127, dumpByteToLogical(dumpOffset, rawValue));
        return result;
    }

    return result;
}
