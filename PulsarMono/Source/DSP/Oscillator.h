#pragma once
#include <JuceHeader.h>

namespace pulsar
{
enum class WaveShape { Saw, Square, Triangle, Sine, PWM };

// PolyBLEP band-limited oscillator. Single voice-of-unison; the Voice class
// stacks N of these with detune spread for the "fat mono" unison feature.
class BlepOscillator
{
public:
    void setSampleRate (double sr) { sampleRate = sr; }

    void setFrequency (float hz) { freq = hz; phaseInc = freq / (float) sampleRate; }
    void setShape (WaveShape s)   { shape = s; }
    void setPulseWidth (float pw) { pulseWidth = juce::jlimit (0.02f, 0.98f, pw); }
    void resetPhase (float p = 0.0f) { phase = p; }

    // Returns current sample in [-1, 1] and advances phase.
    float renderNextSample()
    {
        float out = 0.0f;
        switch (shape)
        {
            case WaveShape::Sine:
                out = std::sin (phase * juce::MathConstants<float>::twoPi);
                break;
            case WaveShape::Saw:
                out = 2.0f * phase - 1.0f;
                out -= polyBlep (phase, phaseInc);
                break;
            case WaveShape::Square:
                out = phase < 0.5f ? 1.0f : -1.0f;
                out += polyBlep (phase, phaseInc);
                out -= polyBlep (std::fmod (phase + 0.5f, 1.0f), phaseInc);
                break;
            case WaveShape::PWM:
                out = phase < pulseWidth ? 1.0f : -1.0f;
                out += polyBlep (phase, phaseInc);
                out -= polyBlep (std::fmod (phase + (1.0f - pulseWidth), 1.0f), phaseInc);
                break;
            case WaveShape::Triangle:
            {
                // Integrated square -> triangle (leaky integrator keeps it band-limited enough)
                float sq = phase < 0.5f ? 1.0f : -1.0f;
                sq += polyBlep (phase, phaseInc);
                sq -= polyBlep (std::fmod (phase + 0.5f, 1.0f), phaseInc);
                triState = triState + 4.0f * phaseInc * sq;
                triState *= 0.999f; // gentle leak to avoid DC drift
                out = triState;
                break;
            }
        }

        phase += phaseInc;
        if (phase >= 1.0f) phase -= 1.0f;
        return out;
    }

    // For the live waveform display: render one static cycle without touching playback phase.
    void renderPreviewCycle (float* buffer, int numSamples, float previewPW = 0.5f) const
    {
        float p = 0.0f, inc = 1.0f / (float) numSamples, tri = 0.0f;
        for (int i = 0; i < numSamples; ++i)
        {
            float out = 0.0f;
            switch (shape)
            {
                case WaveShape::Sine:   out = std::sin (p * juce::MathConstants<float>::twoPi); break;
                case WaveShape::Saw:    out = 2.0f * p - 1.0f; break;
                case WaveShape::Square: out = p < 0.5f ? 1.0f : -1.0f; break;
                case WaveShape::PWM:    out = p < previewPW ? 1.0f : -1.0f; break;
                case WaveShape::Triangle:
                    out = p < 0.5f ? (4.0f * p - 1.0f) : (3.0f - 4.0f * p);
                    break;
            }
            buffer[i] = out;
            p += inc;
        }
        juce::ignoreUnused (tri);
    }

private:
    static float polyBlep (float t, float dt)
    {
        if (dt <= 0.0f) return 0.0f;
        if (t < dt)
        {
            float x = t / dt;
            return x + x - x * x - 1.0f;
        }
        if (t > 1.0f - dt)
        {
            float x = (t - 1.0f) / dt;
            return x * x + x + x + 1.0f;
        }
        return 0.0f;
    }

    double sampleRate = 44100.0;
    float freq = 440.0f, phase = 0.0f, phaseInc = 0.0f;
    float pulseWidth = 0.5f;
    float triState = 0.0f;
    WaveShape shape = WaveShape::Saw;
};
}
