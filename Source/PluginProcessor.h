#pragma once
#include <JuceHeader.h>
#include "DSP/CactuneEngine.h"
class CactuneAudioProcessor : public juce::AudioProcessor {
public:
 CactuneAudioProcessor();
 ~CactuneAudioProcessor() override = default;
 void prepareToPlay(double,int) override;
 void releaseResources() override {}
 bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainInputChannelSet().isDisabled() && (l.getMainOutputChannelSet()==juce::AudioChannelSet::stereo() || l.getMainOutputChannelSet()==juce::AudioChannelSet::mono()); }
 void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
 juce::AudioProcessorEditor* createEditor() override;
 bool hasEditor() const override { return true; }
 const juce::String getName() const override { return "CACTUNE"; }
 bool acceptsMidi() const override { return true; }
 bool producesMidi() const override { return false; }
 bool isMidiEffect() const override { return false; }
 double getTailLengthSeconds() const override { return 6; }
 int getNumPrograms() override { return 1; }
 int getCurrentProgram() override { return 0; }
 void setCurrentProgram(int) override {}
 const juce::String getProgramName(int) override { return "CACTUNE state"; }
 void changeProgramName(int,const juce::String&) override {}
 void getStateInformation(juce::MemoryBlock&) override;
 void setStateInformation(const void*,int) override;
 juce::AudioProcessorValueTreeState state;
 std::atomic<float> level{0}, envelope{0}, pitchBend{0}, vibratoMotion{0};
 std::atomic<int> activeVoices{0};
 std::atomic<unsigned> midiActivity{0};
 std::atomic<bool> panicRequested{false};
 void queueNote(int note,float velocity,bool on);
 void setParameter(int index,float value,bool gesture=true);
private:
 cactune::CactuneEngine engine;
 std::array<std::atomic<float>*,cactune::count> parameters{};
 struct NoteEvent { int note; float velocity; bool on; };
 juce::AbstractFifo queue{256};
 std::array<NoteEvent,256> events{};
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CactuneAudioProcessor)
};
