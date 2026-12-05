#include "PresetManager.h"

// ── Factory presets ────────────────────────────────────────────────────────
// Name, RoomSize, Damping, PreDelay, HiDamp, LoCut, EarlyRef, Mix, Level
//
// Tuned against the faithful (RE-01) DSP:
//   * comb feedback   g = 0.40 + 0.58*(1 - Damping/100)   -> [0.40, 0.98]
//   * delay scale     0.968 * sqrt(Size/0.625)  (ER/AP/comb all scale)
//   * wet level       scaled by sqrt(1-g), so low damping = quiet, long tail
//   * RT60 ≈ 0.0197 * sqrt(Size/0.625) / (-ln g)   seconds
//     (broadband average-comb estimate; the longest comb stretches the very
//      end of the tail by roughly 10-20%)
// The damping values therefore sit lower than RE-04's perceptual-curve
// presets for comparable decay times.
//
// Entries marked "original DLL" are factory presets extracted verbatim
// from Classic Reverb.dll (8 normalised floats per preset at 0x48884C,
// converted through this plugin's inverse parameter mappings).  The
// extraction independently confirmed those mappings: every room size
// lands on 0.625*2^(10p) and every Lo-Cut on 20*50^p, matching the
// panel's marks exactly.
// Not imported, deliberately:
//   * "Default"   - byte-identical to "Grand Hall"
//   * 16 "(Send)" - each is its base preset with Mix = 100% (verified
//                   field by field), reproducible with one knob turn
// The DLL stores 0xB4 as an apostrophe (80´s, Phil´s, Big´n); this
// codebase uses ASCII '.  Presets whose DLL Early-Ref is 0 (-inf dB)
// use RE-01's -40 dB floor.
//
// Listed in ascending RT60 order; the trailing comment gives the estimated
// decay and the intended production scenario.
extern const Preset kFactoryPresets[] = {
    //  name             size   damp  predelay hiDamp loCut  ER    mix  lvl
    {"Slap Room",        0.625f, 60,   0,      25,   160,  -6.0f, 22, 0.0f}, // ~0.04 s - tight percussion slap
    {"Announce Booth",   2.5f,   55,   0,      75,   130, -14.0f, 14, 0.0f}, // ~0.10 s - dry voice-over / podcast booth
    {"Tiled Bathroom",   1.25f,  35,   0,      15,   170,  -1.0f, 38, 0.0f}, // ~0.11 s - bright micro space, foley
    {"Bass Cab Room",    5.0f,   60,   4,      70,    55,  -8.0f, 24, 0.0f}, // ~0.12 s - dark bass ambience
    {"Punchy Drums",        2.5f,   40,   3,      30,   150,  -3.0f, 30, 0.0f}, // ~0.14 s - punchy drums
    {"Drums Room",      10.0f,   50,   0,       5,    64.67f,  0.0f, 30, 0.0f}, // ~0.21 s - original DLL
    {"Drum Bus Room",   10.0f,   48,   6,      45,   110,  -4.0f, 48, 0.0f}, // ~0.22 s - parallel drum-bus glue
    {"Shower Cabin",    0.625f,  10,   0,      10,    20, -40.0f, 50, 0.0f}, // ~0.24 s - original DLL
    {"Small Room",      10.0f,   42,   8,      35,   110,  -5.0f, 32, 0.0f}, // ~0.26 s - general small room
    {"Snare Splash",     5.0f,   30,   2,      20,   160,  -2.0f, 42, 0.0f}, // ~0.26 s - bright parallel snare verb
    {"Room",             20.0f,  50,   0,      80,    64.67f,  0.0f, 30, 0.0f}, // ~0.30 s - original DLL
    {"Clean Guitar",    20.0f,   45,  12,      50,    90,  -6.0f, 30, 0.0f}, // ~0.34 s - natural guitar room
    {"Lo-Fi Space",     40.0f,   55,   8,      95,    30, -16.0f, 40, 0.0f}, // ~0.38 s - dark vintage wash
    {"Vocal Space",     40.0f,   48,  25,      60,   100,  -5.0f, 34, 0.0f}, // ~0.45 s - lead vocal reverb
    {"Studio Chamber",  40.0f,   40,  15,      55,    90,  -6.0f, 36, 0.0f}, // ~0.54 s - neutral studio chamber
    {"Small Club",      80.0f,   50,   0,      50,    20,   0.0f, 30, 0.0f}, // ~0.60 s - original DLL
    {"Warm Chamber",    80.0f,   45,  20,      75,    70,  -8.0f, 38, 0.0f}, // ~0.68 s - dark warm chamber
    {"Bathroom",         5.0f,   10,   0,      10,    20, -40.0f, 50, 0.0f}, // ~0.69 s - original DLL
    {"Vocal Throw",     80.0f,   40, 120,      35,   120, -10.0f, 45, 0.0f}, // ~0.77 s - delay throws, big pre-delay
    {"80's Snare",     160.0f,   40,   0,       0,   141.4f, -40.0f, 20, 0.0f}, // ~1.09 s - original DLL
    {"Vocal Ambient", 640.0f,   70,   0,      70,    95.64f,  0.0f, 10, 0.0f}, // ~1.14 s - original DLL
    {"Dark Ambience",  200.0f,   35,  12,      85,    55,  -8.0f, 35, 0.0f}, // ~1.4 s - dark underscore wash
    {"Small Hall",      160.0f,  30,   0,      30,   209.1f,  0.0f, 30, 0.0f}, // ~1.47 s - original DLL
    {"Phil's Toms",     160.0f,  30,   0,      10,   309.2f, -7.96f, 40, 0.0f}, // ~1.47 s - original DLL
    {"Vocal Hall 1",    640.0f,  50,  60,      50,   141.4f,  0.0f, 30, 0.0f}, // ~1.70 s - original DLL
    {"Vocal Hall 2",    640.0f,  50,  30,      10,    64.67f,  0.0f, 30, 0.0f}, // ~1.70 s - original DLL
    {"Piano Hall",     160.0f,   25,  25,      40,    70,  -8.0f, 32, 0.0f}, // ~1.75 s - acoustic piano
    {"Concert Stage",  320.0f,   32,  18,      55,    75,  -5.0f, 34, 0.0f}, // ~1.9 s - live ensemble stage
    {"Percussion",      45.95f,  10,   0,       8,    95.64f, -40.0f, 20, 0.0f}, // ~2.09 s - original DLL
    {"Plate",          160.0f,   18,   0,      45,   140, -10.0f, 40, 0.0f}, // ~2.4 s - classic plate
    {"Small Church",    80.0f,   10,   0,       5,    64.67f,  2.92f, 30, 0.0f}, // ~2.75 s - original DLL
    {"Grand Hall",     640.0f,   30,   0,      50,    64.67f,  1.58f, 40, 0.0f}, // ~2.9 s - original DLL: orchestral hall
    {"Grand Hall 2",     640.0f,   30,  40,      45,    80,  -9.0f, 42, 0.0f}, // ~2.9 s - RE-01 variant: orchestral hall
    {"String Hall",    320.0f,   18,  35,      65,    50, -12.0f, 38, 0.0f}, // ~3.4 s - smooth strings
    {"Empty Hall",     160.0f,   10,   0,       0,   209.1f,  2.92f, 30, 0.0f}, // ~3.89 s - original DLL
    {"Dub Chamber",    640.0f,   20,  90,      80,    45, -14.0f, 50, 0.0f}, // ~4.3 s - dub / electronic echoes
    {"Cathedral",      500.0f,   14,  75,      30,    45, -12.0f, 45, 0.0f}, // ~5.2 s - huge sacred space
    {"Big'n Bright",   640.0f,   10,  90,       0,   209.1f,  0.0f, 15, 0.0f}, // ~7.78 s - original DLL
    {"Bloom Pad",      640.0f,    8,  50,      70,    40, -12.0f, 45, 0.0f}, // ~9.2 s - evolving pads
    {"Ambient Swells", 640.0f,    6, 100,      85,    40, -40.0f, 55, 0.0f}, // ~11 s - guitar swells / FX, ER off
    {"Endless Hall",   640.0f,    2,  60,      40,    60, -14.0f, 50, 0.0f}, // ~20 s - freeze-like drone tail
};
extern const int kFactoryPresetsCount = (int)(sizeof(kFactoryPresets) / sizeof(kFactoryPresets[0]));
