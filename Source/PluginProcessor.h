#pragma once
#include <JuceHeader.h>
#include <array>
#include <set>
#include <vector>
#include "SynthEngine.h"
#include "FxChain.h"
#include "GeneratedParams.h"
#include "GeneratedPresets.h"
#include "UserPresets.h"

class GushAudioProcessor : public juce::AudioProcessor
{
public:
    GushAudioProcessor();
    ~GushAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "GUSH"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return (int) allPresets.size(); }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    juce::AudioProcessorValueTreeState::ParameterLayout makeLayout() { return gushgen::createParameterLayout(); }
    void applyPreset (int index);
    void fillSnapshot();

    std::array<std::atomic<float>*, gushgen::kNumParams> rawParams {};
    std::array<float, gushgen::kNumParams> rawValues {};
    gush::ParamSnapshot snapshot;

    gush::SynthEngine engine;
    gush::FxChain fx;
    gush::SimpleCompressor masterComp;

    // Factory bank first, then any drop-in user banks found at startup
    // (see UserPresets.h). Program indices follow this merged list.
    std::vector<gushuser::RuntimePreset> allPresets;

    int currentProgram = gushgen::kInitialPreset;
    double currentSampleRate = 48000.0; // set in prepareToPlay; getSampleRate() is host-managed

    // arpeggiator state (prototype: 8th notes at arp_rate BPM, gate 85%)
    std::set<int> arpHeld;
    std::vector<std::pair<uint64_t, int>> arpPending; // voice id, samples until release
    double arpStepTimer = 0.0;
    int arpIdx = 0;
    juce::Random arpRng { 777 };
    void runArp (int numSamples);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GushAudioProcessor)
};
