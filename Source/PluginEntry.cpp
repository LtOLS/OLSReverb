#include "PluginProcessor.h"

// M� v�re global, ikke static, ikke inni namespace.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new OLSReverbAudioProcessor();
}
