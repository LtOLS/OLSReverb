#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

OLSReverbAudioProcessor::OLSReverbAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor(BusesProperties()
                      .withInput("Input", juce::AudioChannelSet::stereo(), true)
                      .withOutput("Output", juce::AudioChannelSet::stereo(), true))
#endif
{
}

void OLSReverbAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlockExpected)
{
    sr = sampleRate;

    predelaySmooth.reset(sampleRate, 0.05);
    mixSmooth.reset(sampleRate, 0.02);
    gainSmooth.reset(sampleRate, 0.02);

    duckingAmountSmooth.reset(sampleRate, 0.02);
    duckEnvelope = 0.0f;

    modDepthSmooth.reset(sampleRate, 0.05);
    modRateSmooth.reset(sampleRate, 0.05);
    lfoPhase = 0.0f;

    resizePredelayBuffer();
    updateFilters();

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = (juce::uint32)samplesPerBlockExpected;
    spec.numChannels = 2;

    reverb.prepare(spec);
    reverb.reset();
}

void OLSReverbAudioProcessor::releaseResources() {}

bool OLSReverbAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;

    return true;
}

void OLSReverbAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    juce::AudioBuffer<float> dryBuffer;
    dryBuffer.makeCopyOf(buffer);

    float targetPreMs = *apvts.getRawParameterValue("predelay");
    float targetMix = *apvts.getRawParameterValue("mix");
    float targetGainDb = *apvts.getRawParameterValue("gain");

    float targetModDepth = *apvts.getRawParameterValue("modDepth");
    float targetModRate = *apvts.getRawParameterValue("modRate");

    predelaySmooth.setTargetValue(targetPreMs);
    mixSmooth.setTargetValue(targetMix);
    gainSmooth.setTargetValue(targetGainDb);

    modDepthSmooth.setTargetValue(targetModDepth);
    modRateSmooth.setTargetValue(targetModRate);

    juce::dsp::Reverb::Parameters params = reverb.getParameters();
    params.roomSize = *apvts.getRawParameterValue("size");
    params.damping = *apvts.getRawParameterValue("damp");
    params.width = *apvts.getRawParameterValue("width");
    params.freezeMode = *apvts.getRawParameterValue("freeze") > 0.5f;
    reverb.setParameters(params);

    updateFilters();

    auto* channelDataL = buffer.getWritePointer(0);
    auto* channelDataR = numChannels > 1 ? buffer.getWritePointer(1) : nullptr;
    const size_t bufSize = predelayBufferL.size();

    if (bufSize < 2) return;

    // Hjelpefunksjon for myk lineær interpolasjon (lerp)
    auto readBufferInterpolated = [](const std::vector<float>& buf, float readPos, size_t size) -> float {
        while (readPos < 0.0f) readPos += (float)size;
        while (readPos >= (float)size) readPos -= (float)size;

        size_t idx0 = (size_t)readPos;
        size_t idx1 = (idx0 + 1) % size;
        float frac = readPos - (float)idx0;

        return buf[idx0] + frac * (buf[idx1] - buf[idx0]);
    };

    // 1. Pre-delay med myk LFO-Modulasjon og Interpolasjon
    for (int i = 0; i < numSamples; ++i)
    {
        float inL = channelDataL[i];
        float inR = channelDataR ? channelDataR[i] : inL;

        predelayBufferL[predelayWritePos] = inL;
        predelayBufferR[predelayWritePos] = inR;

        float currentPreMs = predelaySmooth.getNextValue();
        float currentModDepth = modDepthSmooth.getNextValue();
        float currentModRate = modRateSmooth.getNextValue();

        // Oppdater LFO
        float lfoInc = (juce::MathConstants<float>::twoPi * currentModRate) / (float)sr;
        lfoPhase += lfoInc;
        if (lfoPhase >= juce::MathConstants<float>::twoPi)
            lfoPhase -= juce::MathConstants<float>::twoPi;

        // Modulasjons-avvik (Subtil svingning opptil 2.5 ms)
        float lfoL = std::sin(lfoPhase) * (currentModDepth * 2.5f);
        float lfoR = std::sin(lfoPhase + juce::MathConstants<float>::halfPi) * (currentModDepth * 2.5f);

        float delaySamplesL = ((currentPreMs + lfoL) * 0.001f) * (float)sr;
        float delaySamplesR = ((currentPreMs + lfoR) * 0.001f) * (float)sr;

        float readPosFL = (float)predelayWritePos - delaySamplesL;
        float readPosFR = (float)predelayWritePos - delaySamplesR;

        channelDataL[i] = readBufferInterpolated(predelayBufferL, readPosFL, bufSize);
        if (channelDataR) 
            channelDataR[i] = readBufferInterpolated(predelayBufferR, readPosFR, bufSize);

        predelayWritePos = (predelayWritePos + 1) % bufSize;
    }

    // 2. High-cut & Low-cut IIR Filter
    for (int i = 0; i < numSamples; ++i)
    {
        channelDataL[i] = lowCutL.processSample(channelDataL[i]);
        channelDataL[i] = highCutL.processSample(channelDataL[i]);

        if (channelDataR)
        {
            channelDataR[i] = lowCutR.processSample(channelDataR[i]);
            channelDataR[i] = highCutR.processSample(channelDataR[i]);
        }
    }

    // 3. Reverb Processing
    auto block = juce::dsp::AudioBlock<float>(buffer);
    auto context = juce::dsp::ProcessContextReplacing<float>(block);
    reverb.process(context);

    // 4. Auto-Ducking Envelope & Mix (Dry/Wet)
    float targetDuckAmt = *apvts.getRawParameterValue("ducking");
    float releaseTimeSec = *apvts.getRawParameterValue("duckRelease");
    duckingAmountSmooth.setTargetValue(targetDuckAmt);

    float releaseCoeff = std::exp(-1.0f / ((float)sr * releaseTimeSec));

    const float* dryL = dryBuffer.getReadPointer(0);
    const float* dryR = numChannels > 1 ? dryBuffer.getReadPointer(1) : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        float dryInL = std::abs(dryL[i]);
        float dryInR = dryR ? std::abs(dryR[i]) : dryInL;
        float dryPeak = std::max(dryInL, dryInR);

        if (dryPeak > duckEnvelope)
            duckEnvelope = dryPeak;
        else
            duckEnvelope = duckEnvelope * releaseCoeff + dryPeak * (1.0f - releaseCoeff);

        float currentDuckAmt = duckingAmountSmooth.getNextValue();
        float currentMix = mixSmooth.getNextValue();
        float currentGainDb = gainSmooth.getNextValue();
        float gainFactor = juce::Decibels::decibelsToGain(currentGainDb);

        float duckFactor = 1.0f - (duckEnvelope * currentDuckAmt);
        duckFactor = juce::jlimit(0.0f, 1.0f, duckFactor);

        float wetL = channelDataL[i] * duckFactor;
        float wetR = (channelDataR ? channelDataR[i] : wetL) * duckFactor;

        float outputL = (dryL[i] * (1.0f - currentMix)) + (wetL * currentMix);
        float outputR = dryR ? ((dryR[i] * (1.0f - currentMix)) + (wetR * currentMix)) : outputL;

        channelDataL[i] = outputL * gainFactor;
        if (channelDataR) channelDataR[i] = outputR * gainFactor;
    }

    postRmsL = buffer.getRMSLevel(0, 0, numSamples);
    postRmsR = numChannels > 1 ? buffer.getRMSLevel(1, 0, numSamples) : (float)postRmsL;
}

void OLSReverbAudioProcessor::resizePredelayBuffer()
{
    const size_t maxDelaySamples = (size_t)(sr * 1.0);
    predelayBufferL.assign(maxDelaySamples, 0.0f);
    predelayBufferR.assign(maxDelaySamples, 0.0f);
    predelayWritePos = 0;
}

void OLSReverbAudioProcessor::updateFilters()
{
    float lowHz = *apvts.getRawParameterValue("lowcut");
    float highHz = *apvts.getRawParameterValue("highcut");

    auto hpCoeffs = juce::dsp::IIR::Coefficients<float>::makeHighPass(sr, lowHz);
    auto lpCoeffs = juce::dsp::IIR::Coefficients<float>::makeLowPass(sr, highHz);

    *lowCutL.coefficients = *hpCoeffs;
    *lowCutR.coefficients = *hpCoeffs;
    *highCutL.coefficients = *lpCoeffs;
    *highCutR.coefficients = *lpCoeffs;
}

juce::AudioProcessorEditor* OLSReverbAudioProcessor::createEditor()
{
    return new OLSReverbAudioProcessorEditor(*this);
}

void OLSReverbAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty("editorWidth", lastEditorWidth, nullptr);
    state.setProperty("editorHeight", lastEditorHeight, nullptr);

    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void OLSReverbAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
    {
        auto vt = juce::ValueTree::fromXml(*xmlState);
        apvts.replaceState(vt);

        if (vt.hasProperty("editorWidth"))
            lastEditorWidth = vt.getProperty("editorWidth");
        if (vt.hasProperty("editorHeight"))
            lastEditorHeight = vt.getProperty("editorHeight");
    }
}

int OLSReverbAudioProcessor::getNumPresets() const noexcept 
{ 
    return 10; 
}

juce::String OLSReverbAudioProcessor::getPresetName(int index) const 
{ 
    switch (index)
    {
        case 0: return "1. Default Space";
        case 1: return "2. Slap Me In Odense";
        case 2: return "3. Sub-Drop Safehouse";
        case 3: return "4. Cyber-Cathedral 3000";
        case 4: return "5. Snare In A Closet";
        case 5: return "6. Endless Endless Void";
        case 6: return "7. Sparkling Water Cavern";
        case 7: return "8. 90s Eurodance Plate";
        case 8: return "9. Vocal Velvet Touch";
        case 9: return "10. Hardstyle Tail Multiplier";
        default: return {};
    }
}

void OLSReverbAudioProcessor::setPreset(int index)
{
    currentPresetIndex = index;

    auto setParam = [this](const juce::String& paramID, float plainValue) {
        if (auto* param = dynamic_cast<juce::RangedAudioParameter*>(apvts.getParameter(paramID)))
        {
            auto range = param->getNormalisableRange();
            float normalized = (plainValue - range.start) / (range.end - range.start);
            param->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, normalized));
        }
    };

    switch (index)
    {
        case 0:
            setParam("size", 0.50f); setParam("damp", 0.30f); setParam("width", 0.85f);
            setParam("mix", 0.50f); setParam("predelay", 20.0f); setParam("lowcut", 20.0f);
            setParam("highcut", 15000.0f); setParam("gain", 0.0f); setParam("freeze", 0.0f);
            setParam("ducking", 0.0f); setParam("duckRelease", 0.1f);
            setParam("modDepth", 0.15f); setParam("modRate", 1.0f);
            break;
        case 1:
            setParam("size", 0.25f); setParam("damp", 0.20f); setParam("width", 1.00f);
            setParam("mix", 0.30f); setParam("predelay", 65.0f); setParam("lowcut", 180.0f);
            setParam("highcut", 12000.0f); setParam("gain", 0.0f); setParam("freeze", 0.0f);
            setParam("ducking", 0.25f); setParam("duckRelease", 0.08f);
            setParam("modDepth", 0.30f); setParam("modRate", 1.5f);
            break;
        case 2:
            setParam("size", 0.60f); setParam("damp", 0.40f); setParam("width", 0.90f);
            setParam("mix", 0.40f); setParam("predelay", 15.0f); setParam("lowcut", 450.0f);
            setParam("highcut", 10000.0f); setParam("gain", 0.0f); setParam("freeze", 0.0f);
            setParam("ducking", 0.40f); setParam("duckRelease", 0.15f);
            setParam("modDepth", 0.10f); setParam("modRate", 0.5f);
            break;
        case 3:
            setParam("size", 0.95f); setParam("damp", 0.15f); setParam("width", 1.00f);
            setParam("mix", 0.65f); setParam("predelay", 40.0f); setParam("lowcut", 100.0f);
            setParam("highcut", 8500.0f); setParam("gain", -1.5f); setParam("freeze", 0.0f);
            setParam("ducking", 0.20f); setParam("duckRelease", 0.20f);
            setParam("modDepth", 0.45f); setParam("modRate", 0.8f);
            break;
        case 4:
            setParam("size", 0.08f); setParam("damp", 0.85f); setParam("width", 0.40f);
            setParam("mix", 0.20f); setParam("predelay", 0.0f); setParam("lowcut", 250.0f);
            setParam("highcut", 6000.0f); setParam("gain", 1.0f); setParam("freeze", 0.0f);
            setParam("ducking", 0.0f); setParam("duckRelease", 0.05f);
            setParam("modDepth", 0.00f); setParam("modRate", 1.0f);
            break;
        case 5:
            setParam("size", 1.00f); setParam("damp", 0.00f); setParam("width", 1.00f);
            setParam("mix", 0.85f); setParam("predelay", 100.0f); setParam("lowcut", 80.0f);
            setParam("highcut", 20000.0f); setParam("gain", -3.0f); setParam("freeze", 1.0f);
            setParam("ducking", 0.0f); setParam("duckRelease", 0.10f);
            setParam("modDepth", 0.60f); setParam("modRate", 0.3f);
            break;
        case 6:
            setParam("size", 0.70f); setParam("damp", 0.05f); setParam("width", 1.00f);
            setParam("mix", 0.45f); setParam("predelay", 30.0f); setParam("lowcut", 300.0f);
            setParam("highcut", 18000.0f); setParam("gain", 0.0f); setParam("freeze", 0.0f);
            setParam("ducking", 0.15f); setParam("duckRelease", 0.12f);
            setParam("modDepth", 0.35f); setParam("modRate", 2.2f);
            break;
        case 7:
            setParam("size", 0.45f); setParam("damp", 0.25f); setParam("width", 0.95f);
            setParam("mix", 0.50f); setParam("predelay", 10.0f); setParam("lowcut", 220.0f);
            setParam("highcut", 14000.0f); setParam("gain", 0.0f); setParam("freeze", 0.0f);
            setParam("ducking", 0.30f); setParam("duckRelease", 0.10f);
            setParam("modDepth", 0.50f); setParam("modRate", 1.8f);
            break;
        case 8:
            setParam("size", 0.55f); setParam("damp", 0.60f); setParam("width", 0.80f);
            setParam("mix", 0.25f); setParam("predelay", 35.0f); setParam("lowcut", 150.0f);
            setParam("highcut", 7500.0f); setParam("gain", 0.5f); setParam("freeze", 0.0f);
            setParam("ducking", 0.50f); setParam("duckRelease", 0.18f);
            setParam("modDepth", 0.25f); setParam("modRate", 1.2f);
            break;
        case 9:
            setParam("size", 0.90f); setParam("damp", 0.30f); setParam("width", 1.00f);
            setParam("mix", 0.60f); setParam("predelay", 25.0f); setParam("lowcut", 350.0f);
            setParam("highcut", 11000.0f); setParam("gain", 0.0f); setParam("freeze", 0.0f);
            setParam("ducking", 0.35f); setParam("duckRelease", 0.08f);
            setParam("modDepth", 0.40f); setParam("modRate", 2.5f);
            break;
    }
}

void OLSReverbAudioProcessor::applyPreset(int index)
{
    setPreset(index);
}

juce::AudioProcessorValueTreeState::ParameterLayout OLSReverbAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>("size", "Size", 0.0f, 1.0f, 0.5f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("damp", "Damping", 0.0f, 1.0f, 0.5f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("width", "Width", 0.0f, 1.0f, 1.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("mix", "Mix", 0.0f, 1.0f, 0.5f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("predelay", "Pre-Delay", 0.0f, 500.0f, 20.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("lowcut", "Low Cut", 20.0f, 1000.0f, 20.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("highcut", "High Cut", 1000.0f, 20000.0f, 20000.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("gain", "Gain", -48.0f, 12.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterBool>("freeze", "Freeze", false));

    // Ducking Parametere
    params.push_back(std::make_unique<juce::AudioParameterFloat>("ducking", "Ducking Amount", 0.0f, 1.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("duckRelease", "Ducking Release", 0.02f, 0.5f, 0.1f));

    // Modulation Parametere
    params.push_back(std::make_unique<juce::AudioParameterFloat>("modDepth", "Mod Depth", 0.0f, 1.0f, 0.15f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("modRate", "Mod Rate", 0.1f, 5.0f, 1.0f));

    return { params.begin(), params.end() };
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new OLSReverbAudioProcessor();
}