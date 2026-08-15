#include "OLSLookAndFeel.h"

void OLSLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                       float sliderPosProportional, float rotaryStartAngle,
                                       float rotaryEndAngle, juce::Slider& slider)
{
    // Bakgrunnsboks
    g.setColour(juce::Colour::fromRGB(22, 25, 30));
    g.fillRoundedRectangle((float)x, (float)y, (float)width, (float)height, 8.0f);
    g.setColour(juce::Colour::fromRGB(45, 52, 65));
    g.drawRoundedRectangle((float)x, (float)y, (float)width, (float)height, 8.0f, 1.0f);

    // Knotten skalerer direkte med tilgjengelig plass
    auto diameter = juce::jmin(width - 16, height - 16);
    if (diameter < 15) return;

    // Senterlinjen for buen (midt mellom indre og ytre kant)
    const float lineThickness = juce::jlimit(6.0f, 18.0f, (float)diameter * 0.12f);
    auto radius = ((float)diameter - lineThickness) / 2.0f;
    
    auto centreX = (float)x + (float)width * 0.5f;
    auto centreY = (float)y + (float)height * 0.5f;

    auto currentAngle = rotaryStartAngle + (sliderPosProportional * (rotaryEndAngle - rotaryStartAngle));

    // 1. Passiv mørk bue
    juce::Path backgroundArc;
    backgroundArc.addCentredArc(centreX, centreY, radius, radius,
                                0.0f, rotaryStartAngle, rotaryEndAngle, true);

    g.setColour(juce::Colour::fromRGB(35, 40, 50));
    g.strokePath(backgroundArc, juce::PathStrokeType(lineThickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // 2. Aktiv blå bue
    if (sliderPosProportional > 0.001f)
    {
        juce::Path valueArc;
        valueArc.addCentredArc(centreX, centreY, radius, radius,
                               0.0f, rotaryStartAngle, currentAngle, true);

        g.setColour(juce::Colour::fromRGB(0, 162, 255));
        g.strokePath(valueArc, juce::PathStrokeType(lineThickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // 3. Prikk plasseres NØYAKTIG i senter av den blå buen
    auto thumbRadius = lineThickness * 0.75f;
    float pointX = centreX + radius * std::sin(currentAngle);
    float pointY = centreY - radius * std::cos(currentAngle);

    g.setColour(juce::Colours::white);
    g.fillEllipse(pointX - thumbRadius, pointY - thumbRadius, thumbRadius * 2.0f, thumbRadius * 2.0f);
}