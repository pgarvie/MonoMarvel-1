#pragma once
#include "Common.h"

namespace mm
{
// ---- contour time knob -------------------------------------------------------------------------
// Knob printed 1 MSEC .. 10 SEC (owner's manual: attack 1 ms to 10 s, decay/release 1 ms to 10 s).
// Anchor angles are read off the faceplate photos (hypothesis P4): 1 ms, 10, 100, 400, 700 ms, 1, 1.5, 3, 6, 9, 10 s.
struct TimeScale
{
    static constexpr int N = 11;
    static constexpr float angle[N] = { -135, -112, -90, -64, -38, 0, 25, 50, 85, 112, 135 };
    static constexpr float secs[N]  = { 0.001f, 0.01f, 0.1f, 0.4f, 0.7f, 1.0f, 1.5f, 3.0f, 6.0f, 9.0f, 10.0f };
    // knob position 0..1 (0 = 7:30 o'clock, 1 = 4:30 o'clock) -> seconds
    static float seconds (float pos)
    {
        const float a = -135.0f + 270.0f * clampf (pos, 0.0f, 1.0f);
        for (int i = 1; i < N; ++i)
            if (a <= angle[i])
            {
                const float u = (a - angle[i - 1]) / (angle[i] - angle[i - 1]);
                return secs[i - 1] * std::pow (secs[i] / secs[i - 1], u);
            }
        return secs[N - 1];
    }
    static float position (float seconds_)
    {
        const float s = clampf (seconds_, secs[0], secs[N - 1]);
        for (int i = 1; i < N; ++i)
            if (s <= secs[i] * 1.00001f)
            {
                const float u = std::log (s / secs[i - 1]) / std::log (secs[i] / secs[i - 1]);
                return ((angle[i - 1] + u * (angle[i] - angle[i - 1])) + 135.0f) / 270.0f;
            }
        return 1.0f;
    }
};

// Contour generator (one per VCA / VCF): four parts. The attack charges a capacitor towards +12 V and the dual timer
// switches to decay when it reaches +8 V (service manual 2.2.5), so the attack is an exponential segment cut at
// 8 V; the decay is an exponential discharge down to the sustain voltage (0..8 V) which is held while a key is down;
// the release is a quick discharge (Release OFF) or the same discharge as the decay (Release ON).
// Output 0..1 (1 = 8 V). Single triggering: the caller gives one trigger per "first key after all keys released".
class Contour
{
public:
    void reset() { v = 0.0; phase = Idle; }
    // attackPos/decayPos: knob positions 0..1; sustain 0..1; release: Release switch.
    void setParams (float attackPos, float decayPos, float sustain01, bool releaseOn, float sampleRate)
    {
        const double fs = sampleRate;
        const double Ta = TimeScale::seconds (attackPos), Td = TimeScale::seconds (decayPos);
        aAtt  = 1.0 - std::exp (-1.0 / ((Ta / std::log (3.0)) * fs));   // 0 -> 8 V on the way to 12 V takes ln(3) time constants
        aDec  = 1.0 - std::exp (-1.0 / ((Td / 3.0) * fs));              // ~95 % of the fall within the printed time
        aFast = 1.0 - std::exp (-1.0 / (0.004 * fs));
        sustain = (double) clampf (sustain01, 0.0f, 1.0f);
        relOn = releaseOn;
    }
    float tick (bool gate, bool trigger)
    {
        if (trigger && gate) phase = Attack;
        if (! gate && (phase == Attack || phase == Decay)) phase = Release;
        switch (phase)
        {
            case Attack:
                v += (1.5 - v) * aAtt;
                if (v >= 1.0) { v = 1.0; phase = Decay; }
                break;
            case Decay:
                v += (sustain - v) * aDec;
                break;
            case Release:
                v -= v * (relOn ? aDec : aFast);
                if (v < 1.0e-6) { v = 0.0; phase = Idle; }
                break;
            default: break;
        }
        return (float) v;
    }
    float value() const { return (float) v; }
    bool active() const { return phase != Idle; }
private:
    enum Phase { Idle, Attack, Decay, Release };
    double v = 0.0, aAtt = 0.01, aDec = 0.001, aFast = 0.01, sustain = 1.0;
    Phase phase = Idle; bool relOn = false;
};

// Modulation oscillator, 0.26 .. 31 Hz (specification). The output is a 3 V peak-to-peak swing (= 1.0 here):
// the triangle is centred on 0 (+-0.5), the square sits between 0 and 1 (trills go up from the note), service manual 2.2.3.
class Lfo
{
public:
    void prepare (float sampleRate) { fs = sampleRate; reset(); }
    void reset() { ph = 0; u = 0; }
    static float rateHz (float pos01) { return 0.26f * std::pow (31.0f / 0.26f, clampf (pos01, 0.0f, 1.0f)); }
    void advance (float rate01, int wave, int samples)
    {
        ph += rateHz (rate01) * (float) samples / fs;
        if (ph >= 1.0f) ph -= std::floor (ph);
        u = wave == 0 ? (ph < 0.5f ? 2.0f * ph : 2.0f - 2.0f * ph) - 0.5f
                      : (ph < 0.5f ? 0.0f : 1.0f);
    }
    float value() const { return u; }
private:
    float fs = 48000, ph = 0, u = 0;
};
} // namespace mm
