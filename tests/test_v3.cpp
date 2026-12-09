#include "../firmware/include/Game.h"
#include "../firmware/include/MiniGame.h"
#include "../firmware/include/Affection.h"
#include "../firmware/include/UiCache.h"
#include <cassert>
#include <iostream>
using namespace forest;
int main() {
 Game g;g.step(60000);assert(g.food==68);assert(g.joy==77);
 // Animation ticks cannot invalidate a static button layout; changing needs only updates the header.
 UiCache ui;assert(ui.layout(0));assert(ui.changed(1));
 for(int i=0;i<10000;i++){assert(!ui.layout(0));assert(!ui.changed(1));}
 assert(ui.changed(2));assert(!ui.layout(0));assert(ui.layout(10));assert(ui.changed(2));assert(ui.layout(10,true));
 Affection a;a.step(6000,true,true,false);assert(a.phase==Affection::Phase::Cuddle);
 a.step(6000,true,true,false);assert(!a.active());a.step(1,true,true,true);assert(a.phase==Affection::Phase::Heart);
 a.step(7998,true,true,true);assert(!a.eggSceneComplete);a.step(1,true,true,true);assert(a.eggSceneComplete&&!a.active());
 a.step(1,false,true,false);assert(!a.eggSceneComplete);a.step(1,true,false,true);assert(!a.active());
 a.step(1,true,true,true);assert(a.active());a.cancel();assert(!a.eggSceneComplete&&!a.active());
 MiniGame m;m.begin(2,1);m.step(3000);assert(m.phase==MiniPhase::Running);
 // A touching bird bumps once, keeps moving left, and doesn't earn a dodge point.
 m.incoming[0].active=true;m.incoming[0].x=80;m.incoming[0].y=m.birdY;m.step(20);
 assert(m.incoming[0].hit&&m.hits==1&&m.incoming[0].x<80);m.step(20);assert(m.hits==1);
 m=MiniGame{};m.begin(2,4);m.step(3000);m.spawnWait=100000;m.incoming[0].active=true;m.incoming[0].x=49;m.incoming[0].y=35;m.birdY=100;
 m.step(40);assert(m.gates==1&&m.score==1);
 m=MiniGame{};m.begin(2,99);m.step(3000);m.birdY=m.canopyFloor()+1;m.step(20);assert(m.hits==1&&m.birdY<m.canopyFloor()&&m.velocity<0);
 bool species[3]{};
 for(int seed=1;seed<=100;seed++){
  m.begin(2,seed);m.step(3000);
  for(int i=0;i<1500;i++){
   if(i%25==0)m.tap(80,60);m.step(20);
   for(auto& b:m.incoming)if(b.active){assert(b.species<3&&b.y>=35&&b.y<=102&&b.speed>=65&&b.speed<=90);species[b.species]=true;}
   assert(m.birdY>=22&&m.birdY<=153);
  }
  assert(m.completed);
 }
 assert(species[0]&&species[1]&&species[2]);
 std::cout<<"PASS: fixed point depletion, 10000 no-repaint UI frames, cuddle/heart timing and interruption, bird collisions/scoring, treetop collision, and 100 full flight simulations.\n";
}
