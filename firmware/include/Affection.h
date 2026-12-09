#pragma once
#include <stdint.h>
namespace forest {
struct Affection {
  enum class Phase { Off, Cuddle, Heart };
  Phase phase=Phase::Off;
  uint32_t elapsed=0, wait=6000;
  bool eggSceneComplete=false;
  bool active() const {return phase!=Phase::Off;}
  int frame() const {return phase==Phase::Heart ? 2+(elapsed/700)%2 : (elapsed/1100)%3;}
  void cancel() {phase=Phase::Off;elapsed=0;wait=15000;}
  void step(uint32_t dt,bool partner,bool available,bool eggMilestone) {
    if(!partner) {*this=Affection{};return;}
    if(!available) {if(active()) cancel();return;}
    if(eggMilestone && !eggSceneComplete && phase!=Phase::Heart) {phase=Phase::Heart;elapsed=0;}
    if(active()) {
      elapsed+=dt;
      if(elapsed>=(phase==Phase::Heart ? 8000u : 6000u)) {
        if(phase==Phase::Heart) eggSceneComplete=true;
        phase=Phase::Off;elapsed=0;wait=28000;
      }
    } else if(dt>=wait && !eggSceneComplete) {phase=Phase::Cuddle;elapsed=0;}
    else wait=dt>=wait ? 0 : wait-dt;
  }
};
}
