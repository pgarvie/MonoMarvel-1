#pragma once
#include "Common.h"

namespace mm
{
// Service-panel trimmers (the adjustments printed on the circuit diagram). Defaults = nominal values.
struct Service
{
    float range1Hz   = 43.6535f;      // "Osc 1 Freq" (R1): OSC 1 frequency at the low F key, octave 32'
    float scale1     = 1.0f;          // "Osc 1 Scale" (R7): volts per octave
    float hiEnd1     = 0.0f;          // "Osc 1 Hi End" (R42): cents of error four octaves above the reference
    float range2Hz   = 43.6535f;      // "Osc 2 Freq": OSC 2 frequency at the low F key, as if on the 32' range
    float scale2     = 1.0f;          // "Osc 2 Scale"
    float hiEnd2     = 0.0f;          // "Osc 2 Hi End"
    float kbdSpan    = 31.0f / 12.0f; // "Kybd Scale" (R92): volts between low F and high C (31 x 84 mV)
    float filterScale = 1.0f;         // "Filter Scale" (R152): keyboard tracking at the FULL position
    float filterFreqHz = 666.0f;      // "Freq Trim": filter frequency with the Cutoff control at 0 (666 Hz +-50 Hz)
    float emphasisK  = 5.0f;          // "Emphasis" (R135): loop gain at Emphasis 10; self-oscillation starts at 4 (Emphasis 8)
    float vcaBalance = 0.0f;          // "VCA Balance" (R120): input offset of the VCA
};

// Panel + off-panel controls. Normalised unless noted.
struct Params
{
    float masterVolume = 0.75f;       // 0..1
    // Controllers
    float tune       = 0.0f;          // -1..1 -> +-3 semitones
    float glide      = 0.0f;          // 0..1 -> 2 ms .. 3 s for the whole keyboard (10 %..90 %)
    float pitchWheel = 0.0f;          // -1..1
    float modWheel   = 0.0f;          // 0..1
    // Mod section
    float lfoRate    = 0.5f;          // 0..1 geometric 0.26 .. 31 Hz
    int   lfoShape   = 0;             // 0 triangle, 1 square
    bool  modOsc     = false;
    bool  modVcf     = false;
    // Oscillators
    int   oct1 = 1, wave1 = 0;        // 0 = 32', 16', 8'   | 0 saw, 1 triangle, 2 pulse 10 %
    bool  sync = false;
    int   oct2 = 0, wave2 = 0;        // 0 = 16', 8', 4'    | 0 saw, 1 triangle, 2 square
    float interval = 0.0f;            // -1..1 -> +-7 semitones (perfect fifth), centre = unison
    // Mixer
    float mixOsc1 = 0.0f, mixOsc2 = 0.0f;
    // Filter
    float cutoff     = 0.0f;          // panel units -5..+5 (0.8 octave per unit, 8 octaves in all)
    float emphasis   = 0.0f;          // 0..1
    float contourAmt = 0.0f;          // 0..1 (8 octaves at 1)
    int   kbdTrack   = 0;             // 0 off, 1 half, 2 full
    // Contours (knob positions 0..1)
    float fAttack = 0.0f, fDecay = 0.0f, fSustain = 1.0f;
    float lAttack = 0.0f, lDecay = 0.0f, lSustain = 1.0f;
    bool  release = false;
    // Off-faceplate options (neutral by default except the age)
    float ageYear    = 1983.0f;       // 1979..2026 (1979 = new)
    float masterTuneCents = 0.0f;
    float velocityAmount  = 0.0f;
    Service service;
};
} // namespace mm
