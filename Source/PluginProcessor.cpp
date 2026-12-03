#include "PluginProcessor.h"
#include "PluginEditor.h"
CactuneAudioProcessor::CactuneAudioProcessor()
 : AudioProcessor(BusesProperties().withOutput("Output",juce::AudioChannelSet::stereo(),true)),
 state(*this,nullptr,"CACTUNE",cactune::parameterLayout()) {
 for(int i=0;i<cactune::count;++i)parameters[i]=state.getRawParameterValue(cactune::specs[i].id);
}
void CactuneAudioProcessor::prepareToPlay(double sr,int) { engine.prepare(sr); }
void CactuneAudioProcessor::queueNote(int note,float velocity,bool on) {
 int s1,n1,s2,n2; queue.prepareToWrite(1,s1,n1,s2,n2);
 if(n1) { events[size_t(s1)]={note,velocity,on}; queue.finishedWrite(1); }
 else panicRequested.store(true);
}
void CactuneAudioProcessor::processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer& midi) {
 juce::ScopedNoDenormals guard;
 b.clear();
 cactune::Values p; for(int i=0;i<cactune::count;++i)p[i]=parameters[i]->load(std::memory_order_relaxed);
 engine.parameters(p);
 int s1,n1,s2,n2; queue.prepareToRead(256,s1,n1,s2,n2);
 for(int region=0;region<2;++region) {
  int start=region?s2:s1, length=region?n2:n1;
  for(int k=0;k<length;++k) { auto e=events[size_t(start+k)];
   engine.midi(e.on?juce::MidiMessage::noteOn(1,e.note,e.velocity):juce::MidiMessage::noteOff(1,e.note)); ++midiActivity;
  }
 }
 queue.finishedRead(n1+n2);
 if(panicRequested.exchange(false))engine.reset();
 auto it=midi.cbegin(); float peak=0,env=0;
 for(int sample=0;sample<b.getNumSamples();++sample) {
  while(it!=midi.cend() && (*it).samplePosition<=sample) { if((*it).numBytes<=3)engine.midi((*it).getMessage()); ++midiActivity; ++it; }
  float x=engine.next(); peak=std::max(peak,std::abs(x)); env=std::max(env,engine.amplitude());
  for(int ch=0;ch<b.getNumChannels();++ch)b.setSample(ch,sample,x);
 }
 level.store(peak,std::memory_order_relaxed); envelope.store(env,std::memory_order_relaxed);
 activeVoices.store(engine.active(),std::memory_order_relaxed); pitchBend.store(engine.bend(),std::memory_order_relaxed); vibratoMotion.store(engine.vibratoMotion(),std::memory_order_relaxed);
 midi.clear();
}
void CactuneAudioProcessor::setParameter(int index,float value,bool gesture) {
 if(auto* p=state.getParameter(cactune::specs[index].id)) {
  if(gesture)p->beginChangeGesture();
  p->setValueNotifyingHost(p->convertTo0to1(value));
  if(gesture)p->endChangeGesture();
 }
}
void CactuneAudioProcessor::getStateInformation(juce::MemoryBlock& data) {
 if(auto xml=state.copyState().createXml())copyXmlToBinary(*xml,data);
}
void CactuneAudioProcessor::setStateInformation(const void* data,int bytes) {
 if(auto xml=getXmlFromBinary(data,bytes)) if(xml->hasTagName("CACTUNE"))state.replaceState(juce::ValueTree::fromXml(*xml));
}
juce::AudioProcessorEditor* CactuneAudioProcessor::createEditor() { return new CactuneAudioProcessorEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CactuneAudioProcessor; }
