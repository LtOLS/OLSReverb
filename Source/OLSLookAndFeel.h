#ifndef OLS_LOOK_AND_FEEL_H_INCLUDED
#define OLS_LOOK_AND_FEEL_H_INCLUDED

#include <JuceHeader.h>

class OLSLookAndFeel : public juce::LookAndFeel_V4
{
public:
    OLSLookAndFeel() = default;
    ~OLSLookAndFeel() override = default;

    static juce::Colour textColour() { return juce::Colours::whitesmoke; }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider& slider) override;
};

#endif // OLS_LOOK_AND_FEEL_H_INCLUDED