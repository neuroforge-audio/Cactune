#pragma once
#include <JuceHeader.h>
class CactuneLookAndFeel : public juce::LookAndFeel_V4 {
public:
 CactuneLookAndFeel() {
  setColour(juce::Slider::thumbColourId,juce::Colour(0xffa855f7));
  setColour(juce::Slider::trackColourId,juce::Colour(0xff69d36e));
  setColour(juce::Slider::backgroundColourId,juce::Colour(0xff303a54));
  setColour(juce::Slider::textBoxTextColourId,juce::Colour(0xffe5eaf5));
  setColour(juce::Slider::textBoxOutlineColourId,juce::Colours::transparentBlack);
  setColour(juce::TextButton::buttonColourId,juce::Colour(0xff262b46));
  setColour(juce::TextButton::textColourOffId,juce::Colour(0xffe5eaf5));
  setColour(juce::ComboBox::backgroundColourId,juce::Colour(0xff1b2239));
  setColour(juce::ComboBox::outlineColourId,juce::Colour(0xff404566));
  setColour(juce::PopupMenu::backgroundColourId,juce::Colour(0xff151c30));
 }
};
