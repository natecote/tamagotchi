#pragma once
#include "MiniGame.h"
#include "Dialogue.h"
#include "Landings.h"
MiniGame mini;
bool miniRewarded=false;
struct SpriteArt {
  uint8_t pixels[64*64]{};
  uint16_t palette[256]{};
  int frame=-1;
  const char* name=nullptr;
  void load(const char* asset,int f) {
    if(name==asset && frame==f) return;
    char path[48]; snprintf(path,sizeof(path),"/forest/%s.vsp",asset);
    File file=SD.open(path,FILE_READ);
    if(!header(file,"VSP1",64,64,4) || file.read((uint8_t*)palette,512)!=512 ||
       !file.seek(528+f*4096) || file.read(pixels,4096)!=4096) fatal("A forest visitor could not be read.");
    name=asset; frame=f;
  }
} birdArt,friendArt,femaleArt,nestArt,propsArt;
// Sprite buffers are fixed and reused: no full visitor atlases in RAM.
struct Visitor {
  bool active=false, right=true;
  int kind=0, line=-1, chat=0;
  uint32_t elapsed=0;
  float x=0,y=0,landingX=0,landingY=0;
} bird,visitor;
uint32_t birdWait=6000, friendWait=35000;
bool nextFriendCapy=true;
uint8_t nextJayChat=0;
uint32_t woodWait=100000;
uint32_t arrivalTime(int kind) {return kind==1 ? 3200 : 2400;}
uint32_t talkTime(int kind) {return kind==1 ? 16000 : (kind==2 ? 6000 : 12000);}
constexpr const char* WOOD_CHAT[4]={"Woodpecker: Tap tap tap!","Owl: A little quiet, please!","Woodpecker: Just one more tap?","Owl: Shoo! Try the next tree!"};
uint32_t familyFlight=0;

void blitBand(const uint8_t* src,const uint16_t* palette,int w,int h,int x,int y,int by,int bandH,bool flip=false,int cropTop=0) {
  auto* pixels=(uint16_t*)stripe.getBuffer();
  int top=std::max(by,y+cropTop), bottom=std::min(by+bandH,y+h);
  int left=std::max(0,x),right=std::min(320,x+w);
  for(int yy=top;yy<bottom;yy++) for(int xx=left;xx<right;xx++) {
    int sx=xx-x; uint8_t index=src[(yy-y)*w+(flip ? w-1-sx : sx)];
    if(index) { uint16_t c=palette[index]; pixels[(yy-by)*320+xx]=(c>>8)|(c<<8); }
  }
}
void scaledProp(int x,int y,int w,int height,int by,int h,int clipTop=0,int clipBottom=SCENE_H) {
  auto* pixels=(uint16_t*)stripe.getBuffer();
  int top=std::max(std::max(by,y),clipTop),bottom=std::min(std::min(by+h,y+height),clipBottom);
  for(int yy=top;yy<bottom;yy++) for(int xx=std::max(0,x);xx<std::min(320,x+w);xx++) {
    uint8_t index=propsArt.pixels[((yy-y)*64/height)*64+(xx-x)*64/w];
    if(index) { uint16_t c=propsArt.palette[index];pixels[(yy-by)*320+xx]=(c>>8)|(c<<8); }
  }
}
void spriteBand(SpriteArt& art,int x,int y,int by,int h,bool flip=false) { blitBand(art.pixels,art.palette,64,64,x-32,y-56,by,h,flip); }
void stopVisitors() { bird.active=visitor.active=false; speech[0]=0; }
void updateVisitors(uint32_t dt) {
  if(game.motion==Motion::Sleep || game.stage==Stage::Hatch) { bird.active=visitor.active=false; return; }
  woodWait=dt>=woodWait ? 0 : woodWait-dt;
  if(bird.active) {
    bird.elapsed+=dt;
    bird.x+=(bird.right ? 1 : -1)*dt*.065f;
    if(bird.x>365 || bird.x<-45) { bird.active=false; birdWait=random(12000,28001); }
  } else if(dt>=birdWait) {
    bird=Visitor{}; bird.active=true; bird.kind=random(2); bird.right=random(2); bird.x=bird.right ? -35 : 355; bird.y=random(35,86);
  } else birdWait-=dt;
  if(visitor.active) {
    visitor.elapsed+=dt;
    bool capy=visitor.kind==1;
    uint32_t arrival=arrivalTime(visitor.kind), talk=talkTime(visitor.kind);
    if(visitor.elapsed<arrival) {
      float t=visitor.elapsed/float(arrival);
      visitor.x=350+(visitor.landingX-350)*t;
      visitor.y=capy ? GROUND_Y : 25+(visitor.landingY-25)*t;
    } else if(visitor.elapsed<arrival+talk) {
      visitor.x=visitor.landingX; visitor.y=visitor.landingY;
      int line=(visitor.elapsed-arrival)/(talk/4);
      if(line!=visitor.line) {
        visitor.line=line;
        say(capy ? CAPY_CHATS[visitor.chat][line] : (visitor.kind==2 ? WOOD_CHAT[line] : JAY_CHATS[visitor.chat][line]),talk/4);
        if(line%2==(visitor.kind==2 ? 1 : (capy ? 1 : 0))) game.action(Motion::Wave);
      }
    } else {
      float t=(visitor.elapsed-arrival-talk)/2400.f;
      visitor.x=visitor.landingX+(370-visitor.landingX)*t;
      visitor.y=capy ? GROUND_Y : visitor.landingY*(1-t);
      if(t>=1) { visitor.active=false; if(visitor.kind==2)woodWait=random(90000,160001); else friendWait=random(35000,60001); }
    }
  } else if(dt>=friendWait || woodWait==0) {
    if(game.moving() || speaking()) { friendWait=2000; return; }
    bool wood=woodWait==0 && dt<friendWait;
    visitor=Visitor{}; visitor.active=true; visitor.kind=wood ? 2 : (nextFriendCapy ? 1 : 0);
    if(!wood)nextFriendCapy=!nextFriendCapy;
    visitor.landingX=std::min(265.f,game.x-game.camera()+80);
    visitor.landingY=GROUND_Y;
    if(wood)for(const auto& spot:LANDINGS) {
      int sx=spot.x-game.camera();
      if(sx<25 || sx>310)continue;
      bool fromLeft=sx+spot.width/2+8>285;
      visitor.landingX=sx+(fromLeft ? -1 : 1)*(spot.width/2+8);
      visitor.landingY=std::min(146,spot.y+35);visitor.right=fromLeft;break;
    }
    visitor.x=350;visitor.y=visitor.kind==1 ? GROUND_Y : 25;
    if(visitor.kind==1) { visitor.chat=game.conversation; game.conversation=(game.conversation+1)%10; }
    else if(!wood) {visitor.chat=nextJayChat;nextJayChat=(nextJayChat+1)%JAY_CHAT_COUNT;}
  } else friendWait-=dt;
}
void prepareExtras() {
  if(bird.active) birdArt.load(bird.kind ? "robin" : "sparrow",(bird.elapsed/110)%3);
  if(visitor.active) {
    bool capy=visitor.kind==1;
    uint32_t arrival=arrivalTime(visitor.kind), talk=talkTime(visitor.kind);
    int f=visitor.elapsed>=arrival && visitor.elapsed<arrival+talk ? 3 : (visitor.elapsed/140)%3;
    friendArt.load(capy ? "capybara" : (visitor.kind==2 ? "woodpecker" : "bluejay"),f);
  }
  if(game.stage>=Stage::Partner) femaleArt.load("female",familyFlight || game.stage==Stage::Hatch ? (millis()/110)%3 : 3);
  if(game.stage>=Stage::Nest) nestArt.load("nest",game.stage==Stage::Hatch ? (game.stageMs<4500 ? 2 : 3) : (game.stageMs<6000 ? 0 : 1));
}
void drawExtras(int by,int h) {
  int camera=game.camera();
  if(game.stage>=Stage::Nest) spriteBand(nestArt,505-camera,92,by,h);
  if(game.stage>=Stage::Partner) {
    float x=game.stage>=Stage::Nest ? 505.f : game.x+75, y=game.stage>=Stage::Nest ? 66.f : game.y;
    if(familyFlight) {
      float t=1-familyFlight/3500.f;
      float startX=game.stage==Stage::Partner ? game.x+260 : game.x+75;
      float startY=game.stage==Stage::Partner ? 25 : game.y;
      x=startX+(x-startX)*t; y=startY+(y-startY)*t-sinf(t*3.14159f)*35;
    }
    if(game.stage==Stage::Hatch) { float t=Game::clamp((int(game.stageMs)-5000)/6000.f,0,1); x+=t*400; y-=t*100; }
    spriteBand(femaleArt,int(x)-camera,int(y),by,h,game.stage==Stage::Hatch ? false : (familyFlight && (game.stage==Stage::Partner || 505<game.x+75)));
  }
  if(bird.active) spriteBand(birdArt,int(bird.x),int(bird.y+3*sinf(bird.elapsed/180.f)),by,h,!bird.right);
  if(visitor.active) {
    bool exiting=visitor.elapsed>arrivalTime(visitor.kind)+talkTime(visitor.kind);
    int peck=visitor.kind==2 && visitor.elapsed>=2400 && visitor.elapsed<8400 ? int((visitor.elapsed/120)%2)*2 : 0;
    bool pecking=visitor.kind==2 && visitor.elapsed>=2400 && visitor.elapsed<8400;
    bool flip=pecking ? !visitor.right : (visitor.kind==1 ? exiting : !exiting);
    spriteBand(friendArt,int(visitor.x)+(flip ? -peck : peck),int(visitor.y),by,h,flip);
  }
}
