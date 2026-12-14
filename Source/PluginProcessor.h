#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

#include <atomic>
#include <memory>
#include <vector>

class GangsClipperAudioProcessor final : public juce::AudioProcessor
{
public:
    inline static constexpr auto thresholdId = "threshold";
    inline static constexpr auto postGainId = "postGain";
    inline static constexpr auto mixId = "mix";
    inline static constexpr auto oversamplingId = "oversampling";

    GangsClipperAudioProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void reset() override;

    using AudioProcessor::processBlock;
    using AudioProcessor::processBlockBypassed;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override;

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void process (juce::AudioBuffer<float>&, bool bypassed);
    void processChunk (juce::dsp::AudioBlock<float> block);

    std::atomic<float>* const thresholdParameter;
    std::atomic<float>* const postGainParameter;
    std::atomic<float>* const mixParameter;
    std::atomic<float>* const oversamplingParameter;

    static constexpr int oversamplingFactor = 4;
    int maximumBlockSize = 0;
    bool firstBlock = true;
    float lastThresholdDb = 0.0f;
    float lastPostGainDb = 0.0f;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> alignedPaths;
    juce::AudioBuffer<float> oversampledCorrection;
    std::vector<float> thresholdValues;
    juce::SmoothedValue<float> threshold;
    juce::SmoothedValue<float> postGain;
    juce::SmoothedValue<float> mix;
    juce::SmoothedValue<float> oversamplingBlend;
    juce::SmoothedValue<float> bypassBlend;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GangsClipperAudioProcessor)
};
