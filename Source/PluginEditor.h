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
    class Panel;
    std::unique_ptr<Panel> panel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GangsClipperAudioProcessorEditor)
};
