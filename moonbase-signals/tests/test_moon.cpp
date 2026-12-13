#include "MoonUi.h"
#include <assert.h>
#include <stdio.h>

using namespace moon;

struct Canvas {
  void fill(int x,int y,int w,int h,uint16_t) {
    assert(x>=0 && y>=0 && w>0 && h>0 && x+w<=320 && y+h<=240);
  }
  void rect(int x,int y,int w,int h,uint16_t c) { fill(x,y,w,h,c); }
  void round(int x,int y,int w,int h,int r,uint16_t c) {
    assert(r<=h/2 && r<=w/2);
    fill(x,y,w,h,c);
  }
  void line(int x,int y,int xx,int yy,uint16_t c) {
    fill(x,y,1,1,c);
    fill(xx,yy,1,1,c);
  }
  void circle(int x,int y,int r,uint16_t c) { fill(x-r,y-r,2*r+1,2*r+1,c); }
  void text(int x,int y,const char* s,uint16_t c,int size=1) {
    if(*s) fill(x,y,strlen(s)*6*size,8*size,c);
  }
  void sprite(unsigned id,int x,int y) { assert(id<4); fill(x,y,72,80,0); }
  void shade(int x,int y,int w,int h,uint8_t,uint16_t c) { fill(x,y,w,h,c); }

  void backdrop(unsigned id) { assert(id<BackdropCount); }
};

int main() {
  Canvas c;
  Session s;
  s.save=Progress::start(500);
  draw(c,s);
  for(unsigned i=0;i<36;i++) { s.tap(162,184); draw(c,s); }
  s.tap(201,120);
  for(int i=0;i<9;i++) s.tick(105);
  assert(s.petX==s.destination);
  s.tick(40000);
  assert(s.save.charge==81);
  s.tap(28,223);
  assert(s.save.charge==100 && s.writeRequested);
  assert(s.page==Page::CareScene && !s.napping);
  draw(c,s);
  s.tap(253,223);
  assert(s.page==Page::Home);
  s.tap(194,223);
  assert(s.page==Page::CareScene && s.napping);
  draw(c,s);
  s.tick(3800);
  assert(s.page==Page::Home);

  s.tap(96,223);
  assert(s.page==Page::Relay);
  const uint32_t pulse=SignalSprint::BeatMs;
  for(unsigned stage=0;stage<3;stage++) {
    for(unsigned beat=0;beat<s.relay.count;++beat) {
      draw(c,s);
      assert(s.relay.tick(SignalSprint::LitMs));
      assert(s.relay.tick(pulse-SignalSprint::LitMs));
    }
    if(stage==0) {
      s.tap(40+75*((s.relay.pattern[0]+1)&3),110);
      assert(s.relay.missed);
      s.tap(160,180);
      s.relay.tick(pulse*s.relay.count);
    }
    for(unsigned i=0;s.relay.round==stage && i<s.relay.count;i++)
      s.tap(40+75*s.relay.pattern[i],110);
  }
  assert(s.finished());
  s.tap(260,222);
  assert(s.page==Page::Home);
  s.tap(286,223);
  assert(s.page==Page::Board);
  draw(c,s);
  s.tap(100,103);
  assert(s.page==Page::Route);
  draw(c,s);
  s.tap(160,170);
  assert(s.save.route==2 && s.page==Page::Board && s.writeRequested);
  s.tap(100,103);
  assert(s.page==Page::Case);
  const uint8_t caseIndex=s.investigation.caseIndex;
  s.tap(51,222);
  s.tap(100,103);
  assert(s.investigation.caseIndex==caseIndex && s.missionActive[0]);
  draw(c,s);
  s.tap(51,222);
  s.tap(100,145);
  assert(s.page==Page::Survey);
  draw(c,s);
  const uint8_t oxygen=s.exploration.oxygen;
  s.tap(51,222);
  s.tap(100,145);
  assert(s.exploration.oxygen==oxygen);
  s.tap(51,222);
  s.tap(100,185);
  draw(c,s);
  assert(s.page==Page::Circuit);
  for(int turn=0;turn<72 && !s.finished();turn++) {
    s.tap(Engineering::HintX+12,Engineering::HintY+12);
    int tile=s.engineering.hint;
    assert(tile>=0);
    s.tap(Engineering::BoardX+(tile%s.engineering.columns)*Engineering::TileStep+8,
          Engineering::BoardY+(tile/s.engineering.columns)*Engineering::TileStep+8);
  }
  assert(s.save.cleared(Mission::Circuit) && s.save.credits==15 && s.writeRequested);
  s.tap(265,223);
  assert(s.page==Page::Board && !s.missionActive[uint8_t(Mission::Circuit)]);
  s.tap(100,185);
  assert(s.practice && !s.finished());
  s.tap(51,222);
  s.tap(110,223);
  assert(s.page==Page::Archive);
  for(unsigned i=0;i<ArchiveSlots;i++) { draw(c,s); s.tap(260,175); }
  s.tap(110,223);
  s.tick(SolSeconds*1000);
  assert(s.save.pendingSol());
  draw(c,s);
  s.tap(251,221);
  assert(s.page==Page::Advance);
  draw(c,s);
  s.tap(250,160);
  assert(s.save.sol==2 && s.save.done==0 && !s.missionActive[0]);
  for(unsigned n=2;n<=15;++n) {
    assert(s.save.chooseRoute((n&1)?1:2));
    for(unsigned i=0;i<3;i++) {
      assert(s.save.claim(Mission(i)));
      assert(!s.save.claim(Mission(i)));
    }
    assert(s.save.chooseResolution((n&1)?2:1));
    s.save.advanceSol();
  }
  assert(s.save.grown() && s.save.difficulty()==3 && s.save.careerClears==43 && s.save.stamps==0x3fff);
  s.tap(110,223);
  for(unsigned i=0;i<ArchiveSlots;i++) { draw(c,s); s.tap(260,175); }
  uint8_t raw[SaveBytes]; encode(s.save,UINT32_MAX,raw);
  Progress copy; uint32_t rev=0;
  assert(decode(raw,sizeof(raw),copy,rev) && rev==UINT32_MAX && copy.sol==s.save.sol && copy.stamps==0x3fff);
  for(unsigned i=0;i<sizeof(raw);i++) {
    raw[i]^=1;
    assert(!decode(raw,sizeof(raw),copy,rev));
    raw[i]^=1;
  }
  assert(newer(0,UINT32_MAX) && !newer(UINT32_MAX,0));
  uint8_t prior[LegacySaveBytes];
  memcpy(prior,raw,35);
  memcpy(prior,"MS01",4);
  write32(prior+35,crc32(prior,35));
  assert(decode(prior,sizeof(prior),copy,rev) && copy.careerClears==43 && copy.stamps==0x3fff);
  assert(!copy.route && !copy.resolution && !copy.paths && !copy.carry);
  Session field, base;
  field.save=base.save=Progress::start(99);
  assert(field.save.chooseRoute(1) && base.save.chooseRoute(2));
  field.startMission(Mission::Case);
  base.startMission(Mission::Case);
  assert(field.investigation.caseIndex!=base.investigation.caseIndex);
  field.startMission(Mission::Survey);
  base.startMission(Mission::Survey);
  assert(field.exploration.missionSeed!=base.exploration.missionSeed);
  for(unsigned outcome=0;outcome<4;outcome++) {
    Session branch;
    branch.save=Progress::start(71);
    branch.page=Page::Board;
    for(unsigned site=0;site<ArchiveSlots;site++) {
      branch.tap(150,71);
      draw(c,branch);
      branch.tap(160,outcome<2?110:170);
      assert(branch.save.route==(outcome<2?1:2));
      assert(branch.save.claim(Mission::Case));
      assert(!branch.save.canResolve());
      const Mission needed=outcome<2?Mission::Survey:Mission::Circuit;
      assert(branch.save.claim(needed) && branch.save.canResolve());
      branch.tap(150,71);
      assert(branch.page==Page::Decision);
      draw(c,branch);
      branch.tap(160,outcome%2?170:110);
      assert(branch.page==Page::Outcome && branch.save.outcome()==outcome && branch.save.found(site,outcome));
      const uint32_t credited=branch.save.credits;
      assert(!branch.save.chooseResolution(outcome%2+1) && branch.save.credits==credited);
      assert(branch.save.valid());
      encode(branch.save,89,raw);
      assert(decode(raw,sizeof(raw),copy,rev) && rev==89 && copy.outcome()==outcome && copy.paths==branch.save.paths);
      draw(c,branch);
      branch.tap(100,217);
      branch.tap(250,221);
      branch.tap(250,165);
      assert(branch.save.carry==outcome%2+1);
      branch.tap(150,71);
      branch.tap(160,110);
      branch.tap(130,103);
      assert(branch.investigation.hint==(outcome%2==0));
      branch.tap(50,223);
      branch.tap(130,143);
      assert(branch.exploration.supply==(outcome%2==1?4:0));
      const uint8_t capacity=branch.exploration.capacity;
      branch.exploration.state=Exploration::Stranded;
      branch.tap(Exploration::PanelX+10,Exploration::ScanY+10);
      assert(branch.exploration.state==Exploration::Exploring && branch.exploration.capacity==capacity);
      branch.tap(50,223);
      // Prepare the next loop's choice screen without advancing past its site.
      branch.save.route=0;
      for(bool& active:branch.missionActive) active=false;
    }
  }
  puts("PASS four paths at all 14 sites, route seeds, next-Sol benefits, archive, save migration and original gameplay");
}
