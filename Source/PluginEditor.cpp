#include "PluginProcessor.h"
#include "PluginEditor.h"

// ==========================================================
// Custom LookAndFeel (Elegante 3D-Knotter med Senter-glød)
// ==========================================================
void OLSReverbLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPosProportional, float rotaryStartAngle,
                                           float rotaryEndAngle, juce::Slider& slider)
{
    int topContentSpace = 55;
    int sliderAreaY = y + topContentSpace;
    int sliderAreaH = height - topContentSpace;

    auto radius = (float)juce::jmin(width, sliderAreaH) / 2.0f - 8.0f;
    if (radius < 4.0f) return;

    auto centreX = (float)x + (float)width  * 0.5f;
    auto centreY = (float)sliderAreaY + (float)sliderAreaH * 0.5f;

    auto angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // 1. Mørk spor-bue
    juce::Path backgroundArc;
    backgroundArc.addCentredArc(centreX, centreY, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(juce::Colour(0xff1e2430));
    g.strokePath(backgroundArc, juce::PathStrokeType(6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (slider.isEnabled())
    {
        // 2. Aktiv Neonbue
        juce::Path valueArc;
        valueArc.addCentredArc(centreX, centreY, radius, radius, 0.0f, rotaryStartAngle, angle, true);

        g.setColour(juce::Colour(0x2500bfff));
        g.strokePath(valueArc, juce::PathStrokeType(15.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        g.setColour(juce::Colour(0x6000e5ff));
        g.strokePath(valueArc, juce::PathStrokeType(9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        g.setColour(juce::Colour(0xff00bfff));
        g.strokePath(valueArc, juce::PathStrokeType(5.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // 3. Metallskive med Senter-glød
    float innerRadius = radius - 8.0f;
    if (innerRadius > 4.0f)
    {
        juce::Graphics::ScopedSaveState state(g);

        juce::ColourGradient grad(juce::Colour(0xff2b3242), centreX - innerRadius, centreY - innerRadius,
                                  juce::Colour(0xff12151d), centreX + innerRadius, centreY + innerRadius, true);
        g.setGradientFill(grad);
        g.fillEllipse(centreX - innerRadius, centreY - innerRadius, innerRadius * 2.0f, innerRadius * 2.0f);

        if (slider.isEnabled())
        {
            float glowAlpha = 0.1f + (sliderPosProportional * 0.35f);
            juce::ColourGradient coreGlow(juce::Colour::fromFloatRGBA(0.0f, 0.75f, 1.0f, glowAlpha), centreX, centreY,
                                          juce::Colours::transparentBlack, centreX, centreY - innerRadius, true);
            g.setGradientFill(coreGlow);
            g.fillEllipse(centreX - innerRadius, centreY - innerRadius, innerRadius * 2.0f, innerRadius * 2.0f);
        }

        g.setColour(juce::Colour(0xff3a465c));
        g.drawEllipse(centreX - innerRadius, centreY - innerRadius, innerRadius * 2.0f, innerRadius * 2.0f, 1.2f);

        g.addTransform(juce::AffineTransform::rotation(angle, centreX, centreY));
        g.setColour(juce::Colour(0x28ffffff));

        for (int i = 0; i < 12; ++i)
        {
            float lineAngle = (float)i * (juce::MathConstants<float>::twoPi / 12.0f);
            float x1 = centreX + (innerRadius * 0.40f) * std::sin(lineAngle);
            float y1 = centreY - (innerRadius * 0.40f) * std::cos(lineAngle);
            float x2 = centreX + (innerRadius * 0.85f) * std::sin(lineAngle);
            float y2 = centreY - (innerRadius * 0.85f) * std::cos(lineAngle);
            g.drawLine(x1, y1, x2, y2, 1.0f);
        }
    }

    // 4. Hvit Indikator-prikk
    auto thumbRadius = 4.0f;
    auto thumbX = centreX + radius * std::sin(angle);
    auto thumbY = centreY - radius * std::cos(angle);
    g.setColour(juce::Colours::white);
    g.fillEllipse(thumbX - thumbRadius, thumbY - thumbRadius, thumbRadius * 2.0f, thumbRadius * 2.0f);
}

void OLSReverbLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                                            float sliderPos, float minSliderPos, float maxSliderPos,
                                            const juce::Slider::SliderStyle style, juce::Slider& slider)
{
    juce::ignoreUnused(minSliderPos, maxSliderPos, style, slider);

    auto trackWidth = 5.0f;
    auto trackX = (float)x + ((float)width - trackWidth) * 0.5f;

    g.setColour(juce::Colour(0xff222834));
    g.fillRoundedRectangle(trackX, (float)y, trackWidth, (float)height, 2.5f);

    float fillH = ((float)y + (float)height) - sliderPos;
    if (fillH > 0.0f)
    {
        g.setColour(juce::Colour(0x3500bfff));
        g.fillRoundedRectangle(trackX - 3.0f, sliderPos, trackWidth + 6.0f, fillH, 3.0f);

        g.setColour(juce::Colour(0xff00bfff));
        g.fillRoundedRectangle(trackX, sliderPos, trackWidth, fillH, 2.5f);
    }

    g.setColour(juce::Colours::white);
    g.fillEllipse((float)x + ((float)width - 12.0f) * 0.5f, sliderPos - 6.0f, 12.0f, 12.0f);
}

// ==========================================================
// Editor Implementation
// ==========================================================
OLSReverbAudioProcessorEditor::OLSReverbAudioProcessorEditor (OLSReverbAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (audioProcessor.lastEditorWidth, audioProcessor.lastEditorHeight);

    setResizable(true, true);
    setResizeLimits(800, 480, 1920, 1200);

    // Preset ComboBox
    addAndMakeVisible(presetComboBox);
    for (int i = 0; i < audioProcessor.getNumPresets(); ++i)
        presetComboBox.addItem(audioProcessor.getPresetName(i), i + 1);

    presetComboBox.setSelectedId(1, juce::dontSendNotification);
    presetComboBox.onChange = [this]() {
        audioProcessor.setPreset(presetComboBox.getSelectedId() - 1);
    };

    // Konfigurer Rotasjons-slidere
    auto setupSlider = [this](juce::Slider& slider) {
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        slider.setLookAndFeel(&customLookAndFeel);
        addAndMakeVisible(slider);
    };

    setupSlider(sizeSlider);
    setupSlider(dampSlider);
    setupSlider(widthSlider);
    setupSlider(mixSlider);
    setupSlider(predelaySlider);
    setupSlider(lowcutSlider);
    setupSlider(highcutSlider);
    setupSlider(duckingSlider);
    setupSlider(modDepthSlider);
    setupSlider(modRateSlider);

    // Gain Slider
    gainSlider.setSliderStyle(juce::Slider::LinearVertical);
    gainSlider.setTextBoxStyle(juce::Slider::TextBoxAbove, false, 65, 20);
    gainSlider.setLookAndFeel(&customLookAndFeel);
    addAndMakeVisible(gainSlider);

    // Freeze
    freezeButton.setButtonText("Freeze");
    addAndMakeVisible(freezeButton);

    // Attachments
    sizeAttach        = std::make_unique<SliderAttachment>(audioProcessor.apvts, "size", sizeSlider);
    dampAttach        = std::make_unique<SliderAttachment>(audioProcessor.apvts, "damp", dampSlider);
    widthAttach       = std::make_unique<SliderAttachment>(audioProcessor.apvts, "width", widthSlider);
    mixAttach         = std::make_unique<SliderAttachment>(audioProcessor.apvts, "mix", mixSlider);
    predelayAttach    = std::make_unique<SliderAttachment>(audioProcessor.apvts, "predelay", predelaySlider);
    lowcutAttach      = std::make_unique<SliderAttachment>(audioProcessor.apvts, "lowcut", lowcutSlider);
    highcutAttach     = std::make_unique<SliderAttachment>(audioProcessor.apvts, "highcut", highcutSlider);
    gainAttach        = std::make_unique<SliderAttachment>(audioProcessor.apvts, "gain", gainSlider);
    duckingAttach     = std::make_unique<SliderAttachment>(audioProcessor.apvts, "ducking", duckingSlider);
    modDepthAttach    = std::make_unique<SliderAttachment>(audioProcessor.apvts, "modDepth", modDepthSlider);
    modRateAttach     = std::make_unique<SliderAttachment>(audioProcessor.apvts, "modRate", modRateSlider);
    freezeAttach      = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "freeze", freezeButton);

    startTimerHz(60);
}

OLSReverbAudioProcessorEditor::~OLSReverbAudioProcessorEditor()
{
    stopTimer();
    sizeSlider.setLookAndFeel(nullptr);
    dampSlider.setLookAndFeel(nullptr);
    widthSlider.setLookAndFeel(nullptr);
    mixSlider.setLookAndFeel(nullptr);
    predelaySlider.setLookAndFeel(nullptr);
    lowcutSlider.setLookAndFeel(nullptr);
    highcutSlider.setLookAndFeel(nullptr);
    duckingSlider.setLookAndFeel(nullptr);
    modDepthSlider.setLookAndFeel(nullptr);
    modRateSlider.setLookAndFeel(nullptr);
    gainSlider.setLookAndFeel(nullptr);
}

void OLSReverbAudioProcessorEditor::timerCallback()
{
    float rawL = audioProcessor.postRmsL.load();
    float rawR = audioProcessor.postRmsR.load();

    smoothedRmsL = smoothedRmsL * 0.75f + rawL * 0.25f;
    smoothedRmsR = smoothedRmsR * 0.75f + rawR * 0.25f;

    repaint();
}

void OLSReverbAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour(0xff0c0f14));

    // Mørke bakgrunnsbrikker / kort
    auto drawCard = [&g](juce::Rectangle<int> bounds) {
        auto b = bounds.toFloat();
        g.setColour(juce::Colour(0xff121620));
        g.fillRoundedRectangle(b, 8.0f);
        g.setColour(juce::Colour(0xff1e2532));
        g.drawRoundedRectangle(b, 8.0f, 1.2f);
    };

    drawCard(sizeSlider.getBounds());
    drawCard(dampSlider.getBounds());
    drawCard(widthSlider.getBounds());
    drawCard(modDepthSlider.getBounds());
    drawCard(mixSlider.getBounds());

    drawCard(predelaySlider.getBounds());
    drawCard(lowcutSlider.getBounds());
    drawCard(highcutSlider.getBounds());
    drawCard(modRateSlider.getBounds());
    drawCard(duckingSlider.getBounds());

    // Mørk brikke for FREEZE i bunnen under Gain & Output Meters
    auto drawFreezeCard = [&g](juce::Rectangle<int> bounds) {
        auto b = bounds.toFloat();
        g.setColour(juce::Colour(0xff121620));
        g.fillRoundedRectangle(b, 6.0f);
        g.setColour(juce::Colour(0xff00bfff));
        g.drawRoundedRectangle(b, 6.0f, 1.2f);
    };
    drawFreezeCard(freezeButton.getBounds());

    // Fontstørrelser
    float titleFontH = juce::jlimit(11.0f, 15.0f, (float)getHeight() * 0.025f);
    float valueFontH = juce::jlimit(10.0f, 13.0f, (float)getHeight() * 0.022f);

    auto drawCardTextAndValue = [&g, titleFontH, valueFontH](const juce::String& title, juce::Slider& slider) {
        auto b = slider.getBounds();
        
        g.setColour(juce::Colour(0xffd0d7e5));
        g.setFont(juce::FontOptions(titleFontH).withStyle("Bold"));
        g.drawText(title, b.getX(), b.getY() + 6, b.getWidth(), 16, juce::Justification::centred);

        int valBoxW = juce::jlimit(50, 75, b.getWidth() - 20);
        int valBoxH = 18;
        int valBoxX = b.getX() + (b.getWidth() - valBoxW) / 2;
        int valBoxY = b.getY() + 25;

        g.setColour(juce::Colour(0xff090c10));
        g.fillRoundedRectangle((float)valBoxX, (float)valBoxY, (float)valBoxW, (float)valBoxH, 3.0f);
        g.setColour(juce::Colour(0xff232b3b));
        g.drawRoundedRectangle((float)valBoxX, (float)valBoxY, (float)valBoxW, (float)valBoxH, 3.0f, 1.0f);

        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(valueFontH));
        g.drawText(slider.getTextFromValue(slider.getValue()), valBoxX, valBoxY, valBoxW, valBoxH, juce::Justification::centred);
    };

    // Tegn tekster og verdier for de nye posisjonene
    drawCardTextAndValue("Size", sizeSlider);
    drawCardTextAndValue("Damp", dampSlider);
    drawCardTextAndValue("Width", widthSlider);
    drawCardTextAndValue("Mod Depth", modDepthSlider);
    drawCardTextAndValue("Mix", mixSlider);

    drawCardTextAndValue("Pre-Delay", predelaySlider);
    drawCardTextAndValue("Low Cut", lowcutSlider);
    drawCardTextAndValue("High Cut", highcutSlider);
    drawCardTextAndValue("Mod Rate", modRateSlider);
    drawCardTextAndValue("Ducking", duckingSlider);

    // Gain tittel
    auto gainBounds = gainSlider.getBounds();
    g.setColour(juce::Colour(0xffd0d7e5));
    g.setFont(juce::FontOptions(titleFontH).withStyle("Bold"));
    g.drawText("Gain", gainBounds.getX(), gainBounds.getY() - 22, gainBounds.getWidth(), 20, juce::Justification::centred);

    // RMS Meters
    float meterX = (float)gainBounds.getRight() + 20.0f;
    float meterY = (float)gainBounds.getY() + 25.0f;
    float meterW = 10.0f;
    float meterH = (float)gainBounds.getHeight() - 25.0f;

    g.setColour(juce::Colour(0xff121620));
    g.fillRect(meterX, meterY, meterW, meterH);
    g.fillRect(meterX + meterW + 5.0f, meterY, meterW, meterH);

    auto gainToDbNorm = [](float gain) {
        float db = juce::Decibels::gainToDecibels(gain, -48.0f);
        return juce::jlimit(0.0f, 1.0f, (db + 48.0f) / 48.0f);
    };

    float normL = gainToDbNorm(smoothedRmsL);
    float hL = meterH * normL;
    if (hL > 0.0f)
    {
        g.setColour(juce::Colour(0xff00e676));
        g.fillRect(meterX, meterY + meterH - hL, meterW, hL);
    }

    float normR = gainToDbNorm(smoothedRmsR);
    float hR = meterH * normR;
    if (hR > 0.0f)
    {
        g.setColour(juce::Colour(0xff00e676));
        g.fillRect(meterX + meterW + 5.0f, meterY + meterH - hR, meterW, hR);
    }
}

void OLSReverbAudioProcessorEditor::resized()
{
    audioProcessor.lastEditorWidth = getWidth();
    audioProcessor.lastEditorHeight = getHeight();

    int w = getWidth();
    int h = getHeight();

    presetComboBox.setBounds(20, 15, juce::jlimit(160, 240, w / 4), 26);

    int marginX = 20;
    int topRowY = 65;
    
    int availableW = w - 210; // Plass til overs for de 5 kolonnene
    int colWidth = juce::jmax(85, availableW / 5 - 12);
    int cardHeight = juce::jmax(130, (h - 140) / 2 - 10);

    // Rad 1: Size | Damp | Width | Mod Depth | MIX (Flyttet helt til høyre!)
    sizeSlider.setBounds(marginX + (colWidth + 12) * 0, topRowY, colWidth, cardHeight);
    dampSlider.setBounds(marginX + (colWidth + 12) * 1, topRowY, colWidth, cardHeight);
    widthSlider.setBounds(marginX + (colWidth + 12) * 2, topRowY, colWidth, cardHeight);
    modDepthSlider.setBounds(marginX + (colWidth + 12) * 3, topRowY, colWidth, cardHeight);
    mixSlider.setBounds(marginX + (colWidth + 12) * 4, topRowY, colWidth, cardHeight);

    int botRowY = topRowY + cardHeight + 18;

    // Rad 2: Pre-Delay | Low Cut | High Cut | Mod Rate | DUCKING (Flyttet helt til høyre!)
    predelaySlider.setBounds(marginX + (colWidth + 12) * 0, botRowY, colWidth, cardHeight);
    lowcutSlider.setBounds(marginX + (colWidth + 12) * 1, botRowY, colWidth, cardHeight);
    highcutSlider.setBounds(marginX + (colWidth + 12) * 2, botRowY, colWidth, cardHeight);
    modRateSlider.setBounds(marginX + (colWidth + 12) * 3, botRowY, colWidth, cardHeight);
    duckingSlider.setBounds(marginX + (colWidth + 12) * 4, botRowY, colWidth, cardHeight);

    // Gain Slider
    int gainX = marginX + (colWidth + 12) * 5 + 5;
    int gainH = (botRowY + cardHeight - 45) - topRowY;
    gainSlider.setBounds(gainX, topRowY, 55, gainH);

    // Freeze-knapp innrammet i bunnen under Gain & Output Meters
    freezeButton.setBounds(gainX, topRowY + gainH + 15, 90, 30);
}