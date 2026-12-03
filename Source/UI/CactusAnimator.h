#pragma once
#include <algorithm>
#include <array>
#include <cmath>

// All springs run on the message thread. The audio engine only publishes atomics.
struct CactusAnimator {
 float time=0, mouth=0, sway=0, velocity=0, energy=0;
 float notePulse=0, hatAngle=0, hatVelocity=0, previousEnvelope=0;
 std::array<float,3> spines{},spineVelocity{};
 void tick(float envelope,float motion,int voices) {
  time+=1.f/40;
  if(envelope>previousEnvelope+.08f)notePulse=std::max(notePulse,envelope);
  previousEnvelope=envelope;
  mouth+=(envelope-mouth)*(envelope>mouth?.35f:.17f);
  energy+=(voices/8.f-energy)*.12f;
  notePulse*=.86f;
  float target=motion+std::sin(time*1.7f)*.035f;
  velocity+=(target-sway)*.09f;velocity*=.75f;sway+=velocity;
  float hatTarget=-sway*.045f-notePulse*.035f;
  hatVelocity+=(hatTarget-hatAngle)*.19f;hatVelocity*=.74f;hatAngle+=hatVelocity;
 }
 void updateSpines(std::array<float,3> target) {
  for(int i=0;i<3;++i) { spineVelocity[i]+=(target[i]-spines[i])*.25f;spineVelocity[i]*=.72f;spines[i]+=spineVelocity[i]; }
 }
 bool blink() const { return std::fmod(time,4.1f)>.02f && std::fmod(time,4.1f)<.14f; }
 float maracaAngle() const { return std::sin(time*(8+energy*14))*mouth*.075f+notePulse*.12f; }
 float armAngle() const { return -mouth*.035f+std::sin(time*2.8f)*(.012f+energy*.025f); }
};
