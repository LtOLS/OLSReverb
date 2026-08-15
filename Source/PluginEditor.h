#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class OLSReverbLookAndFeel : public juce::LookAndFeel_V4
{
public:
    OLSReverbLookAndFeel() {}

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override;

    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float minSliderPos, float maxSliderPos,
                          const juce::Slider::SliderStyle style, juce::Slider& slider) override;
};

class OLSReverbAudioProcessorEditor  : public juce::AudioProcessorEditor,
                                       private juce::Timer
{
public:
    OLSReverbAudioProcessorEditor (OLSReverbAudioProcessor&);
    ~OLSReverbAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    OLSReverbAudioProcessor& audioProcessor;

    OLSReverbLookAndFeel customLookAndFeel;

    juce::ComboBox presetComboBox;

    // Slidere og knapper
    juce::Slider sizeSlider, dampSlider, widthSlider, mixSlider;
    juce::Slider predelaySlider, lowcutSlider, highcutSlider, gainSlider;
    juce::Slider duckingSlider, modDepthSlider, modRateSlider;
    juce::ToggleButton freezeButton;

    // APVTS Attachments
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> sizeAttach, dampAttach, widthAttach, mixAttach;
    std::unique_ptr<SliderAttachment> predelayAttach, lowcutAttach, highcutAttach, gainAttach;
    std::unique_ptr<SliderAttachment> duckingAttach, modDepthAttach, modRateAttach;
    std::unique_ptr<ButtonAttachment> freezeAttach;

    float smoothedRmsL = 0.0f;
    float smoothedRmsR = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OLSReverbAudioProcessorEditor)
};