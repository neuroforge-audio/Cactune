#pragma once
#include <algorithm>
namespace cactune {
class GlideEngine {
 double current=60, destination=60;
public:
 void reset(double note) { current=destination=note; }
 void target(double note) { destination=note; }
 double next(double milliseconds,double sampleRate) {
  if(milliseconds<.1)current=destination;
  else current+=(destination-current)*std::min(1.0,6.9078/(milliseconds*.001*sampleRate));
  return current;
 }
};
}
