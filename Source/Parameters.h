#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <cstring>
#include "DSP/Params.h"
#include "DSP/Modulation.h"

// Parameter table. Panel controls use the units printed on the faceplate (0..10, -5..+5, +-2 ...).
// IDs are stored in DAW projects: never rename them.
namespace pid
{
enum class Kind { Float, Choice, Bool };
struct Spec
{
    const char* id; const char* name; Kind kind;
    float lo, hi, def, step;
    const char* choices;   // '|'-separated (Choice kind)
};

inline const std::vector<Spec>& all()
{
    static const std::vector<Spec> v = {
        // ---- panel ----
        { "volume",     "Master Volume",   Kind::Float, 0, 10, 7.0f, 0.01f, "" },
        { "tune",       "Tune",            Kind::Float, -3, 3, 0, 0.01f, "" },
        { "glide",      "Glide",           Kind::Float, 0, 10, 0, 0.01f, "" },
        { "pitchWheel", "Pitch Wheel",     Kind::Float, -1, 1, 0, 0.001f, "" },
        { "modWheel",   "Modulation Wheel", Kind::Float, 0, 1, 0, 0.001f, "" },
        { "lfoRate",    "Mod Rate",        Kind::Float, 0, 1, 0.5f, 0.0005f, "" },          // knob position, 0.26 .. 31 Hz
        { "lfoShape",   "Mod Shape",       Kind::Choice, 0, 1, 0, 1, "Triangle|Square" },
        { "modOsc",     "Oscillator Mod",  Kind::Bool, 0, 1, 0, 1, "" },
        { "modVcf",     "Filter Mod",      Kind::Bool, 0, 1, 0, 1, "" },
        { "oct1",       "Osc 1 Octave",    Kind::Choice, 0, 2, 1, 1, "32'|16'|8'" },
        { "wave1",      "Osc 1 Waveform",  Kind::Choice, 0, 2, 0, 1, "Saw|Triangle|Pulse" },
        { "sync",       "Sync Osc 2 to Osc 1", Kind::Bool, 0, 1, 0, 1, "" },
        { "oct2",       "Osc 2 Octave",    Kind::Choice, 0, 2, 1, 1, "16'|8'|4'" },
        { "wave2",      "Osc 2 Waveform",  Kind::Choice, 0, 2, 0, 1, "Saw|Triangle|Square" },
        { "interval",   "Interval (semitones)", Kind::Float, -7, 7, 0, 0.01f, "" },
        { "mixOsc1",    "Mixer Osc 1",     Kind::Float, 0, 10, 8, 0.01f, "" },
        { "mixOsc2",    "Mixer Osc 2",     Kind::Float, 0, 10, 0, 0.01f, "" },
        { "cutoff",     "Cutoff Frequency", Kind::Float, -5, 5, 3, 0.01f, "" },
        { "emphasis",   "Emphasis",        Kind::Float, 0, 10, 0, 0.01f, "" },
        { "contourAmt", "Contour Amount",  Kind::Float, 0, 10, 0, 0.01f, "" },
        { "kbdTrack",   "Filter Kbd Tracking", Kind::Choice, 0, 2, 1, 1, "Off|Half|Full" },
        { "fAttack",    "Filter Attack",   Kind::Float, 0, 1, 0, 0.0005f, "" },            // knob positions (time scale)
        { "fDecay",     "Filter Decay/Release", Kind::Float, 0, 1, 0.55f, 0.0005f, "" },
        { "fSustain",   "Filter Sustain",  Kind::Float, 0, 10, 10, 0.01f, "" },
        { "release",    "Release",         Kind::Bool, 0, 1, 0, 1, "" },
        { "lAttack",    "Loudness Attack", Kind::Float, 0, 1, 0, 0.0005f, "" },
        { "lDecay",     "Loudness Decay/Release", Kind::Float, 0, 1, 0.55f, 0.0005f, "" },
        { "lSustain",   "Loudness Sustain", Kind::Float, 0, 10, 10, 0.01f, "" },
        // ---- off-faceplate options (neutral by default, except the age) ----
        { "ageYear",    "Unit Age (year)", Kind::Float, 1979, 2026, 1983, 1, "" },
        { "masterTune", "Master Tune (cents)", Kind::Float, -100, 100, 0, 0.1f, "" },
        { "velocity",   "Velocity Amount", Kind::Float, 0, 1, 0, 0.01f, "" },
        { "outOfRange", "Out-of-range Notes", Kind::Choice, 0, 1, 0, 1, "Ignore|Fold octaves" },
        // ---- SERVICE trimmers (defaults = nominal values) ----
        { "svRange1",   "Osc 1 Freq Hz",        Kind::Float, 42.3f, 45.0f, 43.6535f, 0.0001f, "" },
        { "svScale1",   "Osc 1 Scale",          Kind::Float, 0.97f, 1.03f, 1, 0.0005f, "" },
        { "svHiEnd1",   "Osc 1 Hi End (cents)", Kind::Float, -50, 50, 0, 0.1f, "" },
        { "svRange2",   "Osc 2 Freq Hz",        Kind::Float, 42.3f, 45.0f, 43.6535f, 0.0001f, "" },
        { "svScale2",   "Osc 2 Scale",          Kind::Float, 0.97f, 1.03f, 1, 0.0005f, "" },
        { "svHiEnd2",   "Osc 2 Hi End (cents)", Kind::Float, -50, 50, 0, 0.1f, "" },
        { "svKbdScale", "Keyboard Scale (V)",   Kind::Float, 2.45f, 2.7f, 31.0f / 12.0f, 0.0001f, "" },
        { "svFilterScale", "Filter Scale",      Kind::Float, 0.9f, 1.1f, 1, 0.0005f, "" },
        { "svFilterFreq", "Filter Freq Trim Hz", Kind::Float, 616, 716, 666, 0.1f, "" },
        { "svEmphasis", "Emphasis Trim",        Kind::Float, 4.5f, 5.5f, 5.0f, 0.005f, "" },
        { "svVca",      "VCA Balance",          Kind::Float, -0.05f, 0.05f, 0, 0.0005f, "" },
    };
    return v;
}
inline bool isOption (const char* id) { return ! std::strcmp (id, "ageYear") || ! std::strcmp (id, "masterTune") || ! std::strcmp (id, "velocity") || ! std::strcmp (id, "outOfRange"); }
inline bool isService (const char* id) { return std::strncmp (id, "sv", 2) == 0 && id[2] >= 'A' && id[2] <= 'Z'; }
inline bool isTimeKnob (const char* id) { return ! std::strcmp (id, "fAttack") || ! std::strcmp (id, "fDecay") || ! std::strcmp (id, "lAttack") || ! std::strcmp (id, "lDecay"); }

inline juce::String formatTime (float seconds)
{
    if (seconds < 0.995f) return juce::String (juce::roundToInt (seconds * 1000.0f)) + " ms";
    return juce::String (seconds, seconds < 9.95f ? 2 : 1) + " s";
}
inline float lfoHz (float pos01) { return 0.26f * std::pow (31.0f / 0.26f, juce::jlimit (0.0f, 1.0f, pos01)); }
} // namespace pid

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (const auto& s : pid::all())
    {
        const juce::ParameterID id { s.id, 1 };
        switch (s.kind)
        {
            case pid::Kind::Float:
            {
                juce::AudioParameterFloatAttributes a;
                if (pid::isTimeKnob (s.id))
                    a = a.withStringFromValueFunction ([] (float v, int) { return pid::formatTime (mm::TimeScale::seconds (v)); });
                else if (! std::strcmp (s.id, "lfoRate"))
                    a = a.withStringFromValueFunction ([] (float v, int) { return juce::String (pid::lfoHz (v), 2) + " Hz"; });
                layout.add (std::make_unique<juce::AudioParameterFloat> (id, s.name, juce::NormalisableRange<float> (s.lo, s.hi, s.step), s.def, a));
                break;
            }
            case pid::Kind::Choice:
            {
                juce::StringArray c = juce::StringArray::fromTokens (s.choices, "|", "");
                layout.add (std::make_unique<juce::AudioParameterChoice> (id, s.name, c, (int) s.def));
                break;
            }
            case pid::Kind::Bool:
                layout.add (std::make_unique<juce::AudioParameterBool> (id, s.name, s.def > 0.5f));
                break;
        }
    }
    return layout;
}
