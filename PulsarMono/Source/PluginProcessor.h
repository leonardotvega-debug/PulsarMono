#pragma once
#include <JuceHeader.h>
#include "DSP/VoiceEngine.h"
#include "DSP/EffectsChain.h"
#include "Presets/FactoryPresets.h"

namespace pulsar
{
class PulsarMonoProcessor : public juce::AudioProcessor
{
public:
    PulsarMonoProcessor();
    ~PulsarMonoProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Pulsar Mono"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return (int) getFactoryPresets().size(); }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override { return getFactoryPresets()[(size_t) index].name; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

    // Called by the editor's KLAXON button
    void fireKlaxon() { engine.triggerKlaxon(); }

    // Called by the editor to feed the live UI displays
    const VoiceParams& getVoiceParamsForDisplay() const { return engine.params; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void updateEngineParamsFromAPVTS();
    void applyPreset (const PresetData&);

    VoiceEngine engine;
    EffectsChain fx;
    int currentProgram = 0;

    juce::AudioParameterFloat* pGlideMs = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PulsarMonoProcessor)
};
}
