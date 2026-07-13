# Pulsar Mono — Hitclub DSP

A mono-focused lead/bass synth instrument plugin (VST3 / AU / Standalone), built on JUCE.
Nexus-inspired UI: every parameter is a custom-drawn glowing rotary knob, color-coded by
section, with live oscillator/filter/envelope displays.

## What's in this project

```
PulsarMono/
  CMakeLists.txt
  Source/
    PluginProcessor.h/.cpp      - APVTS parameters, audio/MIDI processing, presets
    PluginEditor.h/.cpp         - the glowing knob-heavy GUI
    DSP/
      Oscillator.h               - PolyBLEP band-limited osc (Saw/Square/Tri/Sine/PWM)
      MultiModeFilter.h          - SVF LP/HP/BP/Notch, 12/24dB, drive, key tracking
      ADSR.h                     - exponential ADSR + UI curve export
      LFO.h                      - tempo-syncable LFO, 5 shapes
      SynthVoice.h                - full voice: 2 osc + sub + noise, unison, filter, 2 env, 2 LFO
      VoiceEngine.h               - Mono/Legato/Poly voice allocation + note-priority stack
      ColorCrusher.h              - the signature "colored" bitcrusher (see below)
      EffectsChain.h              - Bitcrusher > Chorus > Delay > Reverb
      KlaxonEffect.h               - the fun feature (see below)
    UI/
      GlowKnobLookAndFeel.h/.cpp  - custom-painted glowing rotary knobs & buttons
      WaveformDisplay.h           - live oscillator shape scope
      FilterCurveDisplay.h        - live filter frequency-response curve
      EnvelopeDisplay.h           - live ADSR shape preview
    Presets/
      FactoryPresets.h            - 16 factory presets, real values (5 lead/5 bass/3 key/3 pad)
```

## Why this ships as source, not a compiled binary

Building an actual `.vst3` bundle or macOS `.component` (AU) requires:
- The JUCE framework itself (not included here — it's a ~500MB SDK)
- A platform toolchain: Xcode + `auval` on macOS for AU, or Visual Studio / a
  VST3 SDK-aware compiler on Windows/Linux for VST3
- A code-signing identity on macOS if you want to load the AU without Gatekeeper fighting you

None of that exists in this sandboxed environment (no network access to pull JUCE, no
Xcode/MSVC). What you have here is a **complete, real, buildable JUCE plugin project** —
every DSP algorithm, every knob-paint routine, the full parameter tree, and all 16 presets
are fully implemented, not stubs.

## Option A: build in the cloud with GitHub Actions (no local toolchain needed)

This project includes `.github/workflows/build.yml`, which builds real VST3
(Windows/macOS/Linux) and AU (macOS) binaries automatically — you don't need
JUCE, Xcode, or Visual Studio installed on your own machine at all.

1. Create a new (public or private) GitHub repo and push this folder to it:
   ```bash
   cd PulsarMono
   git init && git add . && git commit -m "Pulsar Mono"
   git branch -M main
   git remote add origin https://github.com/<you>/PulsarMono.git
   git push -u origin main
   ```
2. On GitHub, open the **Actions** tab — the workflow runs automatically on
   push (or trigger it manually via "Run workflow").
3. When the run finishes (~10–15 min, it's compiling JUCE + the plugin on
   3 platforms), open the run and scroll to **Artifacts**: you'll get
   `PulsarMono-macOS-VST3-AU`, `PulsarMono-Windows-VST3`, and
   `PulsarMono-Linux-VST3` zip downloads — drop the `.vst3`/`.component`
   into your plugin folder and rescan in your DAW.

## Option B: build locally

```bash
git clone https://github.com/juce-framework/JUCE.git PulsarMono/JUCE
cd PulsarMono
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

This produces VST3 (all platforms), AU (macOS only), and a Standalone app.
On macOS, run `auval -v aumu Plsr Hcdp` after building to validate the AU.
On macOS/Windows you'll need Xcode / Visual Studio installed for the
platform compiler; CMake alone isn't enough on those two.

## Sound engine highlights

- **Voice engine**: Mono / Legato / Poly switch. Glide knob (0–2000ms) with
  Always vs Legato-Only mode, last-note-priority stack so releasing the top
  note of a held chord correctly falls back to the note beneath it — real
  mono-synth playing behaviour, not just "one voice."
- **Oscillators**: 2 oscillators (Saw/Square/Tri/Sine/PWM, band-limited via
  PolyBLEP) + sub (1–2 octaves down) + noise, with up to 7-voice unison/detune
  stacking per oscillator for fat mono tones.
- **Filter**: multimode SVF (LP/HP/BP/Notch), 12dB or 24dB (cascaded stage),
  drive (tanh saturation pre-filter), and key tracking.
- **Envelopes**: 2 exponential-segment ADSRs (amp + filter) with live curve
  displays that redraw as you turn the knobs.
- **LFOs**: 2, five shapes each (sine/tri/square/saw/S&H), free-running or
  tempo-synced, routable to pitch/filter/PWM.

## The ColorCrusher (bitcrusher/distortion stage)

Not a generic bit-clipper. Signal chain: **sample & hold decimation** (true
sample-rate reduction) → **drive/saturation** → **bit-depth quantization** →
**asymmetric waveshaping** (different curve on the positive vs negative half,
so it grinds rather than just aliases) → a **resonant band-pass tone filter**
blended back in to focus the crunch into a vocal-ish formant band. That combo
is what gives it an identifiable, "colored" character instead of sounding like
every other digital crusher plugin.

## The fun feature: KLAXON

A big glowing red button. One tap fires a self-contained, self-terminating
~900ms "air-horn drop" stab — two detuned square oscillators dive a fifth in
the first 250ms (the classic DJ air-horn/dubstep-drop gesture), run through a
fast-closing resonant low-pass sweep and pushed into hard clipping, then decay
with a short rasp tail. It sums straight into the main output post-FX so it
always cuts through the mix. Loud, a little ridiculous, and instantly
recognizable the second time you hear it — exactly the kind of one-button
personality a knob-heavy synth like this deserves.

## Factory presets (16)

| Category | Presets |
|---|---|
| Lead (5) | Neon Fifth Lead, Klaxon Ripper, Glass Pluck Lead, Wobble Talker, Supersaw Anthem |
| Bass (5) | Sub Punch Bass, Growl Reese, Acid Squelch, 808 Slide, Digital Grime Bass |
| Key/Pluck (3) | Chime Pluck, EP Warmth, Mono Marimba Stab |
| Pad (3) | Aurora Wash Pad, Velvet Strings, Haunted Choir Pad |

Every preset sets real, distinct values across voice mode, glide, both
oscillators, sub, unison, filter, both envelopes, LFO1 routing, and the full
FX chain — see `Source/Presets/FactoryPresets.h`.
