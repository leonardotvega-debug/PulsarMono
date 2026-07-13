#pragma once
#include <JuceHeader.h>
#include "ColorCrusher.h"

namespace pulsar
{
// Chorus > Delay > Reverb, sitting after the ColorCrusher in the signal path.
class EffectsChain
{
public:
    void prepare (double sr, int blockSize, int numChannels)
    {
        sampleRate = sr;
        juce::dsp::ProcessSpec spec { sr, (juce::uint32) blockSize, (juce::uint32) numChannels };

        crusher.prepare (sr);

        chorus.prepare (spec);
        chorus.setRate (0.8f);
        chorus.setDepth (0.25f);
        chorus.setCentreDelay (7.0f);
        chorus.setFeedback (0.15f);
        chorus.setMix (0.0f);

        delay.prepare (spec);
        delay.setMaximumDelayInSamples ((int) (2.0 * sr));

        reverb.prepare (spec);
        reverbParams.roomSize = 0.5f;
        reverbParams.damping = 0.5f;
        reverbParams.wetLevel = 0.0f;
        reverbParams.dryLevel = 1.0f;
        reverb.setParameters (reverbParams);
    }

    void setCrusherParams (float bits, float srReduction01, float asym01, float drive, float toneHz, float toneRes, float mix)
    {
        crusher.setBitDepth (bits);
        crusher.setSampleRateReduction (srReduction01);
        crusher.setAsymmetry (asym01);
        crusher.setDrive (drive);
        crusher.setToneHz (toneHz);
        crusher.setToneResonance (toneRes);
        crusher.setMix (mix);
    }

    void setChorusParams (float rateHz, float depth01, float mix01, float feedback01)
    {
        chorus.setRate (rateHz); chorus.setDepth (depth01); chorus.setMix (mix01); chorus.setFeedback (feedback01);
    }

    void setDelayParams (float timeMs, float feedback01, float mix01, bool synced, double bpm, float division)
    {
        delayMix = mix01;
        delayFeedback = feedback01;
        delayTimeSamples = (float) ((synced ? (60000.0 / bpm) * division : timeMs) * sampleRate / 1000.0);
    }

    void setReverbParams (float size01, float damping01, float mix01)
    {
        reverbParams.roomSize = size01; reverbParams.damping = damping01;
        reverbParams.wetLevel = mix01; reverbParams.dryLevel = 1.0f - mix01 * 0.5f;
        reverb.setParameters (reverbParams);
    }

    // Mono-focused processing (PULSAR's engine is mono/legato core, stereo width comes from chorus)
    void processBlock (juce::AudioBuffer<float>& buffer)
    {
        auto* left = buffer.getWritePointer (0);
        auto* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : left;
        int n = buffer.getNumSamples();

        // Bitcrusher / color stage (mono character, applied per channel)
        for (int i = 0; i < n; ++i)
        {
            left[i] = crusher.processSample (left[i]);
            if (right != left) right[i] = crusher.processSample (right[i]);
        }

        // Delay (simple feedback delay per channel, mono-summed feed for glue)
        for (int i = 0; i < n; ++i)
        {
            float in = left[i];
            float delayed = delayLineL.popSample (0, delayTimeSamples, true);
            float toWrite = in + delayed * delayFeedback;
            delayLineL.pushSample (0, toWrite);
            left[i] = in * (1.0f - delayMix) + delayed * delayMix;

            if (right != left)
            {
                float inR = right[i];
                float delayedR = delayLineR.popSample (0, delayTimeSamples, true);
                delayLineR.pushSample (0, inR + delayedR * delayFeedback);
                right[i] = inR * (1.0f - delayMix) + delayedR * delayMix;
            }
        }

        juce::dsp::AudioBlock<float> block (buffer);
        juce::dsp::ProcessContextReplacing<float> ctx (block);
        chorus.process (ctx);
        reverb.process (ctx);
    }

    void reset()
    {
        crusher.reset(); chorus.reset(); reverb.reset();
        delayLineL.reset(); delayLineR.reset();
    }

    void prepareDelayLines (double sr)
    {
        delayLineL.prepare ({ sr, 512, 1 });
        delayLineR.prepare ({ sr, 512, 1 });
        delayLineL.setMaximumDelayInSamples ((int) (2.0 * sr));
        delayLineR.setMaximumDelayInSamples ((int) (2.0 * sr));
    }

private:
    double sampleRate = 44100.0;
    ColorCrusher crusher;
    juce::dsp::Chorus<float> chorus;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> delayLineL, delayLineR;
    float delayTimeSamples = 300.0f, delayFeedback = 0.35f, delayMix = 0.0f;
    juce::dsp::Reverb reverb;
    juce::dsp::Reverb::Parameters reverbParams;
};
}
