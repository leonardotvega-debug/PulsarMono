#pragma once
#include <JuceHeader.h>
#include "../DSP/SynthVoice.h"

namespace pulsar
{
// Flat data-only struct describing one factory preset. PluginProcessor::loadPreset()
// maps this onto VoiceParams + the effects chain parameters.
struct PresetData
{
    juce::String name, category;

    // Voice / glide
    VoiceMode voiceMode; GlideMode glideMode; float glideMs;

    // Oscillators
    WaveShape osc1, osc2; float osc1Coarse, osc2Coarse, osc1Level, osc2Level, pwm;
    float subLevel, subOctave; float noiseLevel;
    int unisonVoices; float unisonDetuneCents;

    // Filter
    FilterType filterType; FilterSlope filterSlope;
    float cutoffHz, resonance, drive, keyTrack, filterEnvAmt;

    // Envelopes: A, D, S, R (ms, ms, 0-1, ms) for amp then filter
    float ampA, ampD, ampS, ampR;
    float filtA, filtD, filtS, filtR;

    // LFO1
    LFOShape lfo1Shape; float lfo1RateHz; bool lfo1Sync; float lfo1ToFilter, lfo1ToPitch, lfo1ToPWM;

    // FX
    float crushBits, crushSR, crushAsym, crushDrive, crushToneHz, crushMix;
    float chorusRate, chorusDepth, chorusMix;
    float delayTimeMs, delayFeedback, delayMix;
    float reverbSize, reverbMix;
};

inline const std::array<PresetData, 16>& getFactoryPresets()
{
    static const std::array<PresetData, 16> presets { {
        // ---------------- LEADS (5) ----------------
        { "Neon Fifth Lead", "Lead",
          VoiceMode::Legato, GlideMode::LegatoOnly, 45.0f,
          WaveShape::Saw, WaveShape::Square, 0.0f, 7.0f, 0.75f, 0.4f, 0.5f,
          0.0f, -1.0f, 0.0f, 3, 14.0f,
          FilterType::LowPass, FilterSlope::Slope24, 3200.0f, 0.28f, 0.15f, 0.4f, 0.35f,
          3.0f, 120.0f, 0.85f, 180.0f,
          5.0f, 300.0f, 0.5f, 400.0f,
          LFOShape::Sine, 5.5f, false, 0.08f, 0.0f, 0.0f,
          8.0f, 0.0f, 0.1f, 0.0f, 2000.0f, 0.0f,
          0.6f, 0.2f, 0.15f,
          280.0f, 0.25f, 0.12f,
          0.3f, 0.18f },

        { "Klaxon Ripper", "Lead",
          VoiceMode::Mono, GlideMode::Always, 25.0f,
          WaveShape::Saw, WaveShape::Saw, 0.0f, 0.0f, 0.7f, 0.7f, 0.5f,
          0.3f, -1.0f, 0.05f, 5, 22.0f,
          FilterType::LowPass, FilterSlope::Slope12, 5200.0f, 0.35f, 0.4f, 0.3f, 0.4f,
          2.0f, 80.0f, 0.9f, 120.0f,
          4.0f, 200.0f, 0.6f, 250.0f,
          LFOShape::Square, 6.0f, false, 0.15f, 0.0f, 0.0f,
          10.0f, 0.05f, 0.25f, 0.35f, 3500.0f, 0.2f,
          0.4f, 0.1f, 0.1f,
          200.0f, 0.2f, 0.08f,
          0.25f, 0.12f },

        { "Glass Pluck Lead", "Lead",
          VoiceMode::Poly, GlideMode::LegatoOnly, 15.0f,
          WaveShape::Triangle, WaveShape::Sine, 0.0f, 12.0f, 0.8f, 0.3f, 0.5f,
          0.0f, -1.0f, 0.0f, 1, 0.0f,
          FilterType::LowPass, FilterSlope::Slope24, 4500.0f, 0.15f, 0.0f, 0.2f, 0.6f,
          1.0f, 350.0f, 0.1f, 400.0f,
          0.5f, 250.0f, 0.05f, 300.0f,
          LFOShape::Sine, 3.0f, false, 0.0f, 0.0f, 0.0f,
          16.0f, 0.0f, 0.0f, 0.0f, 4000.0f, 0.0f,
          0.3f, 0.15f, 0.25f,
          320.0f, 0.3f, 0.2f,
          0.4f, 0.3f },

        { "Wobble Talker", "Lead",
          VoiceMode::Legato, GlideMode::Always, 70.0f,
          WaveShape::PWM, WaveShape::Square, 0.0f, -12.0f, 0.7f, 0.5f, 0.4f,
          0.4f, -1.0f, 0.0f, 3, 10.0f,
          FilterType::BandPass, FilterSlope::Slope24, 1200.0f, 0.55f, 0.25f, 0.35f, 0.5f,
          5.0f, 150.0f, 0.8f, 200.0f,
          5.0f, 150.0f, 0.7f, 200.0f,
          LFOShape::Triangle, 4.2f, true, 0.6f, 0.0f, 0.5f,
          9.0f, 0.0f, 0.15f, 0.1f, 1800.0f, 0.05f,
          0.5f, 0.25f, 0.2f,
          350.0f, 0.3f, 0.15f,
          0.35f, 0.2f },

        { "Supersaw Anthem", "Lead",
          VoiceMode::Poly, GlideMode::LegatoOnly, 20.0f,
          WaveShape::Saw, WaveShape::Saw, 0.0f, 0.0f, 0.65f, 0.65f, 0.5f,
          0.0f, -1.0f, 0.0f, 7, 18.0f,
          FilterType::LowPass, FilterSlope::Slope12, 6000.0f, 0.2f, 0.1f, 0.25f, 0.3f,
          8.0f, 200.0f, 0.85f, 300.0f,
          8.0f, 200.0f, 0.7f, 300.0f,
          LFOShape::Sine, 0.4f, false, 0.05f, 0.0f, 0.0f,
          16.0f, 0.0f, 0.0f, 0.0f, 2500.0f, 0.0f,
          0.35f, 0.3f, 0.3f,
          260.0f, 0.22f, 0.18f,
          0.5f, 0.28f },

        // ---------------- BASSES (5) ----------------
        { "Sub Punch Bass", "Bass",
          VoiceMode::Mono, GlideMode::LegatoOnly, 35.0f,
          WaveShape::Square, WaveShape::Sine, 0.0f, -12.0f, 0.6f, 0.7f, 0.5f,
          0.6f, -2.0f, 0.0f, 1, 0.0f,
          FilterType::LowPass, FilterSlope::Slope24, 900.0f, 0.25f, 0.2f, 0.5f, 0.6f,
          1.0f, 90.0f, 0.4f, 90.0f,
          1.0f, 120.0f, 0.2f, 100.0f,
          LFOShape::Sine, 2.0f, false, 0.0f, 0.0f, 0.0f,
          16.0f, 0.0f, 0.0f, 0.0f, 3000.0f, 0.0f,
          0.0f, 0.0f, 0.0f,
          0.0f, 0.0f, 0.0f,
          0.15f, 0.05f },

        { "Growl Reese", "Bass",
          VoiceMode::Mono, GlideMode::Always, 40.0f,
          WaveShape::Saw, WaveShape::Saw, 0.0f, 0.15f, 0.7f, 0.7f, 0.5f,
          0.3f, -1.0f, 0.0f, 4, 28.0f,
          FilterType::LowPass, FilterSlope::Slope12, 700.0f, 0.4f, 0.5f, 0.4f, 0.35f,
          2.0f, 60.0f, 0.9f, 150.0f,
          3.0f, 80.0f, 0.6f, 150.0f,
          LFOShape::Sine, 5.0f, false, 0.2f, 0.0f, 0.0f,
          7.0f, 0.15f, 0.35f, 0.3f, 800.0f, 0.3f,
          0.2f, 0.1f, 0.05f,
          180.0f, 0.15f, 0.05f,
          0.1f, 0.03f },

        { "Acid Squelch", "Bass",
          VoiceMode::Mono, GlideMode::Always, 55.0f,
          WaveShape::Saw, WaveShape::Saw, 0.0f, 0.0f, 0.8f, 0.0f, 0.5f,
          0.0f, -1.0f, 0.0f, 1, 0.0f,
          FilterType::LowPass, FilterSlope::Slope24, 400.0f, 0.75f, 0.35f, 0.15f, 0.85f,
          1.0f, 250.0f, 0.0f, 60.0f,
          1.0f, 350.0f, 0.0f, 80.0f,
          LFOShape::Square, 0.3f, false, 0.0f, 0.0f, 0.0f,
          8.0f, 0.0f, 0.15f, 0.15f, 1200.0f, 0.15f,
          0.0f, 0.0f, 0.0f,
          150.0f, 0.1f, 0.0f,
          0.05f, 0.0f },

        { "808 Slide", "Bass",
          VoiceMode::Mono, GlideMode::Always, 110.0f,
          WaveShape::Sine, WaveShape::Sine, 0.0f, 0.0f, 0.0f, 0.9f, 0.5f,
          0.9f, -1.0f, 0.0f, 1, 0.0f,
          FilterType::LowPass, FilterSlope::Slope24, 1200.0f, 0.1f, 0.15f, 0.0f, 0.1f,
          1.0f, 400.0f, 0.3f, 500.0f,
          1.0f, 400.0f, 0.3f, 500.0f,
          LFOShape::Sine, 1.0f, false, 0.0f, 0.0f, 0.0f,
          16.0f, 0.0f, 0.0f, 0.0f, 4000.0f, 0.0f,
          0.0f, 0.0f, 0.0f,
          0.0f, 0.0f, 0.0f,
          0.1f, 0.03f },

        { "Digital Grime Bass", "Bass",
          VoiceMode::Legato, GlideMode::LegatoOnly, 20.0f,
          WaveShape::Square, WaveShape::PWM, 0.0f, -12.0f, 0.6f, 0.5f, 0.35f,
          0.4f, -1.0f, 0.08f, 2, 16.0f,
          FilterType::LowPass, FilterSlope::Slope12, 850.0f, 0.45f, 0.6f, 0.3f, 0.4f,
          1.0f, 100.0f, 0.7f, 120.0f,
          2.0f, 120.0f, 0.5f, 130.0f,
          LFOShape::SampleHold, 8.0f, true, 0.3f, 0.0f, 0.3f,
          5.0f, 0.4f, 0.45f, 0.45f, 900.0f, 0.4f,
          0.15f, 0.1f, 0.05f,
          160.0f, 0.2f, 0.08f,
          0.1f, 0.05f },

        // ---------------- KEYS / PLUCKS (3) ----------------
        { "Chime Pluck", "Key/Pluck",
          VoiceMode::Poly, GlideMode::LegatoOnly, 10.0f,
          WaveShape::Triangle, WaveShape::Sine, 0.0f, 19.0f, 0.75f, 0.25f, 0.5f,
          0.0f, -1.0f, 0.0f, 1, 0.0f,
          FilterType::LowPass, FilterSlope::Slope24, 5000.0f, 0.1f, 0.0f, 0.15f, 0.5f,
          1.0f, 300.0f, 0.0f, 350.0f,
          0.5f, 200.0f, 0.0f, 250.0f,
          LFOShape::Sine, 4.0f, false, 0.0f, 0.0f, 0.0f,
          16.0f, 0.0f, 0.0f, 0.0f, 4500.0f, 0.0f,
          0.25f, 0.2f, 0.25f,
          380.0f, 0.28f, 0.22f,
          0.35f, 0.25f },

        { "EP Warmth", "Key/Pluck",
          VoiceMode::Poly, GlideMode::LegatoOnly, 8.0f,
          WaveShape::Sine, WaveShape::Triangle, 0.0f, 12.0f, 0.7f, 0.35f, 0.5f,
          0.15f, -1.0f, 0.0f, 1, 0.0f,
          FilterType::LowPass, FilterSlope::Slope12, 3000.0f, 0.12f, 0.05f, 0.2f, 0.3f,
          3.0f, 500.0f, 0.3f, 600.0f,
          2.0f, 400.0f, 0.2f, 500.0f,
          LFOShape::Sine, 3.5f, false, 0.0f, 0.02f, 0.0f,
          16.0f, 0.0f, 0.0f, 0.0f, 3500.0f, 0.0f,
          0.45f, 0.3f, 0.3f,
          300.0f, 0.25f, 0.15f,
          0.3f, 0.2f },

        { "Mono Marimba Stab", "Key/Pluck",
          VoiceMode::Legato, GlideMode::LegatoOnly, 12.0f,
          WaveShape::Triangle, WaveShape::Square, 0.0f, 24.0f, 0.8f, 0.15f, 0.5f,
          0.2f, -1.0f, 0.0f, 1, 0.0f,
          FilterType::LowPass, FilterSlope::Slope24, 3800.0f, 0.2f, 0.0f, 0.25f, 0.55f,
          1.0f, 220.0f, 0.0f, 200.0f,
          1.0f, 180.0f, 0.0f, 180.0f,
          LFOShape::Sine, 2.5f, false, 0.0f, 0.0f, 0.0f,
          16.0f, 0.0f, 0.0f, 0.0f, 4000.0f, 0.0f,
          0.2f, 0.15f, 0.15f,
          220.0f, 0.18f, 0.1f,
          0.3f, 0.15f },

        // ---------------- PADS (3) ----------------
        { "Aurora Wash Pad", "Pad",
          VoiceMode::Poly, GlideMode::Always, 300.0f,
          WaveShape::Saw, WaveShape::PWM, 0.0f, 0.05f, 0.6f, 0.6f, 0.4f,
          0.2f, -1.0f, 0.03f, 6, 20.0f,
          FilterType::LowPass, FilterSlope::Slope12, 2200.0f, 0.2f, 0.0f, 0.2f, 0.3f,
          900.0f, 700.0f, 0.75f, 1400.0f,
          1000.0f, 800.0f, 0.6f, 1600.0f,
          LFOShape::Sine, 0.15f, false, 0.25f, 0.0f, 0.2f,
          16.0f, 0.0f, 0.0f, 0.0f, 5000.0f, 0.0f,
          0.7f, 0.4f, 0.4f,
          450.0f, 0.35f, 0.3f,
          0.75f, 0.5f },

        { "Velvet Strings", "Pad",
          VoiceMode::Poly, GlideMode::LegatoOnly, 150.0f,
          WaveShape::Saw, WaveShape::Sine, 0.0f, 0.0f, 0.55f, 0.45f, 0.5f,
          0.0f, -1.0f, 0.0f, 4, 9.0f,
          FilterType::LowPass, FilterSlope::Slope24, 1800.0f, 0.15f, 0.0f, 0.15f, 0.25f,
          700.0f, 600.0f, 0.8f, 1200.0f,
          800.0f, 500.0f, 0.7f, 1300.0f,
          LFOShape::Triangle, 0.25f, false, 0.1f, 0.0f, 0.0f,
          16.0f, 0.0f, 0.0f, 0.0f, 4500.0f, 0.0f,
          0.5f, 0.35f, 0.35f,
          400.0f, 0.3f, 0.25f,
          0.65f, 0.45f },

        { "Haunted Choir Pad", "Pad",
          VoiceMode::Poly, GlideMode::Always, 400.0f,
          WaveShape::Triangle, WaveShape::Square, 0.0f, 7.0f, 0.5f, 0.4f, 0.5f,
          0.1f, -1.0f, 0.05f, 5, 15.0f,
          FilterType::BandPass, FilterSlope::Slope12, 1400.0f, 0.4f, 0.1f, 0.1f, 0.2f,
          1200.0f, 900.0f, 0.65f, 1800.0f,
          1000.0f, 800.0f, 0.5f, 1600.0f,
          LFOShape::Sine, 0.1f, false, 0.35f, 0.03f, 0.0f,
          6.0f, 0.1f, 0.2f, 0.0f, 1800.0f, 0.1f,
          0.65f, 0.45f, 0.4f,
          500.0f, 0.4f, 0.35f,
          0.85f, 0.6f }
    } };
    return presets;
}
}
