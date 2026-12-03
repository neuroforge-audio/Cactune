#include "CactusCharacter.h"
#if __has_include(<CactuneArtwork.h>)
#include <CactuneArtwork.h>
#else
#include <BinaryData.h>
#endif
using namespace cactune;
namespace {
const juce::Rectangle<float> scene{0,0,600,466};
const juce::Rectangle<float> body{165,105,235,245};
const juce::Rectangle<float> potArea{235,335,108,80};
const juce::Rectangle<float> mouthArea{255,160,104,134};
const juce::Rectangle<float> waterArea{521,14,62,58};
const std::array<juce::Point<float>,3> spinePoints{{{187,210},{387,292},{203,324}}};
const std::array<int,3> spineParams{{brightness,spineDrive,spectralTilt}};

// Crop the atlas at runtime on the UI thread. The PNG pixels are never modified.
juce::Image atlasCell(const juce::Image& atlas,int index) {
 int col=index%4,row=index/4;
 int x=col*atlas.getWidth()/4,y=row*atlas.getHeight()/2;
 int width=(col+1)*atlas.getWidth()/4-x,height=(row+1)*atlas.getHeight()/2-y;
 auto cell=atlas.getClippedImage({x,y,width,height});
 juce::Image::BitmapData pixels(cell,juce::Image::BitmapData::readOnly);
 int left=width,top=height,right=-1,bottom=-1;
 for(int yy=0;yy<height;++yy)for(int xx=0;xx<width;++xx)
  if(pixels.getPixelColour(xx,yy).getAlpha()>32) {
   left=std::min(left,xx);right=std::max(right,xx);top=std::min(top,yy);bottom=std::max(bottom,yy);
  }
 return right<left?juce::Image{}:cell.getClippedImage({left,top,right-left+1,bottom-top+1});
}
float morph(const std::array<float,5>& table,float position) {
 position=juce::jlimit(0.f,4.f,position);int i=std::min(3,int(position));float t=position-i;
 return table[size_t(i)]*(1-t)+table[size_t(i+1)]*t;
}
}
CactusCharacter::CactusCharacter(CactuneAudioProcessor& p):processor(p) {
 auto atlas=juce::ImageFileFormat::loadFrom(CactuneArtwork::cactussingercutouts_png,CactuneArtwork::cactussingercutouts_pngSize);
 background=juce::ImageFileFormat::loadFrom(CactuneArtwork::desertstage_png,CactuneArtwork::desertstage_pngSize);
 for(int i=0;i<layerCount;++i) { layers[size_t(i)]=atlasCell(atlas,i);jassert(layers[size_t(i)].isValid()); }
 animator.mouth=processor.envelope.load();
 animator.spines={value(brightness),value(spineDrive),value(spectralTilt)};
 setTooltip("Drag the mouth to sing vowels. Pull a spine, sway the body or turn the pot.");
 startTimerHz(40);
}
juce::AffineTransform CactusCharacter::stageTransform() const {
 float scale=std::max(.001f,std::min(getWidth()/600.f,getHeight()/500.f));
 return juce::AffineTransform::scale(scale).translated((getWidth()-600*scale)*.5f,(getHeight()-500*scale)*.5f);
}
juce::AffineTransform CactusCharacter::bodyTransform() const {
 float stretch=processor.pitchBend.load()*.055f+animator.mouth*.018f;
 float breathe=std::sin(animator.time*1.8f)*.003f;
 auto transform=juce::AffineTransform::translation(-289,-343)
  .scaled(1-stretch*.35f,1+stretch+breathe)
  .rotated(animator.sway*.07f)
  .translated(289,343-animator.notePulse*4);
 // Keep the crown inside the stage at extreme bend and vibrato settings.
 float top=juce::Rectangle<float>(145,18,260,120).transformedBy(transform).getY();
 return transform.translated(0,std::max(0.f,7-top));
}
void CactusCharacter::drawLayer(juce::Graphics& g,Layer layer,juce::Rectangle<float> bounds,float angle,juce::Point<float> pivot) {
 g.saveState();
 g.setOpacity(1.f);
 if(angle!=0)g.addTransform(juce::AffineTransform::rotation(angle,pivot.x,pivot.y));
 g.drawImage(layers[size_t(layer)],bounds,juce::RectanglePlacement::stretchToFit);
 g.restoreState();
}
void CactusCharacter::paint(juce::Graphics& g) {
 g.addTransform(stageTransform());
 g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
 g.saveState();
 juce::Path clip;clip.addRoundedRectangle(scene,18);g.reduceClipRegion(clip);
 g.drawImage(background,scene,juce::RectanglePlacement::fillDestination);
 // Soft contact shadows keep the pot planted while the upper body performs.
 for(int i=8;i>0;--i) {
  g.setColour(juce::Colour(0xff6b3b1e).withAlpha(.018f));
  g.fillEllipse(207.f-i*4,408.f-i*1.2f,181.f+i*8,14.f+i*2.4f);
 }
 drawLayer(g,flowerpot,potArea, std::sin(animator.time*9)*animator.mouth*value(potResonance)*.008f,{289,410});
 g.saveState();g.addTransform(bodyTransform());
 drawLayer(g,maracaArm,{104,222,105,173},animator.maracaAngle(),{182,224});
 drawLayer(g,raisedArm,{365,151,173,120},animator.armAngle(),{377,260});
 // The brim sits behind the forehead instead of masking the face.
 // Rotate around the contact point on the head, not the centre of the brim.
 drawLayer(g,sombrero,{145,18,260,120},juce::jlimit(-.012f,.012f,animator.hatAngle),{304,110});
 drawLayer(g,torso,body);
 float vowel=value(vowelPosition);
 float mw=morph({94,103,73,88,70},vowel);
 float mh=8+animator.mouth*(.3f+.7f*value(mouthOpen))*172*morph({1,.72f,.6f,.95f,.78f},vowel);
 juce::Point<float> centre{306+(vowel-2)*2.5f,227};
 drawLayer(g,singingMouth,{centre.x-mw*.5f,centre.y-mh*.5f,mw,mh});
 if(animator.blink())drawLayer(g,eyelids,{290,130,41,19});
 for(int i=0;i<3;++i) {
  auto p=spinePoints[size_t(i)];float direction=i==1?1.f:-1.f;
  float length=9+animator.spines[size_t(i)]*13;
  g.setColour(juce::Colour(0xfff7db8e));
  for(int k=-1;k<=1;++k)g.drawLine(p.x,p.y,p.x+direction*length,p.y+k*5.f,2.1f);
  if(hovered==spineParams[size_t(i)] || mode==spineParams[size_t(i)]) {
   g.setColour(juce::Colour(0xffffe6a7).withAlpha(.8f));g.drawEllipse(p.x-16,p.y-16,32,32,1.2f);
  }
 }
 g.restoreState();
 // The microphone stays in world space: the singer leans towards it.
 drawLayer(g,microphone,{373,138,95,319});
 if(hovered==potResonance || mode==potResonance) {
  float angle=-2.4f+value(potResonance)*4.8f;
  g.setColour(juce::Colour(0xffffe2ab).withAlpha(.8f));g.drawEllipse(275,369,28,28,1.5f);
  g.drawLine(289,383,289+std::sin(angle)*10,383-std::cos(angle)*10,2);
 }
 // Compact watering control; its amount remains independent of the animation.
 g.setColour(juce::Colour(0xff273b4b).withAlpha(.45f));g.fillRoundedRectangle(waterArea,10);
 g.setColour(juce::Colour(0xffb5e6ef));g.fillRoundedRectangle(544,27,22,18,4);g.drawEllipse(562,27,12,16,2);
 juce::Path spout;spout.startNewSubPath(545,32);spout.lineTo(530,26);spout.lineTo(527,31);spout.lineTo(545,42);spout.closeSubPath();g.fillPath(spout);
 g.setFont(juce::FontOptions(9,juce::Font::bold));g.drawText("WATER",527,50,50,15,juce::Justification::centred);
 if(value(waterAmount)>.01f) {
  g.setColour(juce::Colour(0xffb6edff).withAlpha(.85f));
  for(int i=0;i<8;++i) {float t=std::fmod(animator.time*1.3f+i*.13f,1.f);g.fillEllipse(527-107*t+i%2*7,36+100*t*t,3,6);}
 }
 static const char* vowels[]={"A","E","I","O","U"};
 g.setColour(juce::Colour(0xff273b4b).withAlpha(.45f));g.fillRoundedRectangle(16,16,87,30,9);
 g.setColour(juce::Colours::white);g.setFont(juce::FontOptions(10));g.drawText("VOWEL",25,23,41,14,juce::Justification::left);
 g.setFont(juce::FontOptions(20,juce::Font::bold));g.drawText(vowels[juce::jlimit(0,4,int(std::round(vowel)))],69,18,24,25,juce::Justification::centred);
 g.restoreState();
 g.setColour(juce::Colours::white.withAlpha(.16f));g.strokePath(clip,juce::PathStrokeType(1));
 g.setFont(juce::FontOptions(11));g.setColour(juce::Colour(0xffaab7d0));
 g.drawText("MOUTH / VOWELS     SPINES / TIMBRE     BODY / VIBRATO",0,475,600,19,juce::Justification::centred);
}
int CactusCharacter::controlAt(juce::Point<float> p) const {
 if(waterArea.contains(p))return waterAmount;
 if(potArea.contains(p))return potResonance;
 p=bodyPoint(p);
 for(int i=0;i<3;++i)if(p.getDistanceFrom(spinePoints[size_t(i)])<21)return spineParams[size_t(i)];
 if(mouthArea.contains(p))return vowelPosition;
 if(body.contains(p) || juce::Rectangle<float>(104,222,105,173).contains(p)
    || juce::Rectangle<float>(365,151,173,120).contains(p))return vibratoDepth;
 return -1;
}
void CactusCharacter::mouseMove(const juce::MouseEvent& e) {
 hovered=controlAt(logical(e.position));
 setMouseCursor(hovered<0?juce::MouseCursor::NormalCursor:juce::MouseCursor::PointingHandCursor);
 if(hovered==vowelPosition)setTooltip("Mouth: drag left/right for A E I O U, up/down for opening. Double-click resets.");
 else if(hovered==potResonance)setTooltip("Pot: up/down resonance, left/right mix. Shift-drag changes frequency.");
 else if(hovered==waterAmount)setTooltip("Hold to water: softer vibrato, longer glide and smoother vowels.");
 else if(hovered>=0)setTooltip(juce::String(specs[hovered].name)+": drag the character to change the sound.");
 else setTooltip({});
 repaint();
}
void CactusCharacter::finishGesture() {
 if(mode>=0)processor.state.getParameter(specs[mode].id)->endChangeGesture();
 if(second>=0)processor.state.getParameter(specs[second].id)->endChangeGesture();
 mode=second=-1;
}
void CactusCharacter::mouseDown(const juce::MouseEvent& e) {
 finishGesture();auto p=logical(e.position);mode=controlAt(p);
 if(mode==vowelPosition)second=mouthOpen;
 if(mode==potResonance)second=e.mods.isShiftDown()?potFrequency:potMix;
 if(mode!=potResonance && mode!=waterAmount)p=bodyPoint(p);
 startY=p.y;
 if(mode>=0) { initial=mode==waterAmount?1.f:value(mode);processor.state.getParameter(specs[mode].id)->beginChangeGesture(); }
 if(second>=0)processor.state.getParameter(specs[second].id)->beginChangeGesture();
 mouseDrag(e);
}
void CactusCharacter::mouseDrag(const juce::MouseEvent& e) {
 if(mode<0)return;auto p=logical(e.position);
 if(mode!=potResonance && mode!=waterAmount)p=bodyPoint(p);
 if(mode==vowelPosition) {
  processor.setParameter(mode,juce::jlimit(0.f,4.f,(p.x-mouthArea.getX())/mouthArea.getWidth()*4),false);
  processor.setParameter(second,juce::jlimit(0.f,1.f,(mouthArea.getBottom()-p.y)/mouthArea.getHeight()),false);
 } else if(mode==vibratoDepth)processor.setParameter(mode,juce::jlimit(0.f,200.f,std::abs(p.x-289)*1.5f),false);
 else {
  auto s=specs[mode];processor.setParameter(mode,juce::jlimit(s.min,s.max,initial+(startY-p.y)*(s.max-s.min)/140),false);
  if(second>=0) {auto t=specs[second];processor.setParameter(second,juce::jlimit(t.min,t.max,t.min+(p.x-potArea.getX())/potArea.getWidth()*(t.max-t.min)),false);}
 }
}
void CactusCharacter::mouseUp(const juce::MouseEvent&) {
 if(mode==waterAmount)processor.setParameter(mode,0,false);
 finishGesture();
}
void CactusCharacter::mouseDoubleClick(const juce::MouseEvent& e) {
 if(!mouthArea.contains(bodyPoint(logical(e.position))))return;
 finishGesture();processor.setParameter(vowelPosition,0);processor.setParameter(mouthOpen,.75f);
}
void CactusCharacter::timerCallback() {
 animator.tick(processor.envelope.load(),processor.vibratoMotion.load(),processor.activeVoices.load());
 animator.updateSpines({value(brightness),value(spineDrive),value(spectralTilt)});
 repaint();
}
