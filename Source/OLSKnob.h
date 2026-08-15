#pragma once
#include <JuceHeader.h>

class OLSKnob : public juce::Component
{
public:
    using APVTS = juce::AudioProcessorValueTreeState;
    using SliderAttachment = APVTS::SliderAttachment;

    OLSKnob(const juce::String& labelText,
            APVTS& state,
            const juce::String& paramID);

    void resized() override;
    void paint(juce::Graphics& g) override;

private:
    juce::Label label;
    juce::Slider slider;
    std::unique_ptr<SliderAttachment> attach;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OLSKnob)
};