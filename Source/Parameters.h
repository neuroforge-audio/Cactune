#pragma once
#include <JuceHeader.h>
namespace cactune {
struct ParameterSpec { const char* id; const char* name; float min, max, initial, skew; const char* unit; };
inline constexpr ParameterSpec specs[] = {
 {"voiceType","Voice blend",0,3,3,1,""},
 {"vowelPosition","Vowel A E I O U",0,4,0,1,""},
 {"mouthOpen","Mouth opening",0,1,.75f,1,""},
 {"brightness","Brightness",0,1,.65f,1,""},
 {"nasalAmount","Nasal",0,1,.1f,1,""},
 {"formantWidth","Formant bandwidth",.5f,3,1,1,"x"},
 {"spectralTilt","Spectral tilt",0,1,.3f,1,""},
 {"vibratoRate","Vibrato rate",.1f,15,5.2f,.5f,"Hz"},
 {"vibratoDepth","Vibrato depth",0,200,18,1,"ct"},
 {"vibratoDelay","Vibrato delay",0,2000,180,.5f,"ms"},
 {"glideTime","Glide time",0,2000,40,.5f,"ms"},
 {"glideMode","Glide: always / legato",0,1,1,1,""},
 {"polyphonyMode","Poly / mono",0,1,0,1,""},
 {"attack","Attack",1,2000,15,.4f,"ms"},
 {"decay","Decay",1,2000,180,.4f,"ms"},
 {"sustain","Sustain",0,1,.8f,1,""},
 {"release","Release",1,5000,260,.4f,"ms"},
 {"potResonance","Pot resonance",0,1,.3f,1,""},
 {"potFrequency","Pot frequency",80,2000,320,.4f,"Hz"},
 {"potMix","Pot mix",0,1,.2f,1,""},
 {"spineDrive","Spine drive",0,1,.1f,1,""},
 {"waterAmount","Water",0,1,0,1,""},
 {"masterGain","Output gain",-60,6,-9,1,"dB"},
 {"pitchBendRange","Pitch bend range",1,24,2,1,"st"}
};
enum Param { voiceType, vowelPosition, mouthOpen, brightness, nasalAmount, formantWidth,
 spectralTilt, vibratoRate, vibratoDepth, vibratoDelay, glideTime, glideMode, polyphonyMode,
 attack, decay, sustain, release, potResonance, potFrequency, potMix, spineDrive,
 waterAmount, masterGain, pitchBendRange, count };
using Values = std::array<float, count>;
inline juce::AudioProcessorValueTreeState::ParameterLayout parameterLayout() {
 juce::AudioProcessorValueTreeState::ParameterLayout layout;
 for (int i=0;i<count;++i) { auto& s=specs[i];
  if(i==glideMode || i==polyphonyMode)
   layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{s.id,1},s.name,
    i==glideMode ? juce::StringArray{"Always","Legato"} : juce::StringArray{"Poly (8)","Mono"},int(s.initial)));
  else layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{s.id,1},s.name,
    juce::NormalisableRange<float>(s.min,s.max,0,s.skew),s.initial,
    juce::AudioParameterFloatAttributes().withLabel(s.unit)));
 } return layout;
}
}
