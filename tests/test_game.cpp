#include "../firmware/include/Game.h"
#include "../firmware/include/SaveFormat.h"
#include "../firmware/include/MiniGame.h"
#include "../firmware/include/Dialogue.h"
#include <cassert>
#include <iostream>
using namespace forest;
void fulfill(Game& g) { auto m=goal(g.stage);g.naps=m.naps;g.games=m.games;g.feeds=m.feeds;g.care=m.care;g.stageMs=m.seconds*1000; }
int main() {
  Game g; assert(g.stage==Stage::Tiny && !g.adult());
  g.step(10800000); assert(!g.advance()); // time alone never grows a baby
  g.feed();g.feed();assert(g.feeds==1);g.finishGame();g.finishGame();g.finishGame();assert(!g.advance());
  g.motion=Motion::Sleep;g.step(19999);assert(!g.naps);g.step(1);assert(g.naps==1);g.step(20000);assert(g.naps==1);
  assert(g.advance()&&g.stage==Stage::Medium&&g.games==0&&g.stageMs==0);
  // Every individual requirement must be met for each later stage.
  for(auto stage : {Stage::Medium,Stage::Adult,Stage::Partner,Stage::Nest}) {
    g=Game{};g.stage=stage;fulfill(g);--g.naps;assert(!g.advance());
    fulfill(g);--g.games;assert(!g.advance());fulfill(g);--g.feeds;assert(!g.advance());
    fulfill(g);--g.care;assert(!g.advance());fulfill(g);--g.stageMs;assert(!g.advance());
    fulfill(g);assert(g.advance());assert(uint8_t(g.stage)==uint8_t(stage)+1);
  }
  g=Game{};g.stage=Stage::Hatch;g.generation=8;g.conversation=7;g.nextGame=2;
  g.step(11999);assert(!g.advance());g.step(1);assert(g.advance());
  assert(g.stage==Stage::Tiny&&g.generation==9&&g.games==0&&g.conversation==7&&g.nextGame==2);
  g=Game{};g.tend();g.tend();assert(g.care==1);g.step(20000);g.tend();assert(g.care==2);
  g=Game{};g.flyTo(565,GROUND_Y);float before=g.x;int frames=0;
  while(g.moving()) {g.step(90);assert(g.x>=before&&g.x<=565);assert(g.frame()>=0&&g.frame()<16);assert(g.camera()>=0&&g.camera()<=WORLD_W-320);before=g.x;assert(++frames<200);}
  g.flyTo(75,GROUND_Y);g.step(400);assert(g.mirror());g.step(20000);assert(g.motion==Motion::Idle&&g.x==75);
  g.flyTo(PERCH_X,PERCH_Y,true);g.step(20000);assert(g.motion==Motion::Sleep);g.step(20000);assert(g.naps==1);
  g.action(Motion::Happy);g.step(2000);g.flyTo(-100,0);assert(g.toX==56&&g.toY==PERCH_Y);g.step(20000);
  g.flyTo(5000,900);assert(g.toX==WORLD_W-56&&g.toY==GROUND_Y);g.step(20000);
  for(int n=0;n<20;n++)g.step(10000000);assert(g.food>=0&&g.joy>=0&&g.rest>=0&&g.rest<=100);
  uint8_t data[SAVE_SIZE];uint32_t seq=0;Game restored;
  for(int stage=0;stage<6;stage++) {
    g=Game{};g.stage=Stage(stage);g.generation=37;g.stageMs=123456;g.naps=3;g.games=9;g.feeds=4;g.care=2;g.nextGame=2;g.conversation=9;g.feedCooldown=12345;
    encodeSave(g,17,data);assert(decodeSave(data,restored,seq)&&seq==17);
    assert(restored.stage==g.stage&&restored.generation==37&&restored.stageMs==123456&&restored.games==9&&restored.conversation==9&&restored.feedCooldown==12345);
  }
  for(size_t i=0;i<SAVE_SIZE;i++){uint8_t copy[SAVE_SIZE];memcpy(copy,data,SAVE_SIZE);copy[i]^=1;assert(!decodeSave(copy,restored,seq));}
  put32(data+24,99);put32(data+76,crc32(data,76));assert(!decodeSave(data,restored,seq));
  uint8_t old[40]{};memcpy(old,"VSV1",4);put32(old+4,55);put32(old+12,8500);put32(old+16,6600);put32(old+20,7200);put32(old+32,1);put32(old+36,crc32(old,36));
  assert(decodeLegacySave(old,restored,seq)&&seq==55&&restored.stage==Stage::Tiny&&restored.food==85);
  put32(old+24,2);put32(old+36,crc32(old,36));assert(decodeLegacySave(old,restored,seq)&&restored.adult());
  put32(old+24,0);put32(old+8,10800);put32(old+36,crc32(old,36));assert(decodeLegacySave(old,restored,seq)&&restored.adult());
  assert(newer(0,0xffffffff)&&!newer(0xffffffff,0));assert(crc32((const uint8_t*)"123456789",9)==0xcbf43926);
  MiniGame m;m.begin(0,42);m.tap(50,130);assert(!m.score);m.step(3000);assert(m.phase==MiniPhase::Running);
  m.step(600);m.tap(((m.target+1)%3)*107+53,140);assert(!m.score);
  for(int i=0;i<3;i++){m.step(600);m.tap(m.target*107+53,140);assert(m.score==i+1);}
  assert(m.completed&&m.phase==MiniPhase::Result);m.step(5000);assert(!m.active());
  m.begin(1,99);m.step(3000);int x=m.fx,y=m.fy;m.tap(x,y+20);assert(m.score==1&&m.chaseX==x);m.step(1000);assert(m.owlX!=70);m.step(30000);assert(m.completed);
  m.begin(2,123);m.step(3000);float y0=m.birdY;m.tap(80,100);m.step(100);assert(m.birdY<y0);
  for(int i=0;i<310;i++){m.step(100);assert(std::isfinite(m.birdY)&&m.birdY>=22&&m.birdY<=172);}assert(m.completed&&m.gates>=3);
  // A large display delay still retains completion; quitting early doesn't.
  m.begin(1,5);m.step(50000);assert(m.completed&&!m.active());m.begin(1,5);m.phase=MiniPhase::Off;assert(!m.completed);
  for(int i=0;i<1000;i++){m.begin(i%3,i+1);assert(m.fx>=36&&m.fx<=283&&m.fy>=45&&m.fy<=133);m.step(60000);assert(m.completed);}
  for(auto& chat:CAPY_CHATS)for(auto line:chat)assert(strlen(line)<=45);
  for(auto& chat:JAY_CHATS)for(auto line:chat)assert(strlen(line)<=45);
  std::cout<<"PASS: every milestone gate, naps/cooldowns, generations, flight bounds, all save stages, V1 migration, corruption recovery primitives, timer rollover, 3 mini games, large frame delays, 1000 randomized rounds, and dialogue widths.\n";
}
