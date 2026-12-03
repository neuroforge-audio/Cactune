#pragma once
#include "../Parameters.h"
#include "FormantFilter.h"
#include "GlideEngine.h"
#include "VibratoEngine.h"
namespace cactune {
struct Voice {
 VocalOscillator oscillator;
 FormantFilter formants;
 juce::ADSR envelope;
 int note=-1, channel=1; bool held=false;
 uint64_t age=0; GlideEngine glide; VibratoEngine vibrato;
 float velocity=0, low=0, last=0, stolen=0; int fade=0;
 void reset(double sr) { oscillator.reset(); formants.reset(); envelope.setSampleRate(sr); envelope.reset(); note=-1; held=false; low=last=stolen=0; fade=0; vibrato.reset(); }
};
class CactuneEngine {
 std::array<Voice,8> voices;
 std::array<int,16> wheels{};
 std::array<float,16> mods{};
 std::array<bool,16> pedals{};
 std::array<std::array<bool,128>,16> keys{};
 std::array<std::array<float,128>,16> velocities{};
 std::array<std::array<uint64_t,128>,16> order{};
 std::array<juce::SmoothedValue<float>,count> smooth;
 Values values{};
 Bandpass pot;
 double sr=44100,lastPitch=60; bool mono=false,previousNote=false;
 uint64_t clock=0; int control=0;
 float peakEnvelope=0, wetVowel=0, motion=0;
 void start(int note,int channel,float velocity,bool legato) {
  Voice* v=&voices[0];
  if(!mono) {
   for(auto& candidate:voices) if(candidate.note<0) { v=&candidate; break; }
   if(v->note>=0) for(auto& candidate:voices) if(candidate.age<v->age) v=&candidate;
  }
  bool continuing=mono && v->note>=0 && legato;
  if(!continuing) { float tail=v->last; v->reset(sr); v->stolen=tail; v->fade=64; }
  v->note=note; v->channel=channel; v->held=true; v->velocity=velocity; v->age=++clock;
  if(!continuing) v->glide.reset((previousNote && (values[glideMode]<.5f || legato)) ? lastPitch : note);
  v->glide.target(note);
  if(!continuing) { v->envelope.setParameters({values[attack]*.001f,values[decay]*.001f,values[sustain],values[release]*.001f}); v->envelope.noteOn(); }
  lastPitch=note; previousNote=true;
 }
 void releaseKey(int note,int channel) {
  keys[size_t(channel-1)][size_t(note)]=false;
  if(mono) {
   auto& v=voices[0];
   if(v.note!=note || v.channel!=channel) return;
   uint64_t newest=0; int n=-1,ch=1;
   for(int c=0;c<16;++c) for(int k=0;k<128;++k)
    if(keys[c][k] && order[c][k]>newest) { newest=order[c][k]; n=k; ch=c+1; }
   if(n>=0) { start(n,ch,velocities[ch-1][n],true); return; }
  }
  for(auto& v:voices) if(v.note==note && v.channel==channel) { v.held=false; if(!pedals[channel-1])v.envelope.noteOff(); }
 }
public:
 void prepare(double rate) {
  sr=rate; for(int i=0;i<count;++i) { smooth[i].reset(sr, i==vowelPosition?.045:.02); smooth[i].setCurrentAndTargetValue(specs[i].initial); values[i]=specs[i].initial; }
  reset();
 }
 void reset() {
  for(auto& v:voices)v.reset(sr); for(auto& k:keys) k.fill(false);
  wheels.fill(8192);mods.fill(0);pedals.fill(false); pot.reset(); peakEnvelope=0; wetVowel=values[vowelPosition]; control=0; previousNote=false;
 }
 void parameters(const Values& p) {
  if(mono!=(p[polyphonyMode]>.5f)) { reset(); mono=p[polyphonyMode]>.5f; }
  for(int i=0;i<count;++i)smooth[i].setTargetValue(p[i]);
  // Envelopes react to automation as well as note-on.
  for(auto& v:voices)v.envelope.setParameters({p[attack]*.001f,p[decay]*.001f,p[sustain],p[release]*.001f});
  values=p;
 }
 void midi(const juce::MidiMessage& m) {
  int ch=m.getChannel(); if(ch<1||ch>16)return; int c=ch-1;
  if(m.isNoteOn()) {
   int n=m.getNoteNumber(); bool legato=false;
   for(auto& row:keys) for(bool down:row) legato=legato||down;
   keys[c][n]=true; velocities[c][n]=m.getFloatVelocity(); order[c][n]=++clock;
   start(n,ch,m.getFloatVelocity(),legato);
  } else if(m.isNoteOff())releaseKey(m.getNoteNumber(),ch);
  else if(m.isPitchWheel())wheels[c]=m.getPitchWheelValue();
  else if(m.isController()) {
   int cc=m.getControllerNumber(),value=m.getControllerValue();
   if(cc==1)mods[c]=value/127.f;
   if(cc==64) { pedals[c]=value>=64; if(!pedals[c])for(auto& v:voices)if(v.channel==ch&&!v.held)v.envelope.noteOff(); }
   if(cc==120 || cc==123) {
    keys[c].fill(false); pedals[c]=false;
    for(auto& v:voices)if(v.channel==ch) { v.held=false; if(cc==120) v.reset(sr); else v.envelope.noteOff(); }
    if(cc==120)pot.reset();
   }
  }
 }
 float next() {
  for(int i=0;i<count;++i)values[i]=smooth[i].getNextValue();
  wetVowel+=(values[vowelPosition]-wetVowel)*float(std::min(1.0,6.9078/((.01+values[waterAmount]*.3)*sr)));
  bool update=(control++%32)==0;
  if(update)pot.tune(values[potFrequency],1+values[potResonance]*15,sr);
  float sum=0; peakEnvelope=0; motion=0;
  for(auto& v:voices) {
   if(v.note<0)continue;
   if(update)v.formants.tune(wetVowel,values[formantWidth],sr);
   double glide=values[glideTime]+values[waterAmount]*350;
   double pitch=v.glide.next(glide,sr);
   double depth=std::min(200.f,values[vibratoDepth]+mods[v.channel-1]*100)*(1-.65*values[waterAmount]);
   double vibrato=v.vibrato.next(values[vibratoRate],depth,values[vibratoDelay],sr);
   double frequency=midiFrequency(pitch+bendSemitones(wheels[v.channel-1],values[pitchBendRange])+vibrato);
   float x=v.oscillator.next(frequency,sr,values[voiceType]);
   float cutoff=500+values[brightness]*10000;
   float coeff=float(1-std::exp(-2*pi*cutoff/sr));
   v.low+=coeff*(x-v.low); x=v.low*(1-.7f*values[spectralTilt])+x*.15f;
   x=v.formants.next(x,values[mouthOpen],values[nasalAmount]);
   float env=v.envelope.getNextSample();
   if(env*v.velocity>=peakEnvelope)motion=float(v.vibrato.motion()*depth/200*env);
   peakEnvelope=std::max(peakEnvelope,env*v.velocity);
   float drive=1+values[spineDrive]*6;
   x=std::tanh(x*drive)/std::sqrt(drive)*env*v.velocity*.65f;
   if(v.fade>0) { float t=v.fade--/64.f; x=x*(1-t)+v.stolen*t; }
   v.last=x; sum+=x;
   if(!v.envelope.isActive()) { v.note=-1; v.last=0; }
  }
  float resonant=pot.next(sum);
  float out=(sum+resonant*values[potMix]*2)*juce::Decibels::decibelsToGain(values[masterGain]);
  return std::isfinite(out) ? std::tanh(out) : 0.f;
 }
 int active() const { int n=0; for(auto& v:voices)if(v.note>=0)++n; return n; }
 float vibratoMotion() const { return motion; }
 float amplitude() const { return peakEnvelope; }
 float bend() const { for(auto& v:voices)if(v.note>=0)return float(bendSemitones(wheels[v.channel-1],1)); return 0; }
};
}
