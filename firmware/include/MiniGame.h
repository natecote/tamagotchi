#pragma once
#include <stdint.h>
#include <algorithm>
#include <math.h>
#include "Canopy.h"
namespace forest {
enum class MiniKind : uint8_t { Hide, Firefly, Flight };
enum class MiniPhase : uint8_t { Off, Intro, Running, Result };
struct MiniGame {
  MiniKind kind=MiniKind::Hide;
  MiniPhase phase=MiniPhase::Off;
  uint32_t elapsed=0, roundMs=0, rng=1;
  int score=0, target=0, fx=160, fy=80, hits=0, gates=0;
  struct AirBird {bool active=false,hit=false,passed=false;float x=360,y=75,speed=80;uint8_t species=0;} incoming[3];
  uint32_t spawnWait=1000, bumpMs=0;
  int canopyScroll() const {return (elapsed/35)%320;}
  int canopyFloor() const {int floor=172;for(int x=70;x<=90;x++)floor=std::min(floor,int(CANOPY_TOP[(x+canopyScroll())%320]));return floor;}
  float birdY=72, velocity=0;
  float owlX=70,owlY=140,chaseX=70,chaseY=140;
  bool bumped=false, credited=false, completed=false;
  uint32_t next() { rng^=rng<<13; rng^=rng>>17; rng^=rng<<5; return rng; }
  const char* title() const { return kind==MiniKind::Hide ? "Hide and seek" : (kind==MiniKind::Firefly ? "Follow the firefly" : "Flying lesson"); }
  const char* announcement() const { return kind==MiniKind::Hide ? "Let's play hide and seek!" : (kind==MiniKind::Firefly ? "Let's follow the fireflies!" : "Let's have a flying lesson!"); }
  bool active() const { return phase!=MiniPhase::Off; }
  void place() {
    roundMs=0;
    if(kind==MiniKind::Hide) { int old=target; target=next()%3; if(target==old) target=(target+1)%3; }
    else { fx=36+next()%248; fy=45+next()%89; }
  }
  void begin(uint8_t selection,uint32_t seed) {
    *this=MiniGame{}; kind=MiniKind(selection%3); rng=seed ? seed : 1; phase=MiniPhase::Intro; place();
  }
  void finish() { phase=MiniPhase::Result; elapsed=0; completed=true; }
  void tap(int x,int y) {
    if(phase!=MiniPhase::Running) return;
    if(kind==MiniKind::Flight) velocity=-76;
    else if(kind==MiniKind::Hide) {
      if(roundMs>=600 && y>=87 && y<=184 && x/107==target) { ++score; place(); if(score>=3) finish(); }
    } else if((x-fx)*(x-fx)+(y-20-fy)*(y-20-fy)<=30*30) { ++score; chaseX=fx; chaseY=fy+12; place(); }
  }
  void step(uint32_t dt) {
    if(!active()) return;
    // Small physics steps make missed display frames safe and deterministic.
    while(dt && active()) {
      uint32_t ms=std::min(dt,20u); dt-=ms; elapsed+=ms;
      if(phase==MiniPhase::Intro) { if(elapsed>=3000) { phase=MiniPhase::Running; elapsed=0; } continue; }
      if(phase==MiniPhase::Result) { if(elapsed>=5000) phase=MiniPhase::Off; continue; }
      roundMs+=ms;
      owlX+=(chaseX-owlX)*ms*.003f; owlY+=(chaseY-owlY)*ms*.003f;
      if(kind==MiniKind::Firefly && roundMs>=2400) place();
      if(kind==MiniKind::Flight) {
        float seconds=ms/1000.f;
        velocity+=100*seconds; birdY+=velocity*seconds;
        if(birdY<22) { birdY=22; velocity=0; }
        bumpMs=ms>=bumpMs ? 0 : bumpMs-ms;
        int floor=canopyFloor();
        if(birdY+10>=floor) {
          birdY=floor-11;velocity=-58;
          if(!bumpMs) {++hits;bumpMs=900;}
        }
        if(ms>=spawnWait) {
          spawnWait=400;
          for(auto& bird:incoming) if(!bird.active) {
            bird=AirBird{};bird.active=true;bird.species=next()%3;
            bird.y=35+next()%68;bird.speed=65+next()%26;spawnWait=2100+next()%1000;break;
          }
        } else spawnWait-=ms;
        for(auto& bird:incoming) if(bird.active) {
          bird.x-=bird.speed*seconds;
          float dx=(bird.x-80)/25.f,dy=(bird.y-birdY)/17.f;
          if(!bird.hit && dx*dx+dy*dy<1) {bird.hit=true;++hits;bumpMs=900;}
          if(!bird.passed && bird.x<48) {bird.passed=true;++gates;if(!bird.hit)++score;}
          if(bird.x<-40)bird.active=false;
        }
      }
      if(elapsed>=(kind==MiniKind::Hide ? 45000u : 30000u)) finish();
    }
  }
};
}
