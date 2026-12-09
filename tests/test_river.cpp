#include "../firmware/include/RiverWorks.h"
#include <cassert>
#include <cstring>
#include <iostream>

using forest::RiverWorks;

// Match the real view contract and catch any labels or controls spilling into
// the shared title/footer, including in each of the mirrored layouts.
struct CheckingCanvas {
  static void area(int x,int y,int w,int h) {
    assert(w>=0 && h>=0 && x>=0 && x+w<=320 && y>=22 && y+h<=197);
  }
  void fill(int x,int y,int w,int h,uint16_t) {area(x,y,w,h);}
  void rect(int x,int y,int w,int h,uint16_t) {area(x,y,w,h);}
  void round(int x,int y,int w,int h,int,uint16_t) {area(x,y,w,h);}
  void line(int x1,int y1,int x2,int y2,uint16_t) {area(x1,y1,1,1);area(x2,y2,1,1);}
  void circle(int x,int y,int r,uint16_t) {area(x-r,y-r,2*r+1,2*r+1);}
  void text(int x,int y,const char* s,uint16_t,int size=1) {area(x,y,int(std::strlen(s))*6*size,8*size);}
  void icon(int,int x,int y) {area(x,y,32,32);}
};

int main() {
  CheckingCanvas canvas;
  for(uint32_t seed=0;seed<128;++seed) {
    RiverWorks river;
    river.begin(seed,seed%2,uint8_t(seed%4));
    for(int puzzle=0;puzzle<RiverWorks::PuzzleCount;++puzzle) {
      assert(river.puzzle==puzzle && !river.completed);
      assert(!river.evaluate().won());
      river.draw(canvas);
      uint8_t initial[RiverWorks::Cells];
      std::memcpy(initial,river.channel,sizeof initial);
      river.tap(-1,100);river.tap(320,100);river.tap(180,240);river.tap(10,10);
      assert(std::memcmp(initial,river.channel,sizeof initial)==0);
      river.tap(100,174);river.step(124);
      assert(river.phase==RiverWorks::Phase::Testing);
      river.draw(canvas);
      river.tap(80,60);
      assert(std::memcmp(initial,river.channel,sizeof initial)==0);
      river.step(3000);
      assert(river.phase==RiverWorks::Phase::Retry && !river.completed);
      river.draw(canvas);
      river.tap(210,174);
      assert(river.hint>=0 && !river.locked[river.hint]);
      river.draw(canvas);
      for(int cell=0;cell<RiverWorks::Cells;++cell) {
        int x=RiverWorks::centerX(cell),y=RiverWorks::centerY(cell);
        if(river.locked[cell]) {
          river.tap(x,y);
          assert(river.channel[cell]==river.solved[cell]);
        }
        for(int turn=0;turn<4 && river.channel[cell]!=river.solved[cell];++turn) river.tap(x,y);
        assert(river.channel[cell]==river.solved[cell]);
      }
      const auto solved=river.evaluate();
      assert(solved.won() && solved.reached==river.ponds);
      if(river.trail>=0) assert(solved.distance[river.trail]==-1);
      river.tap(80,185);river.step(5000);
      assert(river.phase==RiverWorks::Phase::Passed && !river.completed);
      river.draw(canvas);
      river.tap(80,185);
    }
    assert(river.completed);
  }
  RiverWorks river;
  river.begin(20,true,0);river.puzzle=3;river.prepare();
  std::memcpy(river.channel,river.solved,sizeof river.channel);
  river.channel[river.trail-1]=RiverWorks::West|RiverWorks::East;
  assert(river.evaluate().issue==RiverWorks::Issue::Trail);
  river.channel[river.inlet*RiverWorks::Cols]&=uint8_t(~RiverWorks::West);
  assert(river.evaluate().issue==RiverWorks::Issue::Blocked);
  std::cout<<"PASS River Works: 768 mirrored and scrambled puzzles, dry trail, two ponds, animation, hints, touch and layout bounds.\n";
}
