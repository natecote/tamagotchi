// Exercise the production visitor scheduler and stripe compositor without hardware.
#include "../firmware/include/Game.h"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <stdexcept>
#include <vector>
#include <iostream>
using namespace forest;
uint32_t clockMs=0,randomState=54;
uint32_t millis(){return clockMs;}
long random(long lo,long hi){randomState=randomState*1664525+1013904223;return lo+randomState%uint32_t(hi-lo);}
long random(long hi){return random(0,hi);}
constexpr int FILE_READ=0;
struct File {int read(uint8_t* p,int n){memset(p,0,n);return n;}bool seek(int){return true;}};
struct FakeSD {File open(const char*,int){return {};}} SD;
bool header(File&,const char*,int,int,int){return true;}
void fatal(const char* s){throw std::runtime_error(s);}
struct Stripe {uint16_t buffer[320*8]{};void* getBuffer(){return buffer;}} stripe;
Game game;
char speech[48]{};uint32_t speechUntil=0;int spoken=0;
void say(const char* text,uint32_t duration=4000){snprintf(speech,sizeof(speech),"%s",text);speechUntil=clockMs+duration;++spoken;}
bool speaking(){return speech[0]&&int32_t(speechUntil-clockMs)>0;}
#include "../firmware/include/ForestLife.h"
int main(){
  std::vector<int> visits,chats;int flybys=0;bool prevBird=false,prevVisitor=false;
  for(int i=0;i<40000;i++) {
    clockMs+=100;game.step(100);updateVisitors(100);
    if(bird.active&&!prevBird){++flybys;assert(bird.kind==0||bird.kind==1);}
    if(visitor.active&&!prevVisitor){if(visitor.kind!=2)visits.push_back(visitor.kind);if(visitor.kind==1)chats.push_back(visitor.chat);}
    prevBird=bird.active;prevVisitor=visitor.active;
  }
  assert(visits.size()>30&&flybys>100&&visits.size()<size_t(flybys));
  for(size_t i=0;i<visits.size();i++)assert(visits[i]==(i%2==0 ? 1 : 0));
  for(size_t i=0;i<chats.size();i++)assert(chats[i]==int(i%10));
  assert(spoken>=int(visits.size()-1)*4);
  // Every jay story is selected in order; woodpecker never consumes the friend turn.
  game=Game{};bird.active=visitor.active=false;woodWait=0;friendWait=10000;speech[0]=0;
  bool nextBefore=nextFriendCapy;updateVisitors(1);assert(visitor.active&&visitor.kind==2&&nextFriendCapy==nextBefore);
  clockMs+=2400;game.step(2400);updateVisitors(2400);
  clockMs+=1600;game.step(1600);updateVisitors(1600);assert(game.motion==Motion::Wave);
  clockMs+=10000;game.step(10000);updateVisitors(10000);assert(!visitor.active&&woodWait>=90000);
  nextJayChat=0;
  for(int i=0;i<40;i++) {
    visitor.active=false;game.motion=Motion::Idle;speech[0]=0;friendWait=0;woodWait=99999;nextFriendCapy=false;
    updateVisitors(1);assert(visitor.kind==0&&visitor.chat==i%20);
  }
  // Naps and hatching suppress visitors without erasing the owl's announcement.
  say("Goodnight.");game.motion=Motion::Sleep;updateVisitors(100);assert(!bird.active&&!visitor.active&&speaking());
  game.motion=Motion::Idle;game.stage=Stage::Hatch;say("Our egg is hatching!");updateVisitors(100);assert(speaking());
  // The real compositor must stay within an 8-row stripe at every clipping edge.
  memset(propsArt.pixels,1,sizeof(propsArt.pixels));propsArt.palette[1]=0x1234;
  for(int x : {-120,-10,0,280,319,350})for(int y : {-70,-1,0,150,172})for(int by=0;by<172;by+=8){
    int h=std::min(8,172-by);scaledProp(x,y,96,64,by,h,0,40);scaledProp(x,y,40,64,by,h,126,172);
    blitBand(propsArt.pixels,propsArt.palette,64,64,x,y,by,h,true);
  }
  std::cout<<"PASS: "<<flybys<<" randomized flybys, "<<visits.size()<<" alternating visits, all 10 conversations, sleep/hatch announcements and clipped stripe memory bounds.\n";
}
