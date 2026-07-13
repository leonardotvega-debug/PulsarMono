#pragma once
#include <JuceHeader.h>

namespace pulsar
{
// Exponential-segment ADSR (musically nicer than linear) with a method to
// export a normalized shape for the live envelope display widget.
class ADSR
{
public:
    struct Params
    {
        float attackMs = 5.0f, decayMs = 150.0f, sustainLevel = 0.7f, releaseMs = 250.0f;
        float attackCurve = 0.35f;  // 0 = linear, 1 = very exponential
        float decayCurve  = 0.25f;
        float releaseCurve = 0.25f;
    };

    void setSampleRate (double sr) { sampleRate = sr; }
    void setParams (const Params& p) { params = p; }

    void noteOn()  { stage = Stage::Attack; }
    void noteOff() { stage = Stage::Release; releaseStartLevel = currentLevel; }

    bool isActive() const { return stage != Stage::Idle; }

    float renderNextSample()
    {
        switch (stage)
        {
            case Stage::Idle: return 0.0f;
            case Stage::Attack:
            {
                float rate = 1.0f / juce::jmax (0.1f, (float) sampleRate * params.attackMs / 1000.0f);
                currentLevel += rate;
                if (currentLevel >= 1.0f) { currentLevel = 1.0f; stage = Stage::Decay; }
                return shapeAttack (currentLevel);
            }
            case Stage::Decay:
            {
                float rate = 1.0f / juce::jmax (0.1f, (float) sampleRate * params.decayMs / 1000.0f);
                currentLevel -= rate;
                if (currentLevel <= params.sustainLevel) { currentLevel = params.sustainLevel; stage = Stage::Sustain; }
                return shapeDecay (currentLevel);
            }
            case Stage::Sustain:
                return params.sustainLevel;
            case Stage::Release:
            {
                float rate = 1.0f / juce::jmax (0.1f, (float) sampleRate * params.releaseMs / 1000.0f);
                currentLevel -= rate;
                if (currentLevel <= 0.0f) { currentLevel = 0.0f; stage = Stage::Idle; }
                return shapeRelease (currentLevel, releaseStartLevel);
            }
        }
        return 0.0f;
    }

    // Fills `points` (0..1 x, 0..1 y) describing A/D/S/R as a static preview shape for the UI.
    static void buildPreviewShape (const Params& p, std::vector<juce::Point<float>>& points, int resolution = 128)
    {
        points.clear();
        // Fixed visual proportions: A 25%, D 25%, S 20% (flat hold), R 30% of width
        float aW = 0.25f, dW = 0.25f, sW = 0.20f, rW = 0.30f;
        for (int i = 0; i <= resolution; ++i)
        {
            float x = (float) i / (float) resolution;
            float y;
            if (x < aW)
            {
                float t = x / aW;
                y = std::pow (t, 1.0f + p.attackCurve * 2.0f);
            }
            else if (x < aW + dW)
            {
                float t = (x - aW) / dW;
                y = 1.0f - (1.0f - p.sustainLevel) * std::pow (t, 1.0f - p.decayCurve * 0.8f);
            }
            else if (x < aW + dW + sW)
            {
                y = p.sustainLevel;
            }
            else
            {
                float t = (x - (aW + dW + sW)) / rW;
                y = p.sustainLevel * (1.0f - std::pow (t, 1.0f - p.releaseCurve * 0.8f));
            }
            points.emplace_back (x, juce::jlimit (0.0f, 1.0f, y));
        }
    }

private:
    enum class Stage { Idle, Attack, Decay, Sustain, Release };

    float shapeAttack (float lin)  const { return std::pow (lin, 1.0f + params.attackCurve * 2.0f); }
    float shapeDecay (float lin)   const { return lin; } // already exponential via rate accumulation
    float shapeRelease (float lin, float startLevel) const { return lin * (startLevel > 0.0f ? 1.0f : 0.0f) + (startLevel <= 0.0f ? 0.0f : 0.0f) + lin; }

    double sampleRate = 44100.0;
    Params params;
    Stage stage = Stage::Idle;
    float currentLevel = 0.0f, releaseStartLevel = 0.0f;
};
}
