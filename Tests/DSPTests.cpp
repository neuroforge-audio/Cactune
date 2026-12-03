#include "PluginProcessor.h"
#include "Presets/PresetManager.h"
#include "UI/CactusCharacter.h"
#include <iostream>
#include <fstream>
#if CACTUNE_ALLOCATION_AUDIT
extern thread_local bool auditAudioAllocations;
extern thread_local std::size_t audioAllocations;
#endif
namespace {
int checks=0;
void check(bool ok,const char* message) { ++checks;if(!ok)throw std::runtime_error(message); }
cactune::Values defaults() { cactune::Values p;for(int i=0;i<cactune::count;++i)p[i]=cactune::specs[i].initial;return p; }
void waveHeader(std::ofstream& out,int samples,int sr) {
 auto w16=[&](int v){out.put(char(v));out.put(char(v>>8));};
 auto w32=[&](int v){w16(v&65535);w16(v>>16);};
 out.write("RIFF",4);w32(36+samples*2);out.write("WAVEfmt ",8);w32(16);w16(1);w16(1);w32(sr);w32(sr*2);w16(2);w16(16);out.write("data",4);w32(samples*2);
}
}
// A real X11 key event test with offline audio: no sound card is required.
int keyboardProbe() {
 CactuneAudioProcessor processor;processor.prepareToPlay(48000,256);
 std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
 editor->setName("CACTUNE Keyboard Probe");
 editor->addToDesktop(juce::ComponentPeer::windowHasTitleBar);
 editor->setVisible(true);
 juce::Component focusSink;focusSink.setName("CACTUNE Focus Sink");focusSink.setWantsKeyboardFocus(true);
 focusSink.setBounds(1120,0,120,80);focusSink.addToDesktop(juce::ComponentPeer::windowHasTitleBar);focusSink.setVisible(true);
 editor->grabKeyboardFocus();
 struct Probe : juce::Timer {
  CactuneAudioProcessor& processor;
  juce::AudioBuffer<float> audio{2,256};juce::MidiBuffer midi;
  double start=juce::Time::getMillisecondCounterHiRes();
  bool played=false,released=false,previouslyActive=false;int starts=0,stops=0;float peak=0;
  explicit Probe(CactuneAudioProcessor& p):processor(p) { startTimer(5); }
  void timerCallback() override {
   processor.processBlock(audio,midi);
   peak=std::max(peak,audio.getMagnitude(0,audio.getNumSamples()));
   bool active=processor.activeVoices.load()>0;
   if(active)played=true;
   if(played && !active)released=true;
   if(active && !previouslyActive)++starts;
   if(!active && previouslyActive)++stops;
   previouslyActive=active;
   if(juce::Time::getMillisecondCounterHiRes()-start>5000) {
    stopTimer();juce::MessageManager::getInstance()->stopDispatchLoop();
   }
  }
 } probe(processor);
 std::cout<<"KEYBOARD_READY"<<std::endl;
 juce::MessageManager::getInstance()->runDispatchLoop();
 bool ok=probe.played && probe.released && probe.starts==2 && probe.stops==2 && probe.peak>1e-5f && processor.activeVoices.load()==0;
 std::cout<<(ok?"PASS":"FAIL")<<": computer keyboard note on, audible output, note off and focus-loss release; peak="<<probe.peak<<", starts="<<probe.starts<<", stops="<<probe.stops<<", final voices="<<processor.activeVoices.load()<<std::endl;
 return ok?0:1;
}
int main(int argc,char** argv) {
 try {
  juce::ScopedJuceInitialiser_GUI juceInit;
  if(argc>1 && juce::String(argv[1])=="--keyboard-test")return keyboardProbe();
  cactune::GlideEngine glide;glide.reset(60);glide.target(72);
  check(glide.next(500,48000)>60,"glide moves toward target");
  double lastPitch=60;for(int i=0;i<24000;++i) {double p=glide.next(500,48000);check(p>=lastPitch && p<=72,"glide monotonic");lastPitch=p;}
  check(std::abs(lastPitch-72)<.02,"glide reaches target");
  glide.target(48);check(glide.next(0,48000)==48,"glide bypass");
  cactune::VibratoEngine vibrato;
  for(int i=0;i<4000;++i)check(vibrato.next(5,100,100,48000)==0,"vibrato delay");
  double deepest=0;for(int i=0;i<48000;++i)deepest=std::max(deepest,std::abs(vibrato.next(5,100,100,48000)));
  check(deepest>.99 && deepest<=1,"vibrato depth in semitones");
  vibrato.reset();check(vibrato.next(5,100,100,48000)==0,"vibrato delay resets");
  check(std::abs(cactune::midiFrequency(69)-440)<1e-8,"A4 frequency");
  check(std::abs(cactune::midiFrequency(60)-261.625565)<.00001,"C4 frequency");
  check(cactune::bendSemitones(0,2)==-2,"bend minimum");
  check(std::abs(cactune::bendSemitones(16383,2)-2)<.001,"bend maximum");
  auto mid=cactune::vowelFrequencies(.5f);check(mid[0]==650 && mid[1]==1425,"vowel interpolation");
  for(double sr:{44100.,48000.,96000.}) {
   for(float type:{0.f,1.f,2.f,3.f}) {
    cactune::VocalOscillator osc;
    for(int n=0;n<96000;++n) {float x=osc.next(cactune::midiFrequency(n%128),sr,type);check(std::isfinite(x)&&std::abs(x)<3,"oscillator bounded");}
   }
   cactune::FormantFilter filter;
   for(int n=0;n<96000;++n) { if(n%32==0)filter.tune((n%4000)/1000.f,.5f+(n%2500)/1000.f,sr);float x=filter.next(n%500==0?1:0,1,1);check(std::isfinite(x)&&std::abs(x)<10,"filter stable"); }
   for(int buffer:{64,128,256,512,1024}) {
    CactuneAudioProcessor p;p.prepareToPlay(sr,buffer);
    juce::AudioBuffer<float> audio(2,buffer);juce::MidiBuffer midi;
    midi.addEvent(juce::MidiMessage::noteOn(1,60,.8f),std::min(19,buffer-1));
    double energy=0;
    for(int b=0;b<50;++b) {p.processBlock(audio,midi);for(int n=0;n<buffer;++n){float x=audio.getSample(0,n);check(std::isfinite(x)&&std::abs(x)<=1,"finite output");energy+=x*x;}}
    check(energy>.00001,"note audible");
    midi.addEvent(juce::MidiMessage::noteOff(1,60),0);
    for(int b=0;b<int(sr*1.5/buffer)+1;++b)p.processBlock(audio,midi);
    check(p.activeVoices.load()==0,"release ends");check(audio.getMagnitude(0,buffer)<1e-6,"silence after release");
   }
  }
  {
   CactuneAudioProcessor p;p.prepareToPlay(48000,128);juce::AudioBuffer<float> b(2,128);juce::MidiBuffer m;
   m.addEvent(juce::MidiMessage::noteOn(1,60,.8f),64);p.processBlock(b,m);
   check(b.getMagnitude(0,64)==0,"sample accurate note onset");
   for(int k=0;k<32;++k)m.addEvent(juce::MidiMessage::noteOn(1,36+k,.8f),k);
   p.processBlock(b,m);check(p.activeVoices.load()==8,"polyphony bounded at eight");
   m.addEvent(juce::MidiMessage::allNotesOff(1),0);
   for(int k=0;k<500;++k)p.processBlock(b,m);
   check(p.activeVoices.load()==0,"voice stealing leaves no stuck notes");
   p.queueNote(72,.8f,true);p.processBlock(b,m);check(p.activeVoices.load()==1,"UI note queue");
#if CACTUNE_ALLOCATION_AUDIT
   const unsigned char sysex[]={0x7d,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20};
   m.addEvent(juce::MidiMessage::createSysExMessage(sysex,sizeof(sysex)),0);
   m.addEvent(juce::MidiMessage::pitchWheel(1,12000),2);
   audioAllocations=0;auditAudioAllocations=true;
   for(int k=0;k<100;++k)p.processBlock(b,m);
   auditAudioAllocations=false;check(audioAllocations==0,"no audio heap allocations including SysEx input");
#endif
   p.panicRequested=true;p.processBlock(b,m);check(p.activeVoices.load()==0 && b.getMagnitude(0,128)==0,"panic silence");
   auto file=juce::File::createTempFile(".cactune");
   p.setParameter(cactune::nasalAmount,.83f);check(PresetManager::save(p,file),"user preset saves");
   p.setParameter(cactune::nasalAmount,0);check(PresetManager::load(p,file),"user preset loads");
   check(std::abs(p.state.getRawParameterValue("nasalAmount")->load()-.83f)<.001,"user preset round trip");
   file.replaceWithText("<CACTUNE><PARAM id=\"nasalAmount\" value=\"nan\"/></CACTUNE>");check(!PresetManager::load(p,file),"malformed preset rejected");file.deleteFile();
  }
  {
   CactuneAudioProcessor p;CactusCharacter character(p);character.setSize(600,500);
   auto eventAt=[&](juce::Point<float> point,bool down) {
    return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),point,
     juce::ModifierKeys(down?juce::ModifierKeys::leftButtonModifier:0),1,0,0,0,0,
     &character,&character,juce::Time::getCurrentTime(),point,juce::Time::getCurrentTime(),1,false);
   };
   auto drag=[&](juce::Point<float> from,juce::Point<float> to) {
    character.mouseDown(eventAt(from,true));character.mouseDrag(eventAt(to,true));character.mouseUp(eventAt(to,false));
   };
   drag({312,235},{358,195});
   check(p.state.getRawParameterValue("vowelPosition")->load()>3,"new mouth hit region changes vowel");
   check(p.state.getRawParameterValue("mouthOpen")->load()>.7f,"new mouth vertical control");
   drag({183,222},{183,182});
   check(p.state.getRawParameterValue("brightness")->load()>.8f,"new spine controls brightness");
   drag({289,381},{310,352});
   check(p.state.getRawParameterValue("potResonance")->load()>.4f,"new pot controls resonance");
   character.mouseDown(eventAt({550,40},true));
   check(p.state.getRawParameterValue("waterAmount")->load()==1,"new watering hit region");
   character.mouseUp(eventAt({550,40},false));
   check(p.state.getRawParameterValue("waterAmount")->load()==0,"watering release");
   // Letterboxing at a different aspect ratio must preserve the same hit targets.
   character.setSize(1200,700);
   drag({312*1.4f+180,235*1.4f},{269*1.4f+180,300*1.4f});
   check(p.state.getRawParameterValue("vowelPosition")->load()<1,"mouth mapping after resize");
   check(p.state.getRawParameterValue("mouthOpen")->load()<.1f,"opening mapping after resize");
   CactusAnimator animator;
   for(int n=0;n<500;++n)animator.tick(n<250?.9f:0.f,std::sin(n*.1f),n<250?8:0);
   check(animator.mouth<.001f,"new mouth animation closes after release");
   check(std::isfinite(animator.hatAngle) && std::abs(animator.hatAngle)<.2f,"sombrero spring remains bounded");
  }
  // Envelope, glide direction and MIDI channel/sustain/mono state machine.
  cactune::CactuneEngine engine;engine.prepare(48000);auto params=defaults();params[cactune::release]=30;engine.parameters(params);
  engine.midi(juce::MidiMessage::noteOn(2,60,.8f));for(int i=0;i<24000;++i)engine.next();
  check(engine.active()==1 && engine.amplitude()>.1,"ADSR sustain");
  engine.midi(juce::MidiMessage::controllerEvent(2,64,127));engine.midi(juce::MidiMessage::noteOff(2,60));
  for(int i=0;i<24000;++i)engine.next();check(engine.active()==1,"sustain holds");
  engine.midi(juce::MidiMessage::controllerEvent(2,64,0));for(int i=0;i<24000;++i)engine.next();check(engine.active()==0,"sustain releases");
  params[cactune::polyphonyMode]=1;params[cactune::glideTime]=500;engine.parameters(params);
  engine.midi(juce::MidiMessage::noteOn(1,60,.7f));engine.midi(juce::MidiMessage::noteOn(1,67,.7f));check(engine.active()==1,"mono voice count");
  engine.midi(juce::MidiMessage::noteOff(1,67));for(int i=0;i<2400;++i)check(std::isfinite(engine.next()),"glide finite");check(engine.active()==1,"mono note return");
  engine.midi(juce::MidiMessage::noteOff(1,60));for(int i=0;i<24000;++i)engine.next();check(engine.active()==0,"mono no stuck note");
  engine.midi(juce::MidiMessage::noteOn(1,60,.7f));engine.midi(juce::MidiMessage::allSoundOff(1));check(engine.active()==0,"all sound off");
  CactuneAudioProcessor processor;processor.setParameter(cactune::vowelPosition,2.7f);juce::MemoryBlock state;processor.getStateInformation(state);
  processor.setParameter(cactune::vowelPosition,0);processor.setStateInformation(state.getData(),int(state.getSize()));
  check(std::abs(processor.state.getRawParameterValue("vowelPosition")->load()-2.7f)<.001,"state round trip");
  check(PresetManager::names().size()==12,"12 factory presets");
  for(int i=0;i<12;++i) {PresetManager::loadFactory(processor,i);processor.prepareToPlay(48000,128);juce::AudioBuffer<float> a(2,128);juce::MidiBuffer m;m.addEvent(juce::MidiMessage::noteOn(1,60,.8f),0);double e=0;for(int b=0;b<150;++b){processor.processBlock(a,m);for(int k=0;k<128;++k){float x=a.getSample(0,k);check(std::isfinite(x),"preset finite");e+=x*x;}}check(e>1e-6,"preset audible");}
  if(argc>1) {
   std::ofstream wav(argv[1],std::ios::binary);check(bool(wav),"demo file opens");waveHeader(wav,48000*12,48000);
   cactune::CactuneEngine demo;demo.prepare(48000);auto p=defaults();demo.parameters(p);
   for(int n=0;n<48000*12;++n) {
    if(n%24000==0) {demo.midi(juce::MidiMessage::allNotesOff(1));int notes[]={60,64,67,72,67,64};demo.midi(juce::MidiMessage::noteOn(1,notes[(n/24000)%6],.8f));p[cactune::vowelPosition]=float((n/24000)%5);demo.parameters(p);}
    int v=int(juce::jlimit(-1.f,1.f,demo.next())*32767);wav.put(char(v));wav.put(char(v>>8));
   }
  }
  if(argc>2) {
   PresetManager::loadFactory(processor,0);
   juce::AudioBuffer<float> previewAudio(2,128);juce::MidiBuffer previewMidi;
   for(int i=0;i<30;++i)processor.processBlock(previewAudio,previewMidi);
   std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
   auto image=editor->createComponentSnapshot(editor->getLocalBounds());
   juce::FileOutputStream output(juce::File::getCurrentWorkingDirectory().getChildFile(argv[2]));
   check(output.openedOk(),"screenshot opens");output.setPosition(0);output.truncate();juce::PNGImageFormat png;check(png.writeImageToStream(image,output),"screenshot writes");
  }
  std::cout<<"PASS: "<<checks<<" checks\n";return 0;
 } catch(const std::exception& e) {std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}
}
