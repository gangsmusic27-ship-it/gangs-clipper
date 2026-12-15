#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "SoftClipCurve.h"

GangsClipperAudioProcessor::GangsClipperAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "GANGS_CLIPPER_STATE", createParameterLayout()),
      thresholdParameter (parameters.getRawParameterValue (thresholdId)),
      postGainParameter (parameters.getRawParameterValue (postGainId)),
      mixParameter (parameters.getRawParameterValue (mixId)),
      oversamplingParameter (parameters.getRawParameterValue (oversamplingId))
{
}

juce::AudioProcessorValueTreeState::ParameterLayout GangsClipperAudioProcessor::createParameterLayout()
{
    const auto decibelText = juce::AudioParameterFloatAttributes()
        .withLabel ("dB")
        .withStringFromValueFunction ([] (float value, int) { return juce::String (value, 1); });
    const auto thresholdText = decibelText.withStringFromValueFunction (
        [] (float value, int) { return juce::String (value, 2); });
    const auto percentText = juce::AudioParameterFloatAttributes()
        .withLabel ("%")
        .withStringFromValueFunction ([] (float value, int) { return juce::String (value, 0); });

    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { thresholdId, 1 }, "Threshold",
        juce::NormalisableRange<float> { -20.0f, 0.0f, 0.01f }, gangs::defaultThresholdDb, thresholdText));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { postGainId, 1 }, "Post Gain",
        juce::NormalisableRange<float> { -12.0f, 12.0f, 0.1f }, 0.0f, decibelText));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { mixId, 1 }, "Mix",
        juce::NormalisableRange<float> { 0.0f, 100.0f, 1.0f }, 100.0f, percentText));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { oversamplingId, 1 }, "Oversampling 4x", false));
    return layout;
}

bool GangsClipperAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    return (output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo())
           && layouts.getMainInputChannelSet() == output;
}

void GangsClipperAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const auto channels = getTotalNumInputChannels();
    maximumBlockSize = juce::jmax (1, samplesPerBlock);

    // Two 2x FIR stages, with integer host latency and matched filtering for L/R.
    oversampling = std::make_unique<juce::dsp::Oversampling<float>> (
        static_cast<size_t> (channels), 2,
        juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
    oversampling->initProcessing (static_cast<size_t> (maximumBlockSize));

    const auto latency = juce::roundToInt (oversampling->getLatencyInSamples());
    alignedPaths.setMaximumDelayInSamples (latency);
    alignedPaths.prepare ({ sampleRate, static_cast<juce::uint32> (maximumBlockSize),
                            static_cast<juce::uint32> (2 * channels) });
    alignedPaths.setDelay (static_cast<float> (latency));
    setLatencySamples (latency);

    oversampledCorrection.setSize (channels, maximumBlockSize);
    thresholdValues.resize (static_cast<size_t> (maximumBlockSize) + 1);

    lastThresholdDb = thresholdParameter->load (std::memory_order_relaxed);
    lastPostGainDb = postGainParameter->load (std::memory_order_relaxed);
    threshold.reset (sampleRate, 0.010);
    postGain.reset (sampleRate, 0.010);
    mix.reset (sampleRate, 0.010);
    oversamplingBlend.reset (sampleRate, 0.020);
    bypassBlend.reset (sampleRate, 0.010);
    threshold.setCurrentAndTargetValue (gangs::thresholdFromDb (lastThresholdDb));
    postGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (lastPostGainDb));
    mix.setCurrentAndTargetValue (mixParameter->load (std::memory_order_relaxed) * 0.01f);
    oversamplingBlend.setCurrentAndTargetValue (oversamplingParameter->load (std::memory_order_relaxed));
    bypassBlend.setCurrentAndTargetValue (1.0f);
    reset();
    visualiserSampleRate.store (sampleRate, std::memory_order_release);
}

void GangsClipperAudioProcessor::releaseResources()
{
    visualiserSampleRate.store (0.0, std::memory_order_release);
    reset();
}

void GangsClipperAudioProcessor::reset()
{
    firstBlock = true;
    if (oversampling != nullptr)
        oversampling->reset();

    alignedPaths.reset();
}

void GangsClipperAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    process (buffer, false);
}

void GangsClipperAudioProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    process (buffer, true);
}

void GangsClipperAudioProcessor::process (juce::AudioBuffer<float>& buffer, bool bypassed)
{
    juce::ScopedNoDenormals noDenormals;
    const auto buses = getTotalNumInputChannels();

    for (auto channel = buses; channel < getTotalNumOutputChannels(); ++channel)
        buffer.clear (channel, 0, buffer.getNumSamples());

    if (oversampling == nullptr || buffer.getNumSamples() == 0)
        return;

    const auto thresholdDb = thresholdParameter->load (std::memory_order_relaxed);
    const auto postGainDb = postGainParameter->load (std::memory_order_relaxed);
    if (thresholdDb != lastThresholdDb)
    {
        lastThresholdDb = thresholdDb;
        threshold.setTargetValue (gangs::thresholdFromDb (thresholdDb));
    }
    if (postGainDb != lastPostGainDb)
    {
        lastPostGainDb = postGainDb;
        postGain.setTargetValue (juce::Decibels::decibelsToGain (postGainDb));
    }
    mix.setTargetValue (mixParameter->load (std::memory_order_relaxed) * 0.01f);
    oversamplingBlend.setTargetValue (oversamplingParameter->load (std::memory_order_relaxed));
    const auto bypassAmount = bypassed ? 0.0f : 1.0f;
    if (firstBlock)
    {
        bypassBlend.setCurrentAndTargetValue (bypassAmount);
        firstBlock = false;
    }
    else
    {
        bypassBlend.setTargetValue (bypassAmount);
    }

    auto block = juce::dsp::AudioBlock<float> (buffer).getSubsetChannelBlock (0, static_cast<size_t> (buses));
    const auto chunkSize = static_cast<size_t> (maximumBlockSize);
    for (size_t offset = 0; offset < block.getNumSamples(); offset += chunkSize)
        processChunk (block.getSubBlock (offset, juce::jmin (chunkSize, block.getNumSamples() - offset)));

    if (visualiserActive.load (std::memory_order_acquire))
        pushVisualiserAudio (buffer);
}

void GangsClipperAudioProcessor::setVisualiserActive (bool active) noexcept
{
    if (active)
        visualiserFifo.finishedRead (visualiserFifo.getNumReady());

    visualiserActive.store (active, std::memory_order_release);
}

double GangsClipperAudioProcessor::getVisualiserSampleRate() const noexcept
{
    return visualiserSampleRate.load (std::memory_order_acquire);
}

int GangsClipperAudioProcessor::readVisualiserSamples (float* left, float* right, int capacity) noexcept
{
    const auto reader = visualiserFifo.read (visualiserFifo.getNumReady());
    const auto available = reader.blockSize1 + reader.blockSize2;
    const auto copyCount = juce::jlimit (0, available, capacity);
    const auto skip = available - copyCount;
    const auto skipFirst = juce::jmin (skip, reader.blockSize1);
    const auto firstCount = reader.blockSize1 - skipFirst;
    const auto secondCount = copyCount - firstCount;
    const auto copy = [this, left, right] (int start, int target, int size)
    {
        if (size > 0)
        {
            juce::FloatVectorOperations::copy (left + target, visualiserLeft.data() + start, size);
            juce::FloatVectorOperations::copy (right + target, visualiserRight.data() + start, size);
        }
    };

    copy (reader.startIndex1 + skipFirst, 0, firstCount);
    copy (reader.startIndex2 + skip - skipFirst, firstCount, secondCount);
    return copyCount;
}

void GangsClipperAudioProcessor::pushVisualiserAudio (const juce::AudioBuffer<float>& buffer) noexcept
{
    if (buffer.getNumChannels() == 0)
        return;

    const auto samples = buffer.getNumSamples();
    const auto writer = visualiserFifo.write (samples);
    const auto newestStart = samples - writer.blockSize1 - writer.blockSize2;
    const auto* left = buffer.getReadPointer (0);
    const auto* right = buffer.getNumChannels() > 1 ? buffer.getReadPointer (1) : left;
    const auto copy = [this, left, right] (int source, int start, int size)
    {
        if (size > 0)
        {
            juce::FloatVectorOperations::copy (visualiserLeft.data() + start, left + source, size);
            juce::FloatVectorOperations::copy (visualiserRight.data() + start, right + source, size);
        }
    };

    copy (newestStart, writer.startIndex1, writer.blockSize1);
    copy (newestStart + writer.blockSize1, writer.startIndex2, writer.blockSize2);
}

void GangsClipperAudioProcessor::processChunk (juce::dsp::AudioBlock<float> block)
{
    const auto samples = block.getNumSamples();
    const auto channels = block.getNumChannels();
    thresholdValues[0] = threshold.getCurrentValue();
    for (size_t sample = 0; sample < samples; ++sample)
        thresholdValues[sample + 1] = threshold.getNextValue();

    // Filter only the nonlinear correction so the dry path stays transparent.
    // Both modes keep their filter and delay history warm during a mode change.
    auto highRate = oversampling->processSamplesUp (block);
    for (size_t channel = 0; channel < channels; ++channel)
    {
        auto* data = highRate.getChannelPointer (channel);
        for (size_t sample = 0; sample < samples; ++sample)
        {
            const auto start = thresholdValues[sample];
            const auto step = (thresholdValues[sample + 1] - start) / static_cast<float> (oversamplingFactor);
            for (int phase = 0; phase < oversamplingFactor; ++phase)
            {
                auto& input = data[sample * oversamplingFactor + static_cast<size_t> (phase)];
                input = gangs::softClip (input, start + step * static_cast<float> (phase)) - input;
            }
        }
    }

    auto correction = juce::dsp::AudioBlock<float> (oversampledCorrection).getSubBlock (0, samples);
    oversampling->processSamplesDown (correction);

    for (size_t sample = 0; sample < samples; ++sample)
    {
        const auto mode = oversamplingBlend.getNextValue();
        const auto gain = postGain.getNextValue();
        const auto wetAmount = mix.getNextValue() * bypassBlend.getNextValue();
        for (size_t channel = 0; channel < channels; ++channel)
        {
            auto* data = block.getChannelPointer (channel);
            const auto input = data[sample];
            const auto dryChannel = static_cast<int> (channel);
            const auto wetChannel = static_cast<int> (channel + channels);
            alignedPaths.pushSample (dryChannel, input);
            alignedPaths.pushSample (wetChannel, gangs::softClip (input, thresholdValues[sample]));

            const auto dry = alignedPaths.popSample (dryChannel);
            const auto baseWet = alignedPaths.popSample (wetChannel);
            const auto oversampledWet = dry + correction.getChannelPointer (channel)[sample];
            const auto wet = std::lerp (baseWet, oversampledWet, mode) * gain;
            data[sample] = std::lerp (dry, wet, wetAmount);
        }
    }
}

double GangsClipperAudioProcessor::getTailLengthSeconds() const
{
    const auto sampleRate = getSampleRate();
    return sampleRate > 0.0 ? 2.0 * getLatencySamples() / sampleRate : 0.0;
}

juce::AudioProcessorEditor* GangsClipperAudioProcessor::createEditor()
{
    return new GangsClipperAudioProcessorEditor (*this);
}

void GangsClipperAudioProcessor::getStateInformation (juce::MemoryBlock& destination)
{
    if (auto xml = parameters.copyState().createXml())
        copyXmlToBinary (*xml, destination);
}

void GangsClipperAudioProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size); xml != nullptr && xml->hasTagName (parameters.state.getType()))
        parameters.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new GangsClipperAudioProcessor();
}
