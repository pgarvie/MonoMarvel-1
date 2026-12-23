#pragma once
#include "Common.h"
#include "Params.h"
#include "Keyboard.h"
#include "Sources.h"
#include "Filter.h"
#include "Modulation.h"

namespace mm
{
// Monophonic engine: 32-key keyboard (low-note priority, linear glide with track-and-hold, single trigger),
// OSC 1 + OSC 2 (hard sync) -> mixer with overdrive -> 4-pole ladder -> VCA, two four-part contour generators.
class Engine
{
public:
    void prepare (double sampleRate)
    {
        fs = (float) sampleRate;
        kb.reset(); tones.reset(); lfo.prepare (fs);
        fEnv.reset(); lEnv.reset(); ladder.reset(); dec.reset(); rngSeed.seed (0x51D3u);
        vGlide = 0.0f; gate = false; trigPending = false;
        vcaGain = 0.0f; dcZ = dcIn = 0.0f; outHp = outHpIn = 0.0f;
        bend = 0.0f; wheel = 0.0f; chunkPhase = 0;
        dcCoef = std::exp (-kTwoPi * 5.0f / (2.0f * fs));
        gainCoef = 1.0f - std::exp (-1.0f / (0.001f * fs));
        for (int i = 0; i < 4; ++i) { driftState[i] = 0; driftRng[i].seed (0x1234u + (uint32_t) i * 977u); driftFixed[i] = driftRng[i].bi(); }
        control (true);
    }

    void setParams (const Params& p) { P = p; tones.setDuty (0.10f); }
    void noteOn (int note, int velocity)
    {
        if (kb.noteOn (note, (float) velocity / 127.0f)) { gate = true; if (kb.takeTrigger()) trigPending = true; }
    }
    void noteOff (int note) { if (kb.noteOff (note)) gate = kb.anyHeld(); }
    void allNotesOff() { for (int n = kLowNote; n <= kHighNote; ++n) kb.noteOff (n); gate = false; }
    void setPitchBend (float b) { bend = clampf (b, -1.0f, 1.0f); }   // host pitch bend, added to the Pitch wheel
    void setModWheel (float w) { wheel = clampf (w, 0.0f, 1.0f); }    // host CC1, combined with the Mod wheel (max)

    float filterContour() const { return fEnv.value(); }
    float loudnessContour() const { return lEnv.value(); }
    float currentVoltage() const { return vGlide; }
    float filterCutoffHz() const { return fcHz; }
    float osc1Frequency() const { return inc1 * 2.0f * fs; }
    float osc2Frequency() const { return inc2 * 2.0f * fs; }

    void process (float* out, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            if (chunkPhase == 0) control (false);
            chunkPhase = (chunkPhase + 1) % kChunk;
            out[i] = tickSample();
        }
    }

    // keyboard voltage of a MIDI note: 0 V at low F, kbdSpan volts at high C
    static float keyVoltage (int note, const Service& s)
    {
        return s.kbdSpan * (float) (note - kLowNote) / (float) (kNumKeys - 1);
    }

private:
    void control (bool first)
    {
        const Service& sv = P.service;

        // ---- keyboard voltage + linear glide; the sample-and-hold freezes the pitch when all keys are up ----
        const float vTarget = keyVoltage (kLowNote + kb.priorityKey(), sv);
        if (first) vGlide = vTarget;
        else if (gate)
        {
            if (P.glide < 0.003f) vGlide = vTarget;
            else
            {
                const float full = 0.002f * std::pow (1500.0f, P.glide);              // seconds, 10 %..90 % of the keyboard
                const float step = 0.8f * sv.kbdSpan / full * (float) kChunk / fs;    // volts per chunk
                const float d = vTarget - vGlide;
                vGlide += std::fabs (d) <= step ? d : (d > 0 ? step : -step);
            }
        }

        // ---- LFO and mod wheel ----
        lfo.advance (P.lfoRate, P.lfoShape, kChunk);
        const float swing = lfo.value();
        const float mw = std::max (wheel, P.modWheel);

        // ---- age / drift (new unit = 1979, 2026 = fully aged) ----
        const float age = clampf ((P.ageYear - 1979.0f) / 47.0f, 0.0f, 1.0f);
        for (int i = 0; i < 4; ++i)
            driftState[i] += (driftRng[i].bi() * 0.02f - driftState[i] * 0.0004f) * ((float) kChunk / 48000.0f) * 20.0f;
        auto drift = [&] (int i, float maxCents) { return age * maxCents * (0.6f * driftFixed[i] + 0.4f * clampf (driftState[i], -1.0f, 1.0f)) / 1200.0f; };

        // ---- oscillator pitch (octaves relative to the low-F reference at 32') ----
        float w = clampf (P.pitchWheel + bend, -1.0f, 1.0f);                // electrical dead band around the detent (CR3/CR4)
        w = w < 0 ? -std::max (0.0f, -w - 0.03f) / 0.97f : std::max (0.0f, w - 0.03f) / 0.97f;
        const float bendOct = w * 8.0f / 12.0f;                              // "greater than +-a perfect fifth" (hypothesis P6)
        const float masterOct = P.masterTuneCents / 1200.0f;
        const float tuneOct = P.tune * 3.0f / 12.0f;                         // +-3 semitones (specification)
        const float modOct = P.modOsc ? mw * swing : 0.0f;                   // 3 V swing = 1 octave at full wheel (specification)
        const float common = masterOct + tuneOct + modOct + (P.sync ? 0.0f : bendOct);
        auto hf = [&] (float cents) { return (cents / 1200.0f) * std::max (0.0f, vGlide) / 4.0f; };
        const float intervalOct = P.interval * 7.0f / 12.0f;                 // +-perfect fifth
        const float f1 = sv.range1Hz * std::exp2 ((float) P.oct1 + sv.scale1 * vGlide + hf (sv.hiEnd1) + common + drift (0, 10.0f));
        const float f2 = sv.range2Hz * std::exp2 (1.0f + (float) P.oct2 + sv.scale2 * vGlide + hf (sv.hiEnd2) + common
                                                   + (P.sync ? bendOct : 0.0f) + intervalOct + drift (1, 10.0f));
        inc1 = clampf (f1 / (2.0f * fs), 1.0e-6f, 0.45f);   // sources run at 2x the host rate
        inc2 = clampf (f2 / (2.0f * fs), 1.0e-6f, 0.45f);

        // ---- contours ----
        fEnv.setParams (P.fAttack, P.fDecay, P.fSustain, P.release, fs);
        lEnv.setParams (P.lAttack, P.lDecay, P.lSustain, P.release, fs);

        // ---- mixer: linear level pots, overdriven at 10 ----
        gOsc1 = P.mixOsc1; gOsc2 = P.mixOsc2;

        // ---- filter (octaves around the 666 Hz reference) ----
        const float trackAmt = P.kbdTrack == 2 ? 1.0f : (P.kbdTrack == 1 ? 0.5f : 0.0f);
        const float cv = P.cutoff * 0.8f
                       + trackAmt * sv.filterScale * vGlide
                       + P.contourAmt * 8.0f * fEnv.value()
                       + (P.modVcf ? mw * 4.5f * swing : 0.0f)
                       + drift (3, 120.0f);
        fcHz = clampf (sv.filterFreqHz * std::exp2 (cv), 14.0f, 0.45f * 2.0f * fs);
        fcHz = std::min (fcHz, 40000.0f);
        kFb = sv.emphasisK * P.emphasis;
        ladder.setCoeffs (fcHz, kFb, 2.0f * fs);

        velGain = 1.0f - P.velocityAmount * (1.0f - kb.velocity());
        masterGain = 2.0f * P.masterVolume * P.masterVolume;
    }

    // One host-rate sample = two sub-samples at 2x: sources, mixer and ladder all run oversampled
    // (polyBLEP aliasing and the overdrive non-linearity are both handled), then one half-band decimation.
    float tickSample()
    {
        const bool trig = trigPending; trigPending = false;
        fEnv.tick (gate, trig);
        const float vcaTarget = lEnv.tick (gate, trig);

        float sub[2];
        for (int j = 0; j < 2; ++j)
        {
            const ToneSources::Out t = tones.tick (inc1, inc2, P.sync);
            const float w1 = P.wave1 == 0 ? t.saw1 : (P.wave1 == 1 ? t.tri1 : t.pul1);
            const float w2 = P.wave2 == 0 ? t.saw2 : (P.wave2 == 1 ? t.tri2 : t.sq2);
            const float mix = (gOsc1 * w1 + gOsc2 * w2) * kMixDrive;
            const float hp = mix - dcIn + dcCoef * dcZ; dcIn = mix; dcZ = hp;      // AC coupling
            sub[j] = ladder.process (hp + 1.0e-6f * rngSeed.bi());                 // tiny seed lets self-oscillation start
        }
        const float y = dec.push2 (sub[0], sub[1]);
        vcaGain += (vcaTarget - vcaGain) * gainCoef;
        const float o = (y + P.service.vcaBalance) * vcaGain * velGain * masterGain;
        const float ohp = o - outHpIn + 0.9993f * outHp; outHpIn = o; outHp = ohp;
        const float a = std::fabs (ohp);
        return a < 0.9f ? ohp : (ohp < 0 ? -1.0f : 1.0f) * (0.9f + 0.1f * std::tanh ((a - 0.9f) * 10.0f));
    }

    static constexpr float kMixDrive = 0.7f;   // filter-input drive: both levels at 10 overdrive the ladder (manual p. 36)

    float fs = 48000.0f;
    Params P;
    Keyboard kb; ToneSources tones; Lfo lfo; Contour fEnv, lEnv;
    Ladder ladder; Decimator2x dec; Rng rngSeed;
    float vGlide = 0, inc1 = 0.001f, inc2 = 0.001f, fcHz = 666, kFb = 0;
    float gOsc1 = 0, gOsc2 = 0;
    float vcaGain = 0, velGain = 1, masterGain = 1, gainCoef = 0.02f;
    float dcZ = 0, dcIn = 0, dcCoef = 0.999f, outHp = 0, outHpIn = 0;
    float bend = 0, wheel = 0;
    int chunkPhase = 0; bool gate = false, trigPending = false;
    float driftState[4] = {}, driftFixed[4] = {}; Rng driftRng[4];
};
} // namespace mm
