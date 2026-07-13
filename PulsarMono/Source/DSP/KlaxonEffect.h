#pragma once
#include <JuceHeader.h>
#include "Oscillator.h"
#include "MultiModeFilter.h"

namespace pulsar
{
// THE FUN FEATURE.
// A big glowing red button labelled "KLAXON". One tap fires a self-contained,
// self-terminating ~900ms "air-horn drop" stab: two detuned square oscillators
// glide DOWN a fifth over ~250ms (classic dubstep/DJ airhorn gesture), driven
// through a fast-closing resonant low-pass sweep and pushed hard into
// square-wave hard clipping, then decays with a short noisy tail. It's loud,
// a little ridiculous, and instantly recognizable once you've heard it once -
// exactly the kind of "one-button personality" a knob-heavy plugin needs.
// It sums directly into the main output post-FX so it always cuts through.
class KlaxonEffect
{
public:
    void prepare (double sr)
    {
        sampleRate = sr;
        oscA.setSampleRate (sr); oscB.setSampleRate (sr);
        oscA.setShape (WaveShape::Square); oscB.setShape (WaveShape::Square);
        filter.setSampleRate (sr);
        filter.setType (FilterType::LowPass);
        filter.setSlope (FilterSlope::Slope24);
    }

    void trigger()
    {
        active = true;
        ageSamples = 0;
        totalSamples = (int) (0.9 * sampleRate);
    }

    bool isActive() const { return active; }

    float renderNextSample()
    {
        if (! active) return 0.0f;

        float t = (float) ageSamples / (float) totalSamples; // 0..1 over the whole hit

        // Pitch: starts high (E5 ~659Hz), glides down a perfect fifth then settles, classic siren dive
        float startHz = 659.25f, endHz = 440.0f;
        float pitchT = juce::jlimit (0.0f, 1.0f, t / 0.28f); // dive happens in first 28%
        float freq = juce::jmap (std::pow (pitchT, 0.5f), 0.0f, 1.0f, startHz, endHz);
        oscA.setFrequency (freq);
        oscB.setFrequency (freq * 1.006f); // slight detune for beefiness

        float raw = 0.6f * oscA.renderNextSample() + 0.6f * oscB.renderNextSample();

        // Amplitude envelope: fast attack, held blare, tail decay
        float amp;
        if (t < 0.02f)        amp = t / 0.02f;
        else if (t < 0.55f)   amp = 1.0f;
        else                  amp = juce::jlimit (0.0f, 1.0f, 1.0f - (t - 0.55f) / 0.45f);
        amp *= amp; // steeper tail

        // Filter sweep: bright and open at the hit, closes down through the tail
        float cutoff = juce::jmap (juce::jlimit (0.0f, 1.0f, t), 0.0f, 1.0f, 6000.0f, 500.0f);
        filter.updateCoefficients (cutoff, 0.55f, 0.0f);
        float filtered = filter.processSample (raw);

        // Hard clip for extra rasp
        float clipped = juce::jlimit (-0.8f, 0.8f, filtered * 2.2f);

        ageSamples++;
        if (ageSamples >= totalSamples) active = false;

        return clipped * amp * outputGain;
    }

    float outputGain = 0.9f;

private:
    double sampleRate = 44100.0;
    BlepOscillator oscA, oscB;
    MultiModeFilter filter;
    bool active = false;
    int ageSamples = 0, totalSamples = 0;
};
}
