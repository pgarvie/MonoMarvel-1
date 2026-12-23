# MonoMarvel-1

VST3 / Standalone monophonic synthesizer by PLEXIS Labs. Third of the trilogy of replicas of 1979-1981 monosynths
(after MegaGamma-1 and MonoShady-1). **Documentation only**: the design is inspired by the Moog Prodigy (1979);
the name and trademarks of the original are not used in the plugin or its interface.

## Signal path (modelled on the circuit description and the owner's manual)
- Keyboard F-C (32 keys, MIDI 41-72), 1 V/oct, **lowest-key priority**, **single triggering**, linear glide (sample & hold).
- OSC 1 (saw / triangle / 10 % pulse, 32'-16'-8') and OSC 2 (saw / triangle / 50 % square, 16'-8'-4', Interval +-P5), hard Sync
  (OSC 2 reset by OSC 1; with Sync on, the Pitch wheel moves OSC 2 only). Alias-free (PolyBLEP / PolyBLAMP).
- Mod oscillator (triangle / square, 0.26-31 Hz), Oscillator Mod and Filter Mod switches, Modulation wheel sets the amount.
- Mixer (OSC 1, OSC 2, no noise) overdriving the filter, 24 dB/oct ladder (2x oversampled), Emphasis (self-oscillation past 8),
  Cutoff -5..+5, Kbd tracking Off/Half/Full, Filter contour amount.
- Two identical contour generators (filter, loudness), RC model, Release switch; master volume after the VCA.
- No arpeggiator, chorus or delay (maybe later).

## Panel
UI in English. OPTIONS drawer (off the faceplate, neutral by default): unit age (1979-2026, default 1983), master tune, velocity,
out-of-range notes. SERVICE drawer: the trimmers of the schematic (Osc 1/2 Freq, Scale, Hi End, Kbd scale, Filter scale, Filter
frequency, Emphasis, VCA balance) with "Reset to nominal". 23 factory presets transcribed from the sound charts of the manual
(+ Init), user presets (`.mm1preset`) in `PLEXIS Labs/MonoMarvel-1/Presets`.

## Known caveats
- Reference pitch: low F at 32' = 43.6535 Hz (equal temperament, in tune with a DAW). The manual states 44.4 Hz; set the Range trimmers to 44.4 to match.
- Hypotheses not checked on a real unit: pitch-wheel range (+-8 semitones), contour and mod-rate scales, 666 Hz filter reference,
  linear Interval law (+-7 semitones), 0.8 octave per Cutoff unit. Factory presets are read from the chart dots (+-1 graduation).
- Windows build is done by GitHub Actions (`.github/workflows/build.yml`); DSP tests run first.

## Build
`cmake -S . -B build -A x64` then `cmake --build build --config Release --target MonoMarvel1_VST3`.
DSP tests (no JUCE): `cmake -S . -B build-tests -DMM1_TESTS_ONLY=ON && cmake --build build-tests && ctest --test-dir build-tests`.
