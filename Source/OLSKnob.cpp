#include "OLSKnob.h"
#include "OLSLookAndFeel.h"

OLSKnob::OLSKnob(const juce::String& labelText,
    APVTS& state,
    const juce::String& paramID)
{
    label.setText(labelText, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setColour(juce::Label::textColourId, OLSLookAndFeel::textColour());
    label.setFont(juce::Font(13.0f, juce::Font::bold));

    addAndMakeVisible(label);

    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider.setLookAndFeel(&getLookAndFeel());
    addAndMakeVisible(slider);

    attach = std::make_unique<SliderAttachment>(state, paramID, slider);
}

void OLSKnob::resized()
{
    auto r = getLocalBounds();
    auto labelH = 18;

    label.setBounds(r.removeFromTop(labelH));

    slider.setBounds(r.reduced(4));
}

void OLSKnob::paint(juce::Graphics& g)
{
    // Background hint (optional)
    g.setColour(juce::Colours::black.withAlpha(0.15f));
    g.fillRoundedRectangle(getLocalBounds().toFloat(), 6.0f);
}
