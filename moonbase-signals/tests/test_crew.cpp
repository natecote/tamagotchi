#include "MoonUi.h"
#include <assert.h>
#include <stdio.h>

using namespace moon;

struct CheckedCanvas {
  void fill(int x,int y,int w,int h,uint16_t) {
    assert(x>=0 && y>=0 && w>0 && h>0 && x+w<=320 && y+h<=240);
  }
  void rect(int x,int y,int w,int h,uint16_t col) { fill(x,y,w,h,col); }
  void round(int x,int y,int w,int h,int r,uint16_t col) {
    assert(r>0 && 2*r<=w && 2*r<=h);
    fill(x,y,w,h,col);
  }
  void line(int x,int y,int xx,int yy,uint16_t col) {
    fill(x,y,1,1,col);
    fill(xx,yy,1,1,col);
  }
  void circle(int x,int y,int r,uint16_t col) { fill(x-r,y-r,2*r+1,2*r+1,col); }
  void text(int x,int y,const char* s,uint16_t col,int size=1) {
    if(*s) { if(x+int(strlen(s))*6*size>320) printf("Overflows: %s\n",s); fill(x,y,strlen(s)*6*size,8*size,col); }
  }
  void sprite(unsigned id,int x,int y) { assert(id<4); fill(x,y,72,80,0); }
  void shade(int x,int y,int w,int h,uint8_t,uint16_t c) { fill(x,y,w,h,c); }

  void backdrop(unsigned id) { assert(id<BackdropCount); }
};

void verifyScene(unsigned item, uint8_t reply) {
  CheckedCanvas screen;
  Session s;
  s.guest=scene(item).guest;
  s.nextGuest=s.guest^1;
  s.topic=item;
  s.page=Page::Chat;
  s.startChat();
  assert(s.chatBeat==1);
  draw(screen,s);
  s.tap(205,220);
  assert(s.chatBeat==2);
  draw(screen,s);
  s.tap(175,reply==1?136:177);
  assert(s.chatBeat==3 && s.writeRequested && s.save.remembers(item));
  assert(s.save.bond[s.guest]==1);
  draw(screen,s);

  uint8_t raw[SaveBytes];
  encode(s.save,17,raw);
  Progress read; uint32_t seq;
  assert(decode(raw,sizeof(raw),read,seq) && seq==17);
  assert(read.lastTopic[s.guest]==item+1 && read.lastReply[s.guest]==reply && read.bond[s.guest]==1);

  uint8_t branch[BranchSaveBytes];
  memcpy(branch,raw,46);
  memcpy(branch,"MS02",4);
  write32(branch+46,crc32(branch,46));
  assert(decode(branch,sizeof(branch),read,seq) && !read.heard);

  const unsigned visitor=s.guest;
  s.tap(205,220);
  assert(s.page==Page::Home && s.greeted);
  s.tap(30,155);
  assert(s.page==Page::Crew);
  draw(screen,s);
  s.tap(200,220);
  assert(s.page==Page::Home);
  s.tap(260,155);
  assert(s.page==Page::Chat && s.guest!=visitor);
  s.guest=visitor;
  s.topic=visitor==0?12:23;
  if(s.topic==item) s.topic=visitor==0?0:1;
  s.startChat();
  assert(s.chatBeat==0);
  draw(screen,s);
  s.save.remember(visitor,item,reply==1?2:1);
  assert(s.save.bond[visitor]==1);
}

int main() {
  for(unsigned item=0;item<SocialCount;item++) {
    verifyScene(item,1);
    verifyScene(item,2);
  }
  Session timed;
  timed.tick(26000);
  assert(timed.guest==0);
  timed.tick(65000);
  assert(timed.guest==2);
  timed.save.charge=38;
  timed.tick(26000);
  assert(timed.guest==1);
  timed.tick(65000);
  timed.tick(26000);
  assert(timed.guest==0 && scene(timed.topic).when==Cue::Hungry);
  timed.tap(260,155);
  timed.tick(90000);
  assert(timed.page==Page::Chat && timed.guest==0);
  assert(!eligible(scene(11),timed.save));
  timed.save.bond[0]=3;
  assert(eligible(scene(11),timed.save));
  puts("PASS all 48 replies, saved callbacks, timed visits, care cues, crew log and trust");
}
