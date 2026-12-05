#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class MiniVitalAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit MiniVitalAudioProcessorEditor(MiniVitalAudioProcessor&);
    ~MiniVitalAudioProcessorEditor() override = default;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    MiniVitalAudioProcessor& processor;
    juce::ComboBox presetBox, wave1Box, wave2Box;
    juce::Label logo, subtitle, presetLabel;
    juce::Slider mix, detune, sub, cutoff, resonance, attack, decay, sustain, release, drive, chorus, delay, reverb, master;
    juce::Label mixL, detuneL, subL, cutoffL, resonanceL, attackL, decayL, sustainL, releaseL, driveL, chorusL, delayL, reverbL, masterL;
    std::vector<std::unique_ptr<SliderAttachment>> sliderAttachments;
    std::unique_ptr<ComboAttachment> wave1Attachment, wave2Attachment;
    void setupSlider(juce::Slider&, juce::Label&, const juce::String&, const juce::String&);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MiniVitalAudioProcessorEditor)
};
