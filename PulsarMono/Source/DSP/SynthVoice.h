#pragma once
#include <JuceHeader.h>
#include "Oscillator.h"
#include "MultiModeFilter.h"
#include "ADSR.h"
#include "LFO.h"
#include "SynthSound.h"

namespace pulsar
{
enum class VoiceMode { Mono, Legato, Poly };
enum class GlideMode { Always, LegatoOnly };

static constexpr int kMaxUnison = 7;

// All the parameters a voice needs each block, pulled from the APVTS by the processor.
struct VoiceParams
{
    // Oscillators
    WaveShape osc1Shape = WaveShape::Saw, osc2Shape = WaveShape::Saw;
    float osc1Coarse = 0.0f, osc2Coarse = -12.0f;  // semitones
    float osc1Fine = 0.0f, osc2Fine = 0.0f;        // cents
    float osc1Level = 0.8f, osc2Level = 0.5f;
    float pwmAmount = 0.5f;
    float subLevel = 0.4f, subOctave = -1.0f;      // -1 or -2 octaves
    WaveShape subShape = WaveShape::Sine;
    float noiseLevel = 0.0f;

    // Unison
    int unisonVoices = 1;
    float unisonDetuneCents = 12.0f;
    float unisonSpread = 0.6f; // stereo width 0..1

    // Filter
    FilterType filterType = FilterType::LowPass;
    FilterSlope filterSlope = FilterSlope::Slope24;
    float filterCutoffHz = 2000.0f, filterResonance = 0.3f, filterDrive = 0.0f, filterKeyTrack = 0.3f;
    float filterEnvAmount = 0.5f; // bipolar -1..1

    // Envelopes
    ADSR::Params ampEnv, filterEnv;

    // LFOs
    LFOShape lfo1Shape = LFOShape::Sine, lfo2Shape = LFOShape::Triangle;
    float lfo1RateHz = 4.0f, lfo2RateHz = 0.5f;
    bool lfo1Synced = false, lfo2Synced = false;
    float lfo1BeatDiv = 0.25f, lfo2BeatDiv = 1.0f;
    float lfo1ToPitch = 0.0f, lfo1ToFilter = 0.0f, lfo1ToPWM = 0.0f, lfo1ToAmp = 0.0f;
    float lfo2ToPitch = 0.0f, lfo2ToFilter = 0.0f, lfo2ToPWM = 0.0f, lfo2ToAmp = 0.0f;

    // Voice / glide
    VoiceMode voiceMode = VoiceMode::Mono;
    GlideMode glideMode = GlideMode::LegatoOnly;
    float glideTimeMs = 60.0f;

    float masterGain = 0.8f;
    double bpm = 120.0;
};

class PulsarVoice : public juce::SynthesiserVoice
{
public:
    void prepare (double sr)
    {
        sampleRate = sr;
        for (auto& o : uni1) o.setSampleRate (sr);
        for (auto& o : uni2) o.setSampleRate (sr);
        sub.setSampleRate (sr);
        filter.setSampleRate (sr);
        ampEnv.setSampleRate (sr);
        filterEnv.setSampleRate (sr);
        lfo1.setSampleRate (sr);
        lfo2.setSampleRate (sr);
        glideSmoother.reset (sr, 0.02);
    }

    void setParamsPointer (const VoiceParams* p) { params = p; }

    bool canPlaySound (juce::SynthesiserSound* s) override { return dynamic_cast<PulsarSound*> (s) != nullptr; }

    void startNoteInternal (int midiNoteNumber, float velocity, bool doGlide)
    {
        currentVelocity = velocity;
        targetFreq = (float) juce::MidiMessage::getMidiNoteInHertz (midiNoteNumber);
        currentNote = midiNoteNumber;

        if (! doGlide)
        {
            glideSmoother.setCurrentAndTargetValue (targetFreq);
        }
        else
        {
            glideSmoother.reset (sampleRate, juce::jmax (0.001, (double) params->glideTimeMs / 1000.0));
            glideSmoother.setTargetValue (targetFreq);
        }

        ampEnv.setParams (params->ampEnv);
        filterEnv.setParams (params->filterEnv);
        ampEnv.noteOn();
        filterEnv.noteOn();

        for (auto& o : uni1) o.resetPhase (rng.nextFloat());
        for (auto& o : uni2) o.resetPhase (rng.nextFloat());
    }

    void startNote (int midiNoteNumber, float velocity, juce::SynthesiserSound*, int) override
    {
        bool doGlide = false;
        if (params->voiceMode == VoiceMode::Mono || params->voiceMode == VoiceMode::Legato)
        {
            bool legatoActive = ampEnv.isActive();
            if (params->glideMode == GlideMode::Always)
                doGlide = glideSmoother.getCurrentValue() > 0.0f;
            else // LegatoOnly
                doGlide = legatoActive;
        }
        startNoteInternal (midiNoteNumber, velocity, doGlide);
    }

    void stopNote (float, bool allowTailOff) override
    {
        ampEnv.noteOff();
        filterEnv.noteOff();
        if (! allowTailOff)
            clearCurrentNote();
    }

    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}

    void renderNextBlock (juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples) override
    {
        if (! ampEnv.isActive() && ! isKeyDown())
        {
            // still allow release tail to finish naturally
        }

        for (int i = 0; i < numSamples; ++i)
        {
            float freq = glideSmoother.getNextValue();

            float lfo1Val = lfo1.renderNextSample();
            float lfo2Val = lfo2.renderNextSample();
            float pitchModSemis = lfo1Val * params->lfo1ToPitch * 12.0f + lfo2Val * params->lfo2ToPitch * 12.0f;
            float pwmMod = juce::jlimit (0.02f, 0.98f, params->pwmAmount + lfo1Val * params->lfo1ToPWM * 0.4f + lfo2Val * params->lfo2ToPWM * 0.4f);

            float modFreq = freq * std::pow (2.0f, pitchModSemis / 12.0f);

            // --- Oscillator 1 + unison stack ---
            float osc1Out = 0.0f;
            int n1 = juce::jmax (1, params->unisonVoices);
            for (int v = 0; v < n1; ++v)
            {
                float detuneCents = n1 == 1 ? 0.0f : juce::jmap ((float) v, 0.0f, (float) (n1 - 1), -params->unisonDetuneCents, params->unisonDetuneCents);
                float f = modFreq * std::pow (2.0f, (detuneCents + params->osc1Fine) / 1200.0f) * std::pow (2.0f, params->osc1Coarse / 12.0f);
                uni1[(size_t) v].setShape (params->osc1Shape);
                uni1[(size_t) v].setFrequency (f);
                uni1[(size_t) v].setPulseWidth (pwmMod);
                osc1Out += uni1[(size_t) v].renderNextSample();
            }
            osc1Out = (osc1Out / (float) n1) * params->osc1Level;

            // --- Oscillator 2 + unison stack ---
            float osc2Out = 0.0f;
            int n2 = juce::jmax (1, params->unisonVoices);
            for (int v = 0; v < n2; ++v)
            {
                float detuneCents = n2 == 1 ? 0.0f : juce::jmap ((float) v, 0.0f, (float) (n2 - 1), -params->unisonDetuneCents, params->unisonDetuneCents);
                float f = modFreq * std::pow (2.0f, (detuneCents + params->osc2Fine) / 1200.0f) * std::pow (2.0f, params->osc2Coarse / 12.0f);
                uni2[(size_t) v].setShape (params->osc2Shape);
                uni2[(size_t) v].setFrequency (f);
                uni2[(size_t) v].setPulseWidth (pwmMod);
                osc2Out += uni2[(size_t) v].renderNextSample();
            }
            osc2Out = (osc2Out / (float) n2) * params->osc2Level;

            // --- Sub oscillator ---
            sub.setShape (params->subShape);
            sub.setFrequency (modFreq * std::pow (2.0f, params->subOctave));
            float subOut = sub.renderNextSample() * params->subLevel;

            // --- Noise ---
            float noiseOut = (rng.nextFloat() * 2.0f - 1.0f) * params->noiseLevel;

            float mixed = osc1Out + osc2Out + subOut + noiseOut;

            // --- Filter envelope + LFO -> cutoff ---
            float filterEnvVal = filterEnv.renderNextSample();
            float cutoffMod = params->filterEnvAmount * filterEnvVal * 8000.0f
                             + lfo1Val * params->lfo1ToFilter * 4000.0f
                             + lfo2Val * params->lfo2ToFilter * 4000.0f;
            float cutoff = juce::jlimit (20.0f, 19000.0f, params->filterCutoffHz + cutoffMod);

            filter.setType (params->filterType);
            filter.setSlope (params->filterSlope);
            filter.setDrive (params->filterDrive);
            filter.setKeyTrack (params->filterKeyTrack);
            filter.updateCoefficients (cutoff, params->filterResonance, modFreq);
            float filtered = filter.processSample (mixed);

            // --- Amp envelope + LFO -> amp ---
            float ampEnvVal = ampEnv.renderNextSample();
            float ampMod = 1.0f + lfo1Val * params->lfo1ToAmp * 0.5f + lfo2Val * params->lfo2ToAmp * 0.5f;
            float voiceOut = filtered * ampEnvVal * ampMod * currentVelocity * params->masterGain;

            for (int ch = outputBuffer.getNumChannels(); --ch >= 0;)
                outputBuffer.addSample (ch, startSample + i, voiceOut);

            if (! ampEnv.isActive())
            {
                clearCurrentNote();
                break;
            }
        }
    }

    bool isVoiceActive() const { return ampEnv.isActive(); }
    int getCurrentlyPlayingNoteNumber() const { return currentNote; }

private:
    double sampleRate = 44100.0;
    const VoiceParams* params = nullptr;

    std::array<BlepOscillator, kMaxUnison> uni1, uni2;
    BlepOscillator sub;
    juce::Random rng;

    MultiModeFilter filter;
    ADSR ampEnv, filterEnv;
    LFO lfo1, lfo2;

    juce::LinearSmoothedValue<float> glideSmoother { 220.0f };
    float targetFreq = 220.0f, currentVelocity = 1.0f;
    int currentNote = -1;
};
}
