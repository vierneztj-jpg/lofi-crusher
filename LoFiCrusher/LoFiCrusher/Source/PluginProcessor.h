#pragma once

#include <array>
#include <juce_audio_processors/juce_audio_processors.h>

class LoFiCrusherAudioProcessor : public juce::AudioProcessor
{
public:
    LoFiCrusherAudioProcessor();
    ~LoFiCrusherAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "LoFi Crusher"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // Estado de cada canal para el "sample & hold" (reduccion de sample rate)
    struct ChannelState
    {
        float held = 0.0f;
        float counter = 0.0f;
        float period = 1.0f;
        juce::Random rng;
    };

    std::array<ChannelState, 2> channels;

    std::atomic<float>* bitsParam   = nullptr;
    std::atomic<float>* rateParam   = nullptr;
    std::atomic<float>* jitterParam = nullptr;
    std::atomic<float>* driveParam  = nullptr;
    std::atomic<float>* mixParam    = nullptr;
    std::atomic<float>* outputParam = nullptr;

    juce::SmoothedValue<float> driveSmoothed;
    juce::SmoothedValue<float> mixSmoothed;
    juce::SmoothedValue<float> outputSmoothed;

    double currentSampleRate = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LoFiCrusherAudioProcessor)
};
