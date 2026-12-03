// Small native VST3 host: exercises the built shared object, not the processor class.
#include <pluginterfaces/vst/ivstcomponent.h>
#include <pluginterfaces/vst/ivstaudioprocessor.h>
#include <pluginterfaces/vst/ivstevents.h>
#include <dlfcn.h>
#include <array>
#include <cmath>
#include <cstring>
#include <iostream>
#include <stdexcept>
using namespace Steinberg;
using namespace Steinberg::Vst;
static void require(bool condition,const char* text) { if(!condition)throw std::runtime_error(text); }
class Events final : public IEventList {
public:
 Event event{};bool present=false;
 tresult PLUGIN_API queryInterface(const TUID iid,void** obj) override {
  if(std::memcmp(iid,IEventList_iid,16)==0 || std::memcmp(iid,FUnknown_iid,16)==0) { *obj=this;return kResultOk; }
  *obj=nullptr;return kNoInterface;
 }
 uint32 PLUGIN_API addRef() override { return 1; }
 uint32 PLUGIN_API release() override { return 1; }
 int32 PLUGIN_API getEventCount() override { return present?1:0; }
 tresult PLUGIN_API getEvent(int32 index,Event& result) override { if(index!=0 || !present)return kInvalidArgument;result=event;return kResultOk; }
 tresult PLUGIN_API addEvent(Event&) override { return kNotImplemented; }
};
int main(int argc,char** argv) {
 try {
  require(argc==2,"Usage: CactuneVST3Smoke /path/to/CACTUNE.so");
  auto* module=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);
  if(!module)throw std::runtime_error(dlerror());
  auto entry=reinterpret_cast<bool(*)(void*)>(dlsym(module,"ModuleEntry"));
  auto exit=reinterpret_cast<bool(*)()>(dlsym(module,"ModuleExit"));
  auto factoryFunction=reinterpret_cast<IPluginFactory*(*)()>(dlsym(module,"GetPluginFactory"));
  require(entry && exit && factoryFunction,"VST3 module exports");require(entry(module),"ModuleEntry");
  auto* factory=factoryFunction();require(factory!=nullptr,"factory exists");
  IComponent* component=nullptr;
  for(int i=0;i<factory->countClasses();++i) {
   PClassInfo info{};factory->getClassInfo(i,&info);
   if(std::strcmp(info.category,kVstAudioEffectClass)==0) {
    require(factory->createInstance(info.cid,IComponent_iid,reinterpret_cast<void**>(&component))==kResultOk,"create component");break;
   }
  }
  require(component!=nullptr,"audio component found");require(component->initialize(nullptr)==kResultOk,"component initialize");
  require(component->getBusCount(kAudio,kInput)==0,"synth has no audio input");
  require(component->getBusCount(kEvent,kInput)>0,"synth has MIDI input");
  IAudioProcessor* processor=nullptr;
  require(component->queryInterface(IAudioProcessor_iid,reinterpret_cast<void**>(&processor))==kResultOk,"audio processor interface");
  double energy=0;
  for(double rate:{44100.,48000.,96000.}) for(int size:{64,128,256,512,1024}) {
   ProcessSetup setup{kOffline,kSample32,size,rate};
   require(processor->setupProcessing(setup)==kResultOk,"setup processing");
   component->activateBus(kAudio,kOutput,0,true);component->activateBus(kEvent,kInput,0,true);
   require(component->setActive(true)==kResultOk,"activate component");processor->setProcessing(true);
   std::array<float,1024> left{},right{};float* channels[]={left.data(),right.data()};
   AudioBusBuffers output;output.numChannels=2;output.channelBuffers32=channels;
   ProcessData data{};data.processMode=kOffline;data.symbolicSampleSize=kSample32;data.numSamples=size;data.numOutputs=1;data.outputs=&output;
   Events events;data.inputEvents=&events;events.present=true;
   events.event.busIndex=0;events.event.sampleOffset=0;events.event.type=Event::kNoteOnEvent;
   events.event.noteOn.channel=0;events.event.noteOn.pitch=60;events.event.noteOn.velocity=.8f;events.event.noteOn.noteId=1;
   double sound=0;
   for(int block=0;block<int(rate*.4/size)+1;++block) {
    require(processor->process(data)==kResultOk,"process note");events.present=false;
    for(int n=0;n<size;++n) {require(std::isfinite(left[n])&&std::abs(left[n])<=1,"finite bounded VST3 audio");sound+=left[n]*left[n];}
   }
   require(sound>1e-6,"VST3 note produces sound");energy+=sound;
   events.present=true;events.event.type=Event::kNoteOffEvent;events.event.noteOff.channel=0;events.event.noteOff.pitch=60;events.event.noteOff.noteId=1;events.event.noteOff.velocity=0;
   for(int block=0;block<int(rate*1.5/size)+1;++block) {require(processor->process(data)==kResultOk,"process release");events.present=false;}
   for(int n=0;n<size;++n)require(std::abs(left[n])<1e-6,"VST3 release reaches silence");
   processor->setProcessing(false);component->setActive(false);
  }
  processor->release();component->terminate();component->release();factory->release();exit();dlclose(module);
  std::cout<<"PASS: native VST3 load, MIDI, render and silence at 15 rate/buffer combinations; energy "<<energy<<"\n";
  return 0;
 } catch(const std::exception& e) { std::cerr<<"FAIL: "<<e.what()<<"\n";return 1; }
}
