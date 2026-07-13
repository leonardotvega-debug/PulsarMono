#pragma once
#include <JuceHeader.h>
#include "MultiModeFilter.h"

namespace pulsar
{
// PULSAR's signature dirt box. Not a generic bit-crusher/clipper: it chains
// four stages so it has an identifiable "colored" character rather than
// just harsh digital aliasing:
//   1) Sample & hold decimation (sample-rate reduction)
//   2) Quantization to N bits (bit depth reduction)
//   3) Asymmetric waveshaper (different curve on + and - halves -> adds
//      even harmonics / a "grindy" analog-ish grit rather than pure digital foldover)
//   4) A resonant tone filter (band-pass SVF) that can be swept to focus
//      the crunch into a vocal-like formant band ("Tone" knob)
class ColorCrusher
{
public:
    void prepare (double sr) { sampleRate = sr; toneFilter.setSampleRate (sr); toneFilter.setType (FilterType::BandPass); }

    void setBitDepth (float bits)     { bitDepth = juce::jlimit (1.0f, 16.0f, bits); }
    void setSampleRateReduction (float ratio01) { holdSamples = juce::jmax (1, (int) (ratio01 * 40.0f)); } // 0 = off, 1 = extreme (~40x downsample)
    void setAsymmetry (float amt01)   { asymmetry = juce::jlimit (0.0f, 1.0f, amt01); }
    void setDrive (float d)           { drive = juce::jmax (0.0f, d); }
    void setToneHz (float hz)         { toneHz = hz; }
    void setToneResonance (float r01) { toneRes = juce::jlimit (0.0f, 0.98f, r01); }
    void setMix (float m01)           { mix = juce::jlimit (0.0f, 1.0f, m01); }

    float processSample (float x)
    {
        float dry = x;

        // 1) Sample-rate reduction via sample & hold
        if (holdCounter <= 0)
        {
            heldSample = x;
            holdCounter = holdSamples;
        }
        holdCounter--;
        float y = heldSample;

        // 2) Drive into the crush stage for extra grit
        y = std::tanh (y * (1.0f + drive * 3.0f));

        // 3) Bit depth quantization
        float levels = std::pow (2.0f, bitDepth);
        y = std::floor (y * levels * 0.5f + 0.5f) / (levels * 0.5f);

        // 4) Asymmetric waveshaping - different curve for pos vs neg half
        if (y >= 0.0f)
            y = std::pow (y, 1.0f + asymmetry * 0.6f);
        else
            y = -std::pow (-y, 1.0f - asymmetry * 0.4f);

        // 5) Resonant tone filter to focus/color the crunch
        toneFilter.updateCoefficients (toneHz, toneRes, 0.0f);
        float toned = toneFilter.processSample (y);
        y = juce::jmap (colorAmount, y, toned);

        return dry * (1.0f - mix) + y * mix;
    }

    void reset() { holdCounter = 0; heldSample = 0.0f; toneFilter.reset(); }

    float colorAmount = 0.6f; // internal blend between raw crush and tone-filtered crush

private:
    double sampleRate = 44100.0;
    float bitDepth = 8.0f, asymmetry = 0.3f, drive = 0.2f, toneHz = 1500.0f, toneRes = 0.4f, mix = 1.0f;
    int holdSamples = 1, holdCounter = 0;
    float heldSample = 0.0f;
    MultiModeFilter toneFilter;
};
}
