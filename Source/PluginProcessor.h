#pragma once

#include <JuceHeader.h>

class OLSReverbAudioProcessor  : public juce::AudioProcessor
{
public:
    OLSReverbAudioProcessor();
    ~OLSReverbAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return getNumPresets(); }
    int getCurrentProgram() override { return currentPresetIndex; }
    void setCurrentProgram (int index) override { setPreset(index); }
    const juce::String getProgramName (int index) override { return getPresetName(index); }
    void changeProgramName (int, const juce::String&) override {}

    int getNumPresets() const noexcept;
    juce::String getPresetName(int index) const;
    void setPreset(int index);
    void applyPreset(int index);

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts { *this, nullptr, "Parameters", createParameterLayout() };

    std::atomic<float> postRmsL { 0.0f };
    std::atomic<float> postRmsR { 0.0f };

    int lastEditorWidth = 800;
    int lastEditorHeight = 480;

private:
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    void resizePredelayBuffer();
    void updateFilters();

    double sr = 44100.0;
    int currentPresetIndex = 0;

    juce::SmoothedValue<float> predelaySmooth;
    juce::SmoothedValue<float> mixSmooth;
    juce::SmoothedValue<float> gainSmooth;

    // Ducking (Sidechain)
    juce::SmoothedValue<float> duckingAmountSmooth;
    float duckEnvelope = 0.0f;

    // LFO Modulation
    juce::SmoothedValue<float> modDepthSmooth;
    juce::SmoothedValue<float> modRateSmooth;
    float lfoPhase = 0.0f;

    std::vector<float> predelayBufferL;
    std::vector<float> predelayBufferR;
    size_t predelayWritePos = 0;

    juce::dsp::IIR::Filter<float> lowCutL, lowCutR;
    juce::dsp::IIR::Filter<float> highCutL, highCutR;

    juce::dsp::Reverb reverb;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OLSReverbAudioProcessor)
};