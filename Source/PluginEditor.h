#pragma once
#include "PluginProcessor.h"

class MiniSynthEditor : public juce::AudioProcessorEditor,
                        private juce::Timer
{
public:
    MiniSynthEditor(MiniSynthProcessor&);
    ~MiniSynthEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override { repaint(); }

private:
    MiniSynthProcessor& processor;

    juce::TextButton waveButtons[4];
    juce::Slider volumeSlider, attackSlider, releaseSlider;
    juce::Label volumeLabel, attackLabel, releaseLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> volumeAtt, attackAtt, releaseAtt;

    void selectWave(int index);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MiniSynthEditor)
};
