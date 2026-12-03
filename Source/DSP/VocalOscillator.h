#pragma once
#include <cmath>
#include <algorithm>
namespace cactune {
inline constexpr double pi=3.14159265358979323846;
inline double midiFrequency(double note) { return 440.0*std::exp2((note-69.0)/12.0); }
inline double bendSemitones(int wheel, double range) { return (wheel-8192)/8192.0*range; }
class VocalOscillator {
 double phase=0, triangle=0;
 static double blep(double t,double dt) {
  if(t<dt) { t/=dt; return t+t-t*t-1; }
  if(t>1-dt) { t=(t-1)/dt; return t*t+t+t+1; } return 0;
 }
public:
 void reset() { phase=triangle=0; }
 float next(double frequency,double sampleRate,float blend) {
  double dt=std::clamp(frequency/sampleRate,0.000001,0.45);
  double saw=2*phase-1-blep(phase,dt);
  double shifted=std::fmod(phase+.5,1.0);
  double pulse=(phase<.5?1.0:-1.0)+blep(phase,dt)-blep(shifted,dt);
  // Leaky integration of a band-limited square; bounded at all pitches.
  triangle=(triangle+4*dt*pulse)*(1-dt);
  double glottal=.65*saw+.35*std::sin(2*pi*phase);
  double waves[]={saw,pulse,triangle,glottal};
  int a=std::clamp(int(blend),0,2); double mix=std::clamp(double(blend)-a,0.0,1.0);
  phase+=dt; if(phase>=1) phase-=1;
  return float(waves[a]+(waves[a+1]-waves[a])*mix);
 }
};
}
