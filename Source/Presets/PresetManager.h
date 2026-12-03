#pragma once
#include "../PluginProcessor.h"
class PresetManager {
public:
 static juce::StringArray names();
 static void loadFactory(CactuneAudioProcessor&,int);
 static bool save(CactuneAudioProcessor&,const juce::File&);
 static bool load(CactuneAudioProcessor&,const juce::File&);
};
