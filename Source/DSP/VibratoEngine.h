#pragma once
#include "VocalOscillator.h"
namespace cactune {
class VibratoEngine {
 double phase=0,elapsed=0,signal=0;
public:
 void reset() { phase=elapsed=signal=0; }
 // Result in semitones, smoothly introduced after the requested delay.
 double next(double rate,double cents,double delayMs,double sampleRate) {
  elapsed+=1/sampleRate;phase+=rate/sampleRate;if(phase>=1)phase-=1;
  signal=std::sin(2*pi*phase)*std::clamp((elapsed-delayMs*.001)/.2,0.0,1.0);
  return signal*cents*.01;
 }
 double motion() const { return signal; }
};
}
