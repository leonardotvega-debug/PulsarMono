#pragma once
#include <JuceHeader.h>

namespace pulsar
{
enum class LFOShape { Sine, Triangle, Square, SawUp, SampleHold };

class LFO
{
public:
    void setSampleRate (double sr) { sampleRate = sr; }
    void setShape (LFOShape s) { shape = s; }

    // Free-running rate in Hz (used when tempoSynced == false)
    void setRateHz (float hz) { freeRateHz = hz; }

    // When synced, division is e.g. 0.25 = 1/16, 1.0 = 1/4, 4.0 = whole note (in beats)
    void setTempoSync (bool sync, double bpm = 120.0, float beatDivision = 0.25f)
    {
        tempoSynced = sync; this->bpm = bpm; this->beatDivision = beatDivision;
    }

    void reset() { phase = 0.0f; heldValue = randGen.nextFloat() * 2.0f - 1.0f; }

    float renderNextSample()
    {
        float rateHz = tempoSynced ? (float) (bpm / 60.0) / beatDivision : freeRateHz;
        float inc = rateHz / (float) sampleRate;

        float out = 0.0f;
        switch (shape)
        {
            case LFOShape::Sine:     out = std::sin (phase * juce::MathConstants<float>::twoPi); break;
            case LFOShape::Triangle: out = phase < 0.5f ? (4.0f * phase - 1.0f) : (3.0f - 4.0f * phase); break;
            case LFOShape::Square:   out = phase < 0.5f ? 1.0f : -1.0f; break;
            case LFOShape::SawUp:    out = 2.0f * phase - 1.0f; break;
            case LFOShape::SampleHold:
                out = heldValue;
                break;
        }

        float prevPhase = phase;
        phase += inc;
        if (phase >= 1.0f)
        {
            phase -= 1.0f;
            if (shape == LFOShape::SampleHold)
                heldValue = randGen.nextFloat() * 2.0f - 1.0f;
        }
        juce::ignoreUnused (prevPhase);
        return out;
    }

private:
    double sampleRate = 44100.0, bpm = 120.0;
    float freeRateHz = 2.0f, beatDivision = 0.25f, phase = 0.0f, heldValue = 0.0f;
    bool tempoSynced = false;
    LFOShape shape = LFOShape::Sine;
    juce::Random randGen;
};
}
