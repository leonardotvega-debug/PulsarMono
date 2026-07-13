#pragma once
#include <JuceHeader.h>

namespace pulsar
{
enum class FilterType { LowPass, HighPass, BandPass, Notch };
enum class FilterSlope { Slope12, Slope24 };

// Zero-delay-feedback state variable filter (Chamberlin/Andrew Simper style),
// cascaded once more internally when Slope24 is selected.
class SVFStage
{
public:
    void setSampleRate (double sr) { sampleRate = sr; }

    void update (float cutoffHz, float resonance)
    {
        cutoffHz = juce::jlimit (20.0f, 20000.0f, cutoffHz);
        float g = std::tan (juce::MathConstants<float>::pi * cutoffHz / (float) sampleRate);
        float k = 2.0f - 2.0f * juce::jlimit (0.0f, 0.98f, resonance); // resonance 0..1 -> k 2..~0
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
        this->g = g; this->k = k;
    }

    struct Outputs { float lp, hp, bp, notch; };

    Outputs process (float x)
    {
        float v3 = x - ic2eq;
        float v1 = a1 * ic1eq + a2 * v3;
        float v2 = ic2eq + a2 * ic1eq + a3 * v3;
        ic1eq = 2.0f * v1 - ic1eq;
        ic2eq = 2.0f * v2 - ic2eq;

        Outputs o;
        o.bp = v1;
        o.lp = v2;
        o.hp = x - k * v1 - v2;
        o.notch = x - k * v1;
        return o;
    }

    void reset() { ic1eq = ic2eq = 0.0f; }

private:
    double sampleRate = 44100.0;
    float g = 0.0f, k = 1.0f, a1 = 0.0f, a2 = 0.0f, a3 = 0.0f;
    float ic1eq = 0.0f, ic2eq = 0.0f;
};

class MultiModeFilter
{
public:
    void setSampleRate (double sr) { sampleRate = sr; stage1.setSampleRate (sr); stage2.setSampleRate (sr); }
    void setType (FilterType t)   { type = t; }
    void setSlope (FilterSlope s) { slope = s; }
    void setDrive (float d)       { driveAmount = d; } // 0..1, tanh saturation pre-filter
    void setKeyTrack (float amt)  { keyTrackAmount = amt; } // 0..1

    // baseCutoffHz: cutoff before key tracking; noteHz: currently playing note freq (60 = C4-ish ref of 261.6Hz)
    void updateCoefficients (float baseCutoffHz, float resonance01, float noteHz)
    {
        float tracked = baseCutoffHz;
        if (keyTrackAmount > 0.0f && noteHz > 0.0f)
        {
            float semisFromRef = 12.0f * std::log2 (noteHz / 261.626f);
            float trackMul = std::pow (2.0f, (semisFromRef * keyTrackAmount) / 12.0f);
            tracked = baseCutoffHz * trackMul;
        }
        stage1.update (tracked, resonance01);
        stage2.update (tracked, resonance01);
        lastCutoff = tracked;
    }

    float processSample (float x)
    {
        // Drive: soft saturation into the filter for character
        if (driveAmount > 0.0f)
        {
            float pre = 1.0f + driveAmount * 4.0f;
            x = std::tanh (x * pre) / std::tanh (pre);
        }

        auto o1 = stage1.process (x);
        float y1 = selectOutput (o1);

        if (slope == FilterSlope::Slope12)
            return y1;

        auto o2 = stage2.process (y1);
        return selectOutput (o2);
    }

    float getLastCutoffHz() const { return lastCutoff; }

    void reset() { stage1.reset(); stage2.reset(); }

    // Returns normalized magnitude response 0..1 across 20Hz-20kHz for UI curve display.
    void computeResponseCurve (float* magnitudesOut, int numPoints, float cutoffHz, float resonance01) const
    {
        float g = std::tan (juce::MathConstants<float>::pi * cutoffHz / (float) sampleRate);
        float k = 2.0f - 2.0f * juce::jlimit (0.0f, 0.98f, resonance01);
        for (int i = 0; i < numPoints; ++i)
        {
            float t = (float) i / (float) (numPoints - 1);
            float freq = 20.0f * std::pow (1000.0f, t); // log sweep 20Hz..20kHz
            float w = juce::MathConstants<float>::twoPi * freq / (float) sampleRate;
            std::complex<float> z (std::cos (w), std::sin (w));
            std::complex<float> gC (g, 0.0f);
            std::complex<float> num, den;
            std::complex<float> one (1.0f, 0.0f);

            // Approximate analog-style magnitude per mode for display purposes
            float wc = juce::MathConstants<float>::twoPi * cutoffHz;
            float s2 = w * w;
            float mag = 1.0f;
            switch (type)
            {
                case FilterType::LowPass:  mag = wc * wc / std::sqrt (std::pow (wc * wc - s2 * 20000.0f, 2.0f) + 1.0f); break;
                case FilterType::HighPass: mag = s2 * 5.0f / (s2 * 5.0f + wc * wc * 0.0001f + 1.0f); break;
                case FilterType::BandPass: mag = 1.0f / (1.0f + std::pow ((freq - cutoffHz) / (cutoffHz * 0.5f + 20.0f), 2.0f)); break;
                case FilterType::Notch:    mag = 1.0f - 1.0f / (1.0f + std::pow ((freq - cutoffHz) / (cutoffHz * 0.3f + 10.0f), 2.0f)); break;
            }
            juce::ignoreUnused (num, den, one, z, gC);
            mag = juce::jlimit (0.0f, 1.3f, mag * (1.0f + resonance01 * (std::abs (freq - cutoffHz) < cutoffHz * 0.15f ? 1.5f : 0.0f)));
            if (slope == FilterSlope::Slope24) mag *= mag; // steeper visual slope
            magnitudesOut[i] = mag;
        }
    }

private:
    float selectOutput (const SVFStage::Outputs& o) const
    {
        switch (type)
        {
            case FilterType::LowPass:  return o.lp;
            case FilterType::HighPass: return o.hp;
            case FilterType::BandPass: return o.bp;
            case FilterType::Notch:    return o.notch;
        }
        return o.lp;
    }

    double sampleRate = 44100.0;
    FilterType type = FilterType::LowPass;
    FilterSlope slope = FilterSlope::Slope24;
    float driveAmount = 0.0f, keyTrackAmount = 0.0f, lastCutoff = 1000.0f;
    SVFStage stage1, stage2;
};
}
