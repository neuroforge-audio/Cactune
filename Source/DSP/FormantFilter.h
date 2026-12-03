#pragma once
#include "VocalOscillator.h"
#include <array>
namespace cactune {
inline std::array<double,3> vowelFrequencies(float position) {
 static constexpr double table[5][3]={{800,1150,2900},{500,1700,2500},{300,2200,3000},{500,900,2600},{350,800,2200}};
 position=std::clamp(position,0.f,4.f); int a=std::min(3,int(position)); double t=position-a;
 return {table[a][0]*(1-t)+table[a+1][0]*t,table[a][1]*(1-t)+table[a+1][1]*t,table[a][2]*(1-t)+table[a+1][2]*t};
}
// Topology-preserving state-variable bandpass, stable while coefficients change.
class Bandpass {
 double g=0,k=1,a=1,s1=0,s2=0;
public:
 void reset() { s1=s2=0; }
 void tune(double hz,double q,double sr) {
  g=std::tan(pi*std::clamp(hz,20.0,sr*.42)/sr);
  k=1/std::clamp(q,.5,30.0); a=1/(1+g*(g+k));
 }
 float next(float x) {
  double v1=a*(s1+g*(x-s2)), v2=s2+g*v1;
  s1=2*v1-s1; s2=2*v2-s2;
  return float(k*v1);
 }
};
class FormantFilter {
 std::array<Bandpass,3> bands;
 Bandpass nasal;
public:
 void reset() { for(auto& b:bands)b.reset(); nasal.reset(); }
 void tune(float vowel,float width,double sr) {
  auto f=vowelFrequencies(vowel);
  for(int i=0;i<3;++i) bands[i].tune(f[i],f[i]/((90+i*45)*width),sr);
  nasal.tune(1200,5,sr);
 }
 float next(float x,float opening,float nose) {
  float y=2.8f*(bands[0].next(x)+.7f*bands[1].next(x)+.45f*bands[2].next(x));
  float n=nasal.next(x);
  return x*(1-opening)*.32f + y*opening + nose*n*.7f;
 }
};
}
