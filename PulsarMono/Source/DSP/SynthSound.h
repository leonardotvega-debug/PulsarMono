#pragma once
#include <JuceHeader.h>

namespace pulsar
{
struct PulsarSound : public juce::SynthesiserSound
{
    bool appliesToNote (int) override { return true; }
    bool appliesToChannel (int) override { return true; }
};
}
