#include "PluginEditor.h"
using namespace cactune;
CactuneAudioProcessorEditor::CactuneAudioProcessorEditor(CactuneAudioProcessor& p)
 :AudioProcessorEditor(p),processor(p),cactus(p) {
 setLookAndFeel(&theme); setOpaque(true); setWantsKeyboardFocus(true); addAndMakeVisible(cactus);
 for(int i=0;i<count;++i) {
  if(i==polyphonyMode || i==glideMode)continue;
  sliders[i]=std::make_unique<juce::Slider>();auto& s=*sliders[i];
  s.setSliderStyle(juce::Slider::LinearHorizontal);s.setTextBoxStyle(juce::Slider::TextBoxRight,false,58,22);
  s.setNumDecimalPlacesToDisplay(specs[i].max>10?1:2);s.setTextValueSuffix(juce::String(" ")+specs[i].unit);
  s.setTooltip(juce::String(specs[i].name)+" / automatable");addAndMakeVisible(s);
  labels[i].setText(specs[i].name,juce::dontSendNotification);labels[i].setFont(juce::FontOptions(11));labels[i].setColour(juce::Label::textColourId,juce::Colour(0xffb4c0d9));addAndMakeVisible(labels[i]);
  attachments[i]=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.state,specs[i].id,s);
  s.textFromValueFunction=[i](double v) { return juce::String(v,i==masterGain?1:specs[i].max>10?0:2); };
  s.valueFromTextFunction=[](const juce::String& text) { return text.getDoubleValue(); };
  s.updateText();
 }
 for(auto* c:{&presets,&mode,&glide})addAndMakeVisible(*c);
 presets.addItemList(PresetManager::names(),1);presets.setTextWhenNothingSelected("Current sound / edited");
 presets.onChange=[this] { if(presets.getSelectedItemIndex()>=0)PresetManager::loadFactory(processor,presets.getSelectedItemIndex()); };
 mode.addItemList({"Poly / 8 voices","Mono / last note"},1);glide.addItemList({"Glide / Always","Glide / Legato"},1);
 modeAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.state,"polyphonyMode",mode);
 glideAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.state,"glideMode",glide);
 for(auto* b:{&previous,&next,&save,&load,&panic})addAndMakeVisible(*b);
 previous.onClick=[this]{selectRelative(-1);};next.onClick=[this]{selectRelative(1);};
 save.onClick=[this]{chooseFile(true);};load.onClick=[this]{chooseFile(false);};panic.onClick=[this]{processor.panicRequested=true;keyboardState.allNotesOff(0);};
 addAndMakeVisible(keyboard);keyboardState.addListener(this);keyboard.setAvailableRange(36,96);keyboard.setLowestVisibleKey(36);keyboard.setKeyWidth(23);keyboard.setWantsKeyboardFocus(true);keyboard.setKeyPressBaseOctave(5);
 keyboard.setTitle("Computer keyboard: A S D F G H J K; sharps: W E T Y U O P. Click CACTUNE to focus.");
 status.setFont(juce::FontOptions(12));status.setColour(juce::Label::textColourId,juce::Colour(0xffaab8d6));addAndMakeVisible(status);
 setResizable(true,true);setResizeLimits(1000,700,1650,1050);setSize(1100,700);timerCallback();startTimerHz(30);
}
CactuneAudioProcessorEditor::~CactuneAudioProcessorEditor() {
 stopTimer();keyboardState.allNotesOff(0);keyboardState.removeListener(this);setLookAndFeel(nullptr);
}
void CactuneAudioProcessorEditor::selectRelative(int d) { int n=presets.getNumItems();presets.setSelectedItemIndex((std::max(0,presets.getSelectedItemIndex())+d+n)%n); }
void CactuneAudioProcessorEditor::chooseFile(bool saving) {
 auto dir=juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
 chooser=std::make_unique<juce::FileChooser>(saving?"Save CACTUNE preset":"Load CACTUNE preset",dir.getChildFile("My Cactus.cactune"),"*.cactune");
 auto flags=juce::FileBrowserComponent::canSelectFiles | (saving ? juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::warnAboutOverwriting : juce::FileBrowserComponent::openMode);
 chooser->launchAsync(flags,[safe=juce::Component::SafePointer<CactuneAudioProcessorEditor>(this),saving](const juce::FileChooser& fc) {
  if(!safe)return;auto file=fc.getResult();if(file==juce::File{})return;if(saving)file=file.withFileExtension(".cactune");
  bool ok=saving?PresetManager::save(safe->processor,file):PresetManager::load(safe->processor,file);
  safe->status.setText(ok?"Preset ready: "+file.getFileName():"Preset could not be read / written",juce::dontSendNotification);
  if(!ok)juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,"CACTUNE preset","The preset could not be read or written. Check its format and file permissions.");
  if(ok && !saving) { safe->presets.setSelectedId(0,juce::dontSendNotification);safe->presets.setText(file.getFileNameWithoutExtension(),juce::dontSendNotification); }
 });
}
void CactuneAudioProcessorEditor::timerCallback() {
 meter=std::max(processor.level.load(),meter*.86f);auto activity=processor.midiActivity.load();
 if(activity!=lastMidi)flash=6;else if(flash>0)--flash;lastMidi=activity;
 status.setText(juce::String(processor.activeVoices.load())+" / 8 voices     |     "+juce::String(juce::Decibels::gainToDecibels(meter,-90.f),1)+" dBFS",juce::dontSendNotification);repaint();
}
void CactuneAudioProcessorEditor::paint(juce::Graphics& g) {
 g.fillAll(juce::Colour(0xff0b1020));float w=float(getWidth()),h=float(getHeight()),split=w*.58f;
 g.setColour(juce::Colour(0xff131b30));g.fillRoundedRectangle(split,84,w-split-18,h-193,16);
 g.setColour(juce::Colour(0xff69d36e));g.setFont(juce::FontOptions(30,juce::Font::bold));g.drawText("CACTUNE",25,14,200,36,juce::Justification::left);
 g.setColour(juce::Colour(0xff9daac9));g.setFont(juce::FontOptions(11));g.drawText("THE PRICKLY VOCAL SYNTHESIZER",27,50,270,18,juce::Justification::left);
 g.setColour(flash>0?juce::Colour(0xff69d36e):juce::Colour(0xff35405a));g.fillEllipse(w-47,32,9,9);
 g.setColour(juce::Colour(0xffa855f7));g.setFont(juce::FontOptions(11,juce::Font::bold));
 auto rowH=(h-303)/13.f;
 const char* section[]={"VOICE","PERFORMANCE","ENVELOPE","CHARACTER","MASTER"};
 int rows[]={0,4,7,9,12};
 for(int i=0;i<5;++i)g.drawText(section[i],int(split+16),int(90+rows[i]*rowH+i*17),200,15,juce::Justification::left);
 g.setColour(juce::Colour(0xff29334a));g.fillRoundedRectangle(w-212,h-37,190,7,3);
 g.setColour(juce::Colour(0xff69d36e));g.fillRoundedRectangle(w-212,h-37,190*juce::jlimit(0.f,1.f,meter*2),7,3);
}
void CactuneAudioProcessorEditor::resized() {
 int w=getWidth(),h=getHeight(),x=int(w*.58f)+16, panel=w-x-32;
 cactus.setBounds(15,82,int(w*.58f)-30,h-190);
 int px=std::max(300,w-555);previous.setBounds(px,23,30,30);presets.setBounds(px+36,23,200,30);next.setBounds(px+242,23,30,30);save.setBounds(px+279,23,60,30);load.setBounds(px+345,23,60,30);
 keyboard.setBounds(25,h-91,w-50,48);keyboard.setKeyWidth((w-52)/36.f);keyboard.setLowestVisibleKey(36);status.setBounds(25,h-37,450,25);
 float rh=(h-303)/13.f;int half=panel/2;
 auto rowY=[&](int row) { int group=row>=12?4:row>=9?3:row>=7?2:row>=4?1:0;return int(107+row*rh+group*17); };
 auto place=[&](int p,int row,int col) { int yy=rowY(row);labels[p].setBounds(x+col*half,yy,half-6,12);sliders[p]->setBounds(x+col*half,yy+11,half-7,int(rh)-10); };
 place(voiceType,0,0);place(vowelPosition,0,1);
 place(mouthOpen,1,0);place(brightness,1,1);
 place(nasalAmount,2,0);place(formantWidth,2,1);
 place(spectralTilt,3,0);place(pitchBendRange,3,1);
 place(vibratoRate,4,0);place(vibratoDepth,4,1);
 place(vibratoDelay,5,0);place(glideTime,5,1);
 mode.setBounds(x,rowY(6)+3,half-8,25);glide.setBounds(x+half,rowY(6)+3,half-8,25);
 place(attack,7,0);place(decay,7,1);place(sustain,8,0);place(release,8,1);
 place(potResonance,9,0);place(potFrequency,9,1);
 place(potMix,10,0);place(spineDrive,10,1);
 place(waterAmount,11,0);place(masterGain,12,0);
 panic.setBounds(x+half,rowY(12)+4,half-8,26);
}

// JUCE bubbles unused key events from controls to the editor. Leave text editing alone.
bool CactuneAudioProcessorEditor::keyPressed(const juce::KeyPress& key) {
 if(dynamic_cast<juce::TextEditor*>(getCurrentlyFocusedComponent()))return false;
 return keyboard.keyPressed(key);
}
bool CactuneAudioProcessorEditor::keyStateChanged(bool down) {
 if(dynamic_cast<juce::TextEditor*>(getCurrentlyFocusedComponent()))return false;
 return keyboard.keyStateChanged(down);
}
void CactuneAudioProcessorEditor::focusLost(FocusChangeType cause) {
 keyboard.focusLost(cause);
}
void CactuneAudioProcessorEditor::focusOfChildComponentChanged(FocusChangeType cause) {
 if(!hasKeyboardFocus(true) || dynamic_cast<juce::TextEditor*>(getCurrentlyFocusedComponent()))
  keyboard.focusLost(cause);
}
void CactuneAudioProcessorEditor::visibilityChanged() {
 if(isShowing())grabKeyboardFocus();
}
