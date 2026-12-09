#pragma once
#include <stdint.h>
#include <math.h>
#include <algorithm>
#include "LanternProgress.h"

namespace forest {
constexpr int WORLD_W = 1280, SCENE_H = 172, FRAME_W = 112, FRAME_H = 96;
constexpr float GROUND_Y = 146, PERCH_X = 505, PERCH_Y = 86;
enum class Stage : uint8_t { Tiny, Medium, Adult, Partner, Nest, Hatch };
struct Milestone { uint16_t naps, games, feeds, care; uint32_t seconds; };
inline Milestone goal(Stage s) {
  switch(s) {
    case Stage::Tiny: return {1,3,1,0,0};
    case Stage::Medium: return {3,12,6,6,600};
    case Stage::Adult: return {2,6,3,3,300};
    case Stage::Partner: return {1,3,2,3,180};
    case Stage::Nest: return {2,4,3,3,300};
    default: return {0,0,0,0,12};
  }
}
inline const char* stageName(Stage s) {
  const char* names[]={"Tiny owlet","Growing owlet","Adult owl","Owl companions","Our egg","Welcome, baby!"};
  return names[uint8_t(s)];
}
enum class Motion { Idle, Wave, Takeoff, Fly, Land, Sleep, Eat, Preen, Happy };
struct Game {
  float x=155, y=GROUND_Y, food=80, joy=85, rest=90;
  uint64_t playedMs=0;
  Stage stage=Stage::Tiny;
  uint32_t generation=1, stageMs=0, napMs=0;
  uint16_t naps=0, games=0, feeds=0, care=0;
  uint8_t nextGame=0, conversation=0;
  LanternProgress lantern;
  bool napComplete=false;
  uint32_t feedCooldown=0, careCooldown=0;
  uint32_t foodClock=0,joyClock=0,restClock=0;
  static void losePoints(float& value,uint32_t& clock,uint32_t dt,uint32_t interval) {
    uint64_t total=uint64_t(clock)+dt; value=clamp(value-float(total/interval),0,100); clock=uint32_t(total%interval);
  }
  // 0 = normal, 1 = hungry, 2 = bored, 3 = tired; lower need wins ties.
  int needMood() const {
    if(food<=35 && food<=joy && food<=rest)return 1;
    if(joy<=35 && joy<=rest)return 2;
    if(rest<=35)return 3;
    return 0;
  }
  static void increment(uint16_t& n) { if(n<65535) ++n; }
  void feed() { food=clamp(food+30,0,100); if(!feedCooldown) { increment(feeds); feedCooldown=30000; } }
  void tend() { joy=clamp(joy+10,0,100); if(!careCooldown) { increment(care); careCooldown=20000; } }
  void finishGame() { increment(games); joy=clamp(joy+35,0,100); }
  bool milestoneReady() const {
    auto m=goal(stage); return naps>=m.naps && games>=m.games && feeds>=m.feeds && care>=m.care && stageMs/1000>=m.seconds;
  }
  bool advance() {
    if(!milestoneReady()) return false;
    if(stage==Stage::Hatch) {
      uint32_t gen=generation==0xffffffffu ? generation : generation+1;
      uint8_t chat=conversation, play=nextGame;
      LanternProgress adventure=lantern;
      *this=Game{}; generation=gen; conversation=chat; nextGame=play;
      lantern=adventure;
    } else {
      stage=Stage(uint8_t(stage)+1); stageMs=0; naps=games=feeds=care=0;
      napMs=0; napComplete=false;
    }
    return true;
  }
  bool night=false, right=true, sleepAfter=false;
  Motion motion=Motion::Idle;
  uint32_t motionMs=0, flightMs=0;
  float fromX=155, fromY=GROUND_Y, toX=155, toY=GROUND_Y;
  static float clamp(float n,float lo,float hi) { return std::max(lo,std::min(hi,n)); }
  bool adult() const { return stage>=Stage::Adult; }
  int artAge() const { return stage==Stage::Tiny ? 0 : (stage==Stage::Medium ? 1 : 2); }
  bool moving() const { return motion==Motion::Takeoff || motion==Motion::Fly || motion==Motion::Land; }
  void action(Motion m) { if (!moving()) { motion=m; motionMs=0; } }
  void flyTo(float nx,float ny,bool sleep=false) {
    if (moving()) return;
    fromX=x; fromY=y; toX=clamp(nx,56,WORLD_W-56); toY=clamp(ny,PERCH_Y,GROUND_Y);
    right=toX>=x; sleepAfter=sleep; flightMs=uint32_t(1200+fabsf(toX-x)*12);
    motion=Motion::Takeoff; motionMs=0;
  }
  void stepChallenge(uint32_t dt) {
    playedMs+=dt;
    stageMs=uint32_t(std::min(uint64_t(0xffffffffu),uint64_t(stageMs)+dt));
    feedCooldown=dt>=feedCooldown ? 0 : feedCooldown-dt;
    careCooldown=dt>=careCooldown ? 0 : careCooldown-dt;
  }
  void step(uint32_t dt) {
    stepChallenge(dt);
    if(motion!=Motion::Sleep) { napMs=0; napComplete=false; }
    // Carry elapsed time across state boundaries, including a slow display frame.
    uint32_t left=dt;
    while(left) {
      uint32_t duration=0;
      switch(motion) {
        case Motion::Takeoff: duration=350; break;
        case Motion::Fly: duration=flightMs; break;
        case Motion::Land: duration=400; break;
        case Motion::Wave: duration=1800; break;
        case Motion::Eat: duration=1800; break;
        case Motion::Preen: duration=1800; break;
        case Motion::Happy: duration=1600; break;
        default:
          if(motion==Motion::Sleep && !napComplete) {
            napMs+=std::min(left,20000u-napMs);
            if(napMs>=20000) { increment(naps); napComplete=true; rest=clamp(rest+50,0,100); }
          }
          needsStep(left,motion==Motion::Sleep); motionMs+=left; left=0; continue;
      }
      uint32_t amount=std::min(left,duration-motionMs); needsStep(amount,false); motionMs+=amount; left-=amount;
      if(motion==Motion::Fly) {
        float t=motionMs/float(flightMs), eased=t*t*(3-2*t);
        x=fromX+(toX-fromX)*eased;
        y=fromY+(toY-fromY)*eased-sinf(t*3.14159265f)*28;
      }
      if(motionMs>=duration) {
        motionMs=0;
        if(motion==Motion::Takeoff) motion=Motion::Fly;
        else if(motion==Motion::Fly) { x=toX; y=toY; motion=Motion::Land; }
        else if(motion==Motion::Land) motion=sleepAfter ? Motion::Sleep : Motion::Idle;
        else motion=Motion::Idle;
      }
    }
  }
  void needsStep(uint32_t dt,bool sleeping) {
    losePoints(food,foodClock,dt,5000);
    if(!sleeping) {losePoints(joy,joyClock,dt,7000);losePoints(rest,restClock,dt,10000);}
  }
  int frame() const {
    switch(motion) {
      case Motion::Wave: { const int wave[]={2,3,2,0,2,3,2,0}; return wave[(motionMs/220)%8]; }
      case Motion::Takeoff: return 4;
      case Motion::Fly: { const int flap[]={5,14,6,15,7,15,6,14}; return flap[(motionMs/90)%8]; }
      case Motion::Land: return 8;
      case Motion::Sleep: return 9;
      case Motion::Eat: return (motionMs/300)%2 ? 10 : 0;
      case Motion::Preen: return (motionMs/500)%2 ? 11 : 0;
      case Motion::Happy: return (motionMs/350)%2 ? 12 : 0;
      default: return motionMs%5300<150 ? 1 : (motionMs%17000>15000 ? 13 : 0);
    }
  }
  int camera() const { return int(clamp(x-160,0,WORLD_W-320)); }
  bool mirror() const { const int f=frame(); return !right && (f==4 || f==5 || f==6 || f==7 || f==8 || f==14 || f==15); }
};
}
