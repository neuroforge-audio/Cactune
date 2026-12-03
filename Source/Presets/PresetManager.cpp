#include "PresetManager.h"
// Explicit, maintainable XML parameter overrides. Unspecified values reset to defaults.
static const char* factory=R"xml(<Presets>
 <Preset name="Happy Cactus" vowelPosition="0.25" vibratoDepth="18" brightness="0.65"/>
 <Preset name="Angry Prickle" vowelPosition="0" spineDrive="0.85" attack="2" brightness="0.95" potMix="0.4"/>
 <Preset name="Opera Desert" vowelPosition="0.7" vibratoDepth="65" vibratoRate="5.7" attack="100" release="900"/>
 <Preset name="Tiny Cactus" vowelPosition="2" voiceType="1" formantWidth="0.65" brightness="0.9" attack="4" release="90"/>
 <Preset name="Giant Cactus" vowelPosition="4" voiceType="2.6" formantWidth="2.2" potFrequency="110" potMix="0.8" attack="120"/>
 <Preset name="Alien Bloom" vowelPosition="2.5" nasalAmount="0.6" vibratoRate="12" vibratoDepth="85" spineDrive="0.4"/>
 <Preset name="Crying Cactus" vowelPosition="1.4" polyphonyMode="1" glideTime="450" vibratoDepth="90" attack="150"/>
 <Preset name="Robot Garden" voiceType="1" vowelPosition="3" vibratoDepth="0" attack="1" decay="60" sustain="0.4" release="30"/>
 <Preset name="Desert Choir" vowelPosition="0.8" attack="500" release="1600" vibratoRate="4" vibratoDepth="25" formantWidth="2"/>
 <Preset name="Nasal Nightmare" vowelPosition="2" nasalAmount="1" spineDrive="0.55" formantWidth="0.6"/>
 <Preset name="Wobble Plant" vowelPosition="3.3" vibratoRate="3" vibratoDepth="180" vibratoDelay="0" potMix="0.7"/>
 <Preset name="Neuro Cactus" vowelPosition="1.8" voiceType="0.6" spineDrive="0.9" nasalAmount="0.7" potResonance="0.85" potMix="0.65" waterAmount="0.35"/>
</Presets>)xml";
juce::StringArray PresetManager::names() {
 juce::StringArray result; if(auto root=juce::parseXML(factory)) for(auto* e:root->getChildIterator())result.add(e->getStringAttribute("name")); return result;
}
void PresetManager::loadFactory(CactuneAudioProcessor& p,int index) {
 auto root=juce::parseXML(factory); if(!root)return; auto* e=root->getChildByName("Preset");
 for(int i=0;e && i<index;++i)e=e->getNextElement(); if(!e)return;
 for(int i=0;i<cactune::count;++i) p.setParameter(i,float(e->getDoubleAttribute(cactune::specs[i].id,cactune::specs[i].initial)));
}
bool PresetManager::save(CactuneAudioProcessor& p,const juce::File& file) {
 auto xml=p.state.copyState().createXml(); return xml && xml->writeTo(file);
}
bool PresetManager::load(CactuneAudioProcessor& p,const juce::File& file) {
 auto xml=juce::parseXML(file); if(!xml || !xml->hasTagName("CACTUNE"))return false;
 auto tree=juce::ValueTree::fromXml(*xml); if(!tree.isValid())return false;
 // Validate all parameters before publishing values to the DSP.
 for(int i=0;i<cactune::count;++i) {
  auto child=tree.getChildWithProperty("id",cactune::specs[i].id);
  if(!child.isValid() || !child.hasProperty("value"))return false;
  float value=float(child["value"]); if(!std::isfinite(value) || value<cactune::specs[i].min || value>cactune::specs[i].max)return false;
 }
 p.state.replaceState(tree); return true;
}
