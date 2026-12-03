#pragma once
#include "PluginProcessor.h"
#include "UI/CactusCharacter.h"
#include "UI/CactuneLookAndFeel.h"
#include "Presets/PresetManager.h"
class CactuneAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer, private juce::MidiKeyboardState::Listener {
public:
 explicit CactuneAudioProcessorEditor(CactuneAudioProcessor&);
 ~CactuneAudioProcessorEditor() override;
 void paint(juce::Graphics&) override;
 void resized() override;
 bool keyPressed(const juce::KeyPress&) override;
 bool keyStateChanged(bool) override;
 void focusLost(FocusChangeType) override;
 void focusOfChildComponentChanged(FocusChangeType) override;
 void visibilityChanged() override;
private:
 CactuneAudioProcessor& processor;
 CactuneLookAndFeel theme;
 CactusCharacter cactus;
 juce::TooltipWindow tooltips{this,700};
 juce::MidiKeyboardState keyboardState;
 juce::MidiKeyboardComponent keyboard{keyboardState,juce::MidiKeyboardComponent::horizontalKeyboard};
 std::array<std::unique_ptr<juce::Slider>,cactune::count> sliders;
 std::array<juce::Label,cactune::count> labels;
 std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>,cactune::count> attachments;
 juce::ComboBox presets,mode,glide;
 std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAttachment,glideAttachment;
 juce::TextButton previous{"<"},next{">"},save{"Save"},load{"Load"},panic{"PANIC"};
 juce::Label status;
 std::unique_ptr<juce::FileChooser> chooser;
 float meter=0; unsigned lastMidi=0; int flash=0;
 void timerCallback() override;
 void handleNoteOn(juce::MidiKeyboardState*,int,int note,float v) override { processor.queueNote(note,v,true); }
 void handleNoteOff(juce::MidiKeyboardState*,int,int note,float) override { processor.queueNote(note,0,false); }
 void selectRelative(int delta);
 void chooseFile(bool saving);
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CactuneAudioProcessorEditor)
};
