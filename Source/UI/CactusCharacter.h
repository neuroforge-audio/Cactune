#pragma once
#include "../PluginProcessor.h"
#include "CactusAnimator.h"

class CactusCharacter : public juce::Component, public juce::SettableTooltipClient, private juce::Timer {
public:
 explicit CactusCharacter(CactuneAudioProcessor&);
 ~CactusCharacter() override { finishGesture(); }
 void paint(juce::Graphics&) override;
 void mouseDown(const juce::MouseEvent&) override;
 void mouseDrag(const juce::MouseEvent&) override;
 void mouseMove(const juce::MouseEvent&) override;
 void mouseExit(const juce::MouseEvent&) override { hovered=-1;repaint(); }
 void mouseUp(const juce::MouseEvent&) override;
 void mouseDoubleClick(const juce::MouseEvent&) override;
private:
 enum Layer { torso, sombrero, maracaArm, raisedArm, flowerpot, singingMouth, microphone, eyelids, layerCount };
 CactuneAudioProcessor& processor;
 CactusAnimator animator;
 std::array<juce::Image,layerCount> layers;
 juce::Image background;
 int mode=-1, second=-1, hovered=-1;
 float initial=0,startY=0;
 juce::AffineTransform stageTransform() const;
 juce::AffineTransform bodyTransform() const;
 juce::Point<float> logical(juce::Point<float> p) const { return p.transformedBy(stageTransform().inverted()); }
 juce::Point<float> bodyPoint(juce::Point<float> p) const { return p.transformedBy(bodyTransform().inverted()); }
 float value(int p) const { return processor.state.getRawParameterValue(cactune::specs[p].id)->load(); }
 void drawLayer(juce::Graphics&,Layer,juce::Rectangle<float>,float angle=0,juce::Point<float> pivot={});
 int controlAt(juce::Point<float>) const;
 void finishGesture();
 void timerCallback() override;
};
