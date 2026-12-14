#pragma once

#include "PluginProcessor.h"

class GangsClipperAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit GangsClipperAudioProcessorEditor (GangsClipperAudioProcessor&);
    ~GangsClipperAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    class ControlLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        ControlLookAndFeel();
        void drawRotarySlider (juce::Graphics&, int, int, int, int,
                               float, float, float, juce::Slider&) override;
        void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    };

    class TransferDisplay final : public juce::Component, private juce::Timer
    {
    public:
        explicit TransferDisplay (juce::AudioProcessorValueTreeState&);
        void paint (juce::Graphics&) override;

    private:
        void timerCallback() override;

        std::atomic<float>* const threshold;
        std::atomic<float>* const post;
        std::atomic<float>* const mix;
        float shownThreshold = 0.0f;
        float shownPost = 0.0f;
        float shownMix = 0.0f;
    };

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    ControlLookAndFeel controlStyle;
    TransferDisplay transferDisplay;
    juce::Slider thresholdKnob;
    juce::Slider postKnob;
    juce::Slider mixKnob;
    juce::Label thresholdLabel;
    juce::Label postLabel;
    juce::Label mixLabel;
    juce::ToggleButton oversamplingButton { "Oversampling 4x" };
    std::unique_ptr<SliderAttachment> thresholdAttachment;
    std::unique_ptr<SliderAttachment> postAttachment;
    std::unique_ptr<SliderAttachment> mixAttachment;
    std::unique_ptr<ButtonAttachment> oversamplingAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GangsClipperAudioProcessorEditor)
};
