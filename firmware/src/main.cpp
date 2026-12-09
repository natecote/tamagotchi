// Forest Friends. CYD wiring follows Inter-Raptor/JurassicLife.
// New owl game, SD graphics renderer and touch UI; see SOURCE-NOTES.md.
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <SPI.h>
#include <SD.h>
#include <Preferences.h>
#include "Game.h"
#include "SaveFormat.h"
#include "BackgroundWindow.h"
#include "Landings.h"
#include "Shutdown.h"
#include "Seasons.h"
#include <esp_sleep.h>
#include <driver/rtc_io.h>
using namespace forest;

class Display : public lgfx::LGFX_Device {
  lgfx::Panel_ILI9341_2 panel;
  lgfx::Bus_SPI bus;
public:
  uint32_t readRegister(uint8_t cmd,uint8_t n) { return panel.readCommand(cmd,0,n); }
  Display() {
    auto b=bus.config(); b.spi_host=VSPI_HOST; b.spi_mode=0;
    b.freq_write=20000000; b.freq_read=4000000; b.spi_3wire=false;
    b.pin_sclk=14; b.pin_mosi=13; b.pin_miso=12; b.pin_dc=2;
    bus.config(b); panel.setBus(&bus);
    auto p=panel.config(); p.pin_cs=15; p.pin_rst=-1; p.pin_busy=-1;
    p.panel_width=p.memory_width=240; p.panel_height=p.memory_height=320; p.offset_x=0; p.offset_y=0;
    p.invert=true; p.rgb_order=false; p.bus_shared=true;
    panel.config(p); setPanel(&panel);
  }
} tft;
SPIClass sdSPI(HSPI);
LGFX_Sprite stripe(&tft);
Game game;
constexpr uint16_t INK=0x1925, CREAM=0xff57, GREEN=0x5c6b, GOLD=0xee08;
constexpr int BAND_H=8, TOUCH_CS=33, TOUCH_CLK=25, TOUCH_MOSI=32, TOUCH_MISO=39, TOUCH_IRQ=36;
uint8_t* background=nullptr;
uint8_t* owlPixels=nullptr;
uint16_t bgPalette[256], owlPalette[256];
File owlFile,worldFile;
int worldWidth=WORLD_W,bgOrigin=-1,cachedMood=-1;
int cachedFrame=-1, cachedAge=-1;
uint32_t saveSeq=0, lastSave=0, lastTick=0, lastDraw=0, nextWander=0, nextSpeech=0;
bool bootScreen=true, saveWarning=false, saveExists=false;
int menu=0;
char speech[48]="Hi, friend!";
uint32_t speechUntil=0;
char phrases[16][40]; int phraseCount=0, previousPhrase=-1;

void label(const char* txt,int x,int y,int size=1,uint16_t color=CREAM) {
  tft.setTextColor(color); tft.setTextSize(size); tft.setCursor(x,y); tft.print(txt);
}
void fatal(const char* reason) {
  Serial.printf("STOP: %s\n",reason);
  tft.fillScreen(INK); label("Please check the SD card",10,25,2);
  tft.setTextWrap(true); tft.setCursor(12,70); tft.setTextSize(1); tft.println(reason);
  label("Power off. Keep any save files.",12,145);
  label("Copy the supplied forest folder",12,165);
  label("to the root of a FAT32 card.",12,183);
  label("Then power on again.",12,210);
  for(;;) delay(100);
}
uint16_t u16(const uint8_t* p) { return p[0] | uint16_t(p[1])<<8; }
bool header(File& f,const char* magic,int w,int h,int frames) {
  uint8_t b[16];
  return f && f.read(b,16)==16 && !memcmp(b,magic,4) && u16(b+4)==w && u16(b+6)==h &&
    u16(b+8)==frames && u16(b+10)==0 && f.size()==16u+512u+uint32_t(w)*h*frames;
}
bool verifyAsset(const char* path,const char* magic,int w,int h,int count) {
  File f=SD.open(path,FILE_READ); if(!header(f,magic,w,h,count)) return false;
  f.seek(12); uint8_t c[4]; if(f.read(c,4)!=4) return false;
  uint32_t expected=get32(c), crc=0xffffffff; uint8_t buf[512];
  while(f.available()) {
    int n=f.read(buf,sizeof(buf)); if(n<=0) return false;
    for(int i=0;i<n;i++) { crc^=buf[i]; for(int bit=0;bit<8;bit++) crc=(crc>>1)^(0xedb88320u&(0u-(crc&1))); }
    yield();
  }
  return ~crc==expected;
}
void ensureWorld(int camera) {
  int origin=backgroundOrigin(camera,worldWidth);
  if(origin==bgOrigin)return;
  for(int y=0;y<SCENE_H;y++) {
    if(!worldFile.seek(528+y*worldWidth+origin) || worldFile.read(background+y*BG_CACHE_W,BG_CACHE_W)!=BG_CACHE_W)
      fatal("Forest window could not be read.");
  }
  bgOrigin=origin;
}
void loadWorld(const char* requested=nullptr,int requestedWidth=640) {
  const char* path=requested ? requested : seasonPath(seasonFor(game),game.night);
  worldWidth=requested ? requestedWidth : WORLD_W;
  worldFile.close();worldFile=SD.open(path,FILE_READ);
  if(!header(worldFile,"VBG1",worldWidth,SCENE_H,1) || worldFile.read((uint8_t*)bgPalette,512)!=512) fatal("Forest artwork could not be read.");
  bgOrigin=-1;ensureWorld(requested ? 0 : game.camera());
}
void loadOwl(int overrideFrame=-1) {
  int age=game.artAge();
  int mood=overrideFrame<0 && game.motion==Motion::Idle ? game.needMood() : 0;
  // Tired uses the established sleepy pose; hungry and bored use new age-specific art.
  if(mood==3) {overrideFrame=9;mood=0;}
  if(cachedAge!=age || cachedMood!=mood) {
    owlFile.close(); owlFile=SD.open(mood ? "/forest/needs.vow" : (age==0 ? "/forest/tiny.vow" : (age==1 ? "/forest/owlet.vow" : "/forest/adult.vow")),FILE_READ);
    if(!header(owlFile,"VOW1",FRAME_W,FRAME_H,mood ? 6 : 16) || owlFile.read((uint8_t*)owlPalette,512)!=512) fatal("Owl artwork could not be read.");
    cachedAge=age;cachedMood=mood;cachedFrame=-1;
  }
  int frame=mood ? age*2+mood-1 : (overrideFrame<0 ? game.frame() : overrideFrame); if(cachedFrame==frame) return;
  if(!owlFile.seek(16+512+frame*FRAME_W*FRAME_H) || owlFile.read(owlPixels,FRAME_W*FRAME_H)!=FRAME_W*FRAME_H)
    fatal("An owl animation frame could not be read.");
  cachedFrame=frame;
}
void say(const char* text,uint32_t duration=4000) {
  snprintf(speech,sizeof(speech),"%s",text); speechUntil=millis()+duration;
}
bool speaking() { return speech[0] && int32_t(speechUntil-millis())>0; }

#include "ForestLife.h"
#include "NewArt.h"

// 3-point affine touch calibration handles swapped/reversed axes in board variants.
struct Raw { int x,y; bool down; };
struct Calibration { uint32_t magic; float ax,bx,cx,ay,by,cy; uint32_t crc; } cal{};
uint16_t xpt(uint8_t command) {
  digitalWrite(TOUCH_CS,LOW);
  for(int bit=7;bit>=0;bit--) {
    digitalWrite(TOUCH_CLK,LOW); digitalWrite(TOUCH_MOSI,(command>>bit)&1); delayMicroseconds(1);
    digitalWrite(TOUCH_CLK,HIGH); delayMicroseconds(1);
  }
  uint16_t out=0;
  for(int bit=15;bit>=0;bit--) {
    digitalWrite(TOUCH_CLK,LOW); delayMicroseconds(1); digitalWrite(TOUCH_CLK,HIGH);
    out=uint16_t((out<<1)|digitalRead(TOUCH_MISO)); delayMicroseconds(1);
  }
  digitalWrite(TOUCH_CS,HIGH); return (out>>3)&4095;
}
Raw rawTouch() {
  if(digitalRead(TOUCH_IRQ)) return {0,0,false};
  int xs[5],ys[5];
  xpt(0xd0); xpt(0x90); // discard the first conversions after power down
  for(int i=0;i<5;i++) { xs[i]=xpt(0xd0); ys[i]=xpt(0x90); }
  std::sort(xs,xs+5); std::sort(ys,ys+5);
  return {xs[2],ys[2],!digitalRead(TOUCH_IRQ) && xs[2]>20 && xs[2]<4075 && ys[2]>20 && ys[2]<4075};
}
void initTouch() {
  pinMode(TOUCH_CS,OUTPUT); pinMode(TOUCH_CLK,OUTPUT); pinMode(TOUCH_MOSI,OUTPUT);
  pinMode(TOUCH_MISO,INPUT); pinMode(TOUCH_IRQ,INPUT);
  digitalWrite(TOUCH_CS,HIGH); digitalWrite(TOUCH_CLK,HIGH);
}
bool calibrationValid() {
  if(cal.magic!=0x56435437 || cal.crc!=crc32((uint8_t*)&cal,sizeof(cal)-4)) return false;
  return isfinite(cal.ax)&&isfinite(cal.bx)&&isfinite(cal.cx)&&isfinite(cal.ay)&&isfinite(cal.by)&&isfinite(cal.cy)
    && fabsf(cal.ax*cal.by-cal.bx*cal.ay)>0.0001f;
}
void waitRelease() {
  uint32_t released=0;
  for(;;) {
    bool down=rawTouch().down;
    if(down) released=0; else if(!released) released=millis();
    if(released && millis()-released>100) return;
    delay(10);
  }
}
Raw captureTarget(int x,int y,int number) {
  Serial.printf("Calibration target %d at %d,%d\n",number,x,y);
  waitRelease(); tft.fillScreen(INK);
  label("Touch calibration",50,7,2); label("Press and hold each cross",70,225);
  tft.drawCircle(x,y,11,GOLD); tft.drawFastHLine(x-16,y,33,CREAM); tft.drawFastVLine(x,y-16,33,CREAM);
  char n[8]; snprintf(n,sizeof(n),"%d/4",number); label(n,290,27,1);
  for(;;) {
    Raw a=rawTouch(); if(a.down) {
      delay(90); Raw b=rawTouch();
      if(b.down && abs(a.x-b.x)<90 && abs(a.y-b.y)<90) { waitRelease(); return b; }
    }
    delay(10);
  }
}
void calibrate() {
  for(;;) {
    const int sx[3]={24,296,160}, sy[3]={40,40,204};
    Raw r[3]; for(int i=0;i<3;i++) r[i]=captureTarget(sx[i],sy[i],i+1);
    float x1=r[0].x,y1=r[0].y,x2=r[1].x,y2=r[1].y,x3=r[2].x,y3=r[2].y;
    float d=x1*(y2-y3)+x2*(y3-y1)+x3*(y1-y2); if(fabsf(d)<10000) continue;
    auto fit=[&](const int* s,float& a,float& b,float& c) {
      a=(s[0]*(y2-y3)+s[1]*(y3-y1)+s[2]*(y1-y2))/d;
      b=(s[0]*(x3-x2)+s[1]*(x1-x3)+s[2]*(x2-x1))/d;
      c=(s[0]*(x2*y3-x3*y2)+s[1]*(x3*y1-x1*y3)+s[2]*(x1*y2-x2*y1))/d;
    };
    fit(sx,cal.ax,cal.bx,cal.cx); fit(sy,cal.ay,cal.by,cal.cy);
    Raw check=captureTarget(160,120,4);
    if(fabsf(cal.ax*check.x+cal.bx*check.y+cal.cx-160)>15 || fabsf(cal.ay*check.x+cal.by*check.y+cal.cy-120)>15) {
      tft.fillScreen(INK); label("Let's try those crosses again",10,110); delay(1500); continue;
    }
    cal.magic=0x56435437; cal.crc=crc32((uint8_t*)&cal,sizeof(cal)-4);
    Preferences prefs; if(prefs.begin("forest-touch",false)) { prefs.putBytes("cal",&cal,sizeof(cal)); prefs.end(); }
    break;
  }
}
bool fastClubTap(int x,int y);
bool tap(int& x,int& y) {
  static bool pressed=false, fastClubHandled=false; static uint32_t began=0,lastDown=0; static int tx=0,ty=0;
  Raw r=rawTouch(); uint32_t now=millis();
  if(r.down) {
    int sx=lroundf(cal.ax*r.x+cal.bx*r.y+cal.cx), sy=lroundf(cal.ay*r.x+cal.by*r.y+cal.cy);
    if(!pressed) {
      pressed=true; began=now;
      fastClubHandled=fastClubTap(sx,sy);
      if(mini.phase==MiniPhase::Running && mini.kind==MiniKind::Flight && sy>=20 && sy<192) mini.tap(sx,sy);
    }
    tx=constrain(sx,0,319); ty=constrain(sy,0,239); lastDown=now;
  } else if(pressed && now-lastDown>70) {
    pressed=false; if(!fastClubHandled && now-began>=90) { x=tx; y=ty; return true; }
  }
  return false;
}

bool readSave(const char* path,Game& g,uint32_t& seq) {
  File f=SD.open(path,FILE_READ); uint8_t data[CLUB_SAVE_SIZE];
  if(!f) return false;
  if(f.size()==CLUB_SAVE_SIZE) return f.read(data,CLUB_SAVE_SIZE)==CLUB_SAVE_SIZE && decodeClubSave(data,g,seq);
  if(f.size()==40) return f.read(data,40)==40 && decodeLegacySave(data,g,seq);
  return f.size()==SAVE_SIZE && f.read(data,SAVE_SIZE)==SAVE_SIZE && decodeSave(data,g,seq);
}
void restoreSave() {
  Game a,b; uint32_t sa=0,sb=0;
  bool va=readSave("/forest/save-a.dat",a,sa), vb=readSave("/forest/save-b.dat",b,sb);
  bool any=SD.exists("/forest/save-a.dat")||SD.exists("/forest/save-b.dat");
  if(!va && !vb && any) fatal("Both save copies need recovery. They have NOT been overwritten.");
  if(va && (!vb || newer(sa,sb))) { game=a; saveSeq=sa; }
  else if(vb) { game=b; saveSeq=sb; }
  saveExists=va||vb;
}
bool saveGame() {
  uint8_t data[CLUB_SAVE_SIZE]; uint32_t seq=saveSeq+1; encodeClubSave(game,seq,data);
  // Write only the older slot. A failed/partial write leaves the other slot intact.
  const char* path=(seq&1) ? "/forest/save-a.dat" : "/forest/save-b.dat";
  File f=SD.open(path,FILE_WRITE); if(!f) { saveWarning=true; return false; }
  size_t n=f.write(data,CLUB_SAVE_SIZE); f.flush(); f.close();
  Game check; uint32_t verify=0;
  bool ok=n==CLUB_SAVE_SIZE && readSave(path,check,verify) && verify==seq;
  if(ok) { saveSeq=seq; saveExists=true; lastSave=millis(); }
  saveWarning=!ok; return ok;
}
void readPhrases() {
  File f=SD.open("/forest/phrases.txt",FILE_READ);
  while(f && f.available() && phraseCount<16) {
    String s=f.readStringUntil('\n'); s.trim();
    if(s.length() && s.length()<40) s.toCharArray(phrases[phraseCount++],40);
  }
}
void drawScene(bool boot=false) {
  bool playing=mini.phase==MiniPhase::Running;
  bool flying=playing && mini.kind!=MiniKind::Hide;
  int overrideFrame=flying || (game.stage==Stage::Hatch && game.stageMs>=5000 && !mini.active()) ? 5+(millis()/110)%3 : (playing ? 0 : -1);
  loadOwl(overrideFrame);
  if(playing && mini.kind!=MiniKind::Flight) propsArt.load("gameprops",mini.kind==MiniKind::Hide ? 0 : (mini.kind==MiniKind::Firefly ? 1 : 2));
  bool snuggling=!mini.active() && !boot && affection.active();
  if(!mini.active() && !boot) prepareExtras();
  if(snuggling)loadCouple(affection.frame());
  SpriteArt* enemyArt[]={&birdArt,&friendArt,&femaleArt};
  if(playing && mini.kind==MiniKind::Flight)for(int i=0;i<3;i++)if(mini.incoming[i].active) {
    const char* names[]={"sparrow","robin","bluejay"};enemyArt[i]->load(names[mini.incoming[i].species],(mini.elapsed/110+i)%3);
  }
  tft.setClipRect(0,20,320,SCENE_H);
  int camera=mini.active() ? (mini.kind==MiniKind::Flight ? (mini.elapsed/150)%320 : 0) : game.camera();
  ensureWorld(camera);
  int ox=int(game.x)-camera-FRAME_W/2, oy=int(game.y)-80;
  bool flip=game.mirror(), showOwl=!snuggling;
  if(mini.active()) {ox=155-FRAME_W/2;oy=int(GROUND_Y)-80;}
  if(playing) {
    flip=false;
    if(mini.kind==MiniKind::Hide) {
      int height=game.artAge()==0 ? 36 : (game.artAge()==1 ? 52 : 64);
      ox=mini.target*107+53-56; oy=93-(80-height);
      showOwl=mini.roundMs%1800<900 || mini.roundMs>5000;
    } else if(mini.kind==MiniKind::Firefly) { ox=int(mini.owlX)-56; oy=int(mini.owlY)-65; }
    else { ox=80-56; oy=int(mini.birdY)-(game.artAge()==0 ? 64 : 55); }
  }
  if(game.stage==Stage::Hatch && !mini.active()) {
    float t=Game::clamp((int(game.stageMs)-5000)/6000.f,0,1);
    ox+=int(t*400); oy-=int(t*100); flip=false;
  }
  int bubbleW=std::min(292,int(strlen(speech)*6+16));
  // Keep text readable even when the speaker is perched near the top edge.
  int bubbleX=(320-bubbleW)/2, bubbleY=(game.y<110 || game.stage>=Stage::Nest) && !mini.active() ? 128 : 8;
  for(int by=0;by<SCENE_H;by+=BAND_H) {
    int h=std::min(BAND_H,SCENE_H-by);
    auto* pixels=(uint16_t*)stripe.getBuffer();
    for(int yy=0;yy<h;yy++) for(int xx=0;xx<320;xx++) {
      uint16_t color=bgPalette[background[(by+yy)*BG_CACHE_W+camera-bgOrigin+xx]];
      pixels[yy*320+xx]=(color>>8)|(color<<8);
    }
    if(showOwl) blitBand(owlPixels,owlPalette,FRAME_W,FRAME_H,ox,oy,by,h,flip);
    if(!mini.active() && !boot && !snuggling) drawExtras(by,h);
    if(snuggling) blitBand(couplePixels,couplePalette,112,COUPLE_HEIGHT[coupleFrame],int(game.x)-camera-38,int(game.y)-COUPLE_FOOT[coupleFrame],by,h);
    if(playing && mini.kind==MiniKind::Hide) {
      for(int i=0;i<3;i++) scaledProp(i*107+5,106,96,64,by,h);
    }
    if(playing && mini.kind==MiniKind::Firefly) {
      scaledProp(mini.fx-32,mini.fy-32,64,64,by,h);
      stripe.drawCircle(mini.fx,mini.fy-by,16,GOLD);
    }
    if(playing && mini.kind==MiniKind::Flight) {
      canopyBand(by,h);
      for(int i=0;i<3;i++)if(mini.incoming[i].active) spriteBand(*enemyArt[i],int(mini.incoming[i].x),int(mini.incoming[i].y)+24,by,h,true);
      if(mini.bumpMs) {stripe.drawCircle(80,int(mini.birdY)-by,19,GOLD);}
    }
    if(!boot && !playing && speaking() && by+h>bubbleY && by<bubbleY+23) {
      stripe.fillRoundRect(bubbleX,bubbleY-by,bubbleW,22,4,CREAM);
      stripe.drawRoundRect(bubbleX,bubbleY-by,bubbleW,22,4,INK);
      stripe.setTextColor(INK); stripe.setTextSize(1); stripe.setCursor(bubbleX+8,bubbleY+7-by); stripe.print(speech);
    }
    if(!boot && !mini.active() && game.motion==Motion::Eat) {
      int bx=int(game.x)-camera+24, bowlY=int(game.y)-3-by;
      stripe.fillRoundRect(bx,bowlY,17,7,2,0xa514); stripe.fillRect(bx+2,bowlY,13,2,0x9a24);
    }
    if(game.night && !mini.active()) for(int i=0;i<6;i++) {
      int fx=(i*211+55-camera+WORLD_W)%WORLD_W, fy=34+(i*29)%105;
      if(fx<320 && (millis()/500+i)%4!=0) stripe.fillCircle(fx,fy-by,1,GOLD);
    }
    stripe.pushSprite(0,20+by);
  }
  tft.clearClipRect();
}
void drawStatus() {
  tft.setClipRect(0,0,320,20);
  const char* names[]={"Food","Joy","Rest"}; float values[]={game.food,game.joy,game.rest};
  for(int by=0;by<20;by+=BAND_H) {
    stripe.fillSprite(INK);
    for(int i=0;i<3;i++) {
      int x=i*99+4;bandLabel(names[i],x,6-by);
      stripe.drawRect(x+29,5-by,61,10,CREAM);
      stripe.fillRect(x+31,7-by,int(values[i]*.57f),6,values[i]<=15 ? 0xfa45 : (values[i]<=35 ? GOLD : GREEN));
      char points[4];snprintf(points,sizeof(points),"%d",int(values[i]));
      int px=x+60-int(strlen(points))*3;
      bandLabel(points,px+1,7-by,1,INK);bandLabel(points,px,6-by);
    }
    if(saveWarning)bandLabel("!",306,5-by,1,0xf800);
    else {
      stripe.fillCircle(309,10-by,5,GOLD);
      for(int tooth=0;tooth<8;tooth++){float a=tooth*3.14159265f/4;int tx=309+int(roundf(cosf(a)*6)),ty=10-by+int(roundf(sinf(a)*6));stripe.fillRect(tx-1,ty-1,3,3,GOLD);}
      stripe.fillCircle(309,10-by,2,INK);
    }
    stripe.pushSprite(0,by);
  }
  tft.clearClipRect();
}
void drawToolbar() {
  const char* names[]={"Feed","Play","Care","Rest"};
  tft.fillRect(0,192,320,48,INK);
  for(int i=0;i<4;i++) button(i*80+1,193,78,46,names[i],false,i);
}
void drawMenu() {
  tft.fillScreen(INK);
  if(menu==1) {
    char text[64]; auto target=goal(game.stage);
    snprintf(text,sizeof(text),"%s - family %lu",stageName(game.stage),(unsigned long)game.generation); label(text,8,8); label(seasonName(seasonFor(game)),260,8,1,GOLD);
    snprintf(text,sizeof(text),"Naps %u/%u    Games %u/%u",game.naps,target.naps,game.games,target.games); label(text,8,29);
    snprintf(text,sizeof(text),"Food %u/%u    Care %u/%u",game.feeds,target.feeds,game.care,target.care); label(text,8,45);
    snprintf(text,sizeof(text),"Together: %lu/%lu minutes",(unsigned long)(game.stageMs/60000),(unsigned long)((target.seconds+59)/60)); label(text,8,61);
    const char* next[]={"Next: a growing owlet","Next: become an adult","Next: an owl companion","Next: a cozy nest","Next: hatch our egg","Next: a new little owl"};
    label(next[uint8_t(game.stage)],8,76,1,GOLD);
    button(4,88,153,42,"Day",!game.night); button(163,88,153,42,"Night",game.night);
    button(4,136,153,44,"Save"); button(163,136,153,44,"Calibrate");
    button(4,190,153,46,"Shut down");button(163,190,153,46,"Back");
  } else if(menu==3) {
    label("Save and shut down",46,14,2);
    label("Progress saves before the screen sleeps.",34,58);
    label("Touch the screen to wake it again.",50,80);
    label("A little power is still used in sleep.",38,102);
    button(4,135,153,58,"Shut down");button(163,135,153,58,"Back");
  } else {
    label("Care for your owl",64,12,2);
    button(4,48,153,58,"Water"); button(163,48,153,58,"Clean");
    button(4,114,312,58,"Hug"); button(4,186,312,50,"Back");
  }
}
void drawBoot() {
  tft.fillScreen(INK); drawScene(true);
  tft.fillRoundRect(30,34,260,65,8,INK);
  label("Forest",105,43,3); label("Friends",97,72,3);
  label("Tap to begin",88,204,2);
  label("Hold screen at power-on to calibrate",53,227);
}
void drawMiniHeader() {
  tft.setClipRect(0,0,320,20);
  char text[32]="";
  if(mini.phase==MiniPhase::Running) {
    int seconds=int(((mini.kind==MiniKind::Hide ? 45000u : 30000u)-mini.elapsed+999)/1000);
    snprintf(text,sizeof(text),"%d pts %ds",mini.score,seconds);
  }
  for(int by=0;by<20;by+=BAND_H) {stripe.fillSprite(INK);bandLabel(mini.title(),4,6-by);bandLabel(text,228,6-by);stripe.pushSprite(0,by);}
  tft.clearClipRect();
}
void drawMiniFooter() {
  tft.fillRect(0,192,320,48,INK);
  const char* hint=mini.phase==MiniPhase::Intro ? "Ready to play?" :
    (mini.phase==MiniPhase::Result ? "Another adventure complete!" :
    (mini.kind==MiniKind::Hide ? "Tap a bush. Find me 3 times!" :
    (mini.kind==MiniKind::Firefly ? "Tap the glowing fireflies!" : "Flap! Avoid birds and treetops.")));
  label(hint,5,207);button(251,193,68,46,"Games");
}
#include "ForestClubRuntime.h"

void render(bool force=false) {
  if(bootScreen) {if(uiCache.layout(100,force))drawBoot();return;}
  if(menu) {if(uiCache.layout(100+menu,force))drawMenu();return;}
  if(clubPage!=ClubPage::Off) {
    bool layout=uiCache.layout(200+int(clubPage),force);
    if(layout || clubPage==ClubPage::Playing)drawClub(layout);
    return;
  }
  int context=mini.active() ? 10+int(mini.kind)*4+int(mini.phase) : 0;
  bool layout=uiCache.layout(context,force);
  drawScene();
  if(mini.active()) {
    uint32_t key=(uint32_t(mini.score)<<16)|(mini.elapsed/1000);
    if(uiCache.changed(key))drawMiniHeader();
    if(layout)drawMiniFooter();
  } else {
    uint32_t key=uint32_t(game.food)|(uint32_t(game.joy)<<7)|(uint32_t(game.rest)<<14)|(uint32_t(saveWarning)<<21);
    if(uiCache.changed(key))drawStatus();
    if(layout)drawToolbar();
  }
}
void setNight(bool night) { if(game.night!=night) { game.night=night; loadWorld(); } }
void scheduleIdle() { nextWander=millis()+random(45000,100000); }
void shutDown() {
  auto result=prepareShutdown([]{return saveGame();},[]{waitRelease();},[]{return esp_sleep_enable_ext0_wakeup(GPIO_NUM_36,0)==ESP_OK;});
  if(result!=ShutdownResult::Ready) {
    menu=0;say(result==ShutdownResult::SaveFailed ? "Could not save. Please check my card." : "Sleep setup failed. Your game is saved.",6000);return;
  }
  tft.fillScreen(INK);label("All saved. See you soon!",88,108);delay(1200);
  owlFile.close();worldFile.close();SD.end();
  tft.sleep();digitalWrite(21,LOW);
  gpio_hold_en(GPIO_NUM_21);gpio_hold_en(GPIO_NUM_33);gpio_deep_sleep_hold_en();
  esp_deep_sleep_start();
}
void handleTap(int x,int y) {
  if(bootScreen) { bootScreen=false; lastTick=millis(); say(saveExists ? "Welcome back!" : "Hi, friend!"); saveGame(); scheduleIdle(); render(true); return; }
  if(menu==1) {
    if(y>=88 && y<130) { setNight(x>=160); saveGame(); }
    else if(y>=136 && y<180) {
      if(x<160) { bool ok=saveGame(); menu=0; say(ok ? "All saved!" : "Please check my SD card."); }
      else { calibrate(); lastTick=millis(); }
    } else if(y>=190) { menu=x<160 ? 3 : 0; lastTick=millis(); scheduleIdle(); }
    render(true); return;
  }
  if(menu==3) {
    if(y>=135 && y<193) {
      if(x<160) shutDown();
      else menu=1;
      lastTick=millis();render(true);
    }
    return;
  }
  if(menu==2) {
    if(y>=48 && y<106) { game.tend(); game.action(Motion::Preen); say(x<160 ? "Thanks for the water!" : "Fluffy and clean!"); menu=0; }
    else if(y>=114 && y<172) { game.tend(); game.action(Motion::Happy); say("Owl hugs for you!"); menu=0; }
    else if(y>=186) menu=0;
    if(!menu) { lastTick=millis(); saveGame(); scheduleIdle(); }
    render(true); return;
  }
  if(clubPage!=ClubPage::Off) {clubTap(x,y);return;}
  if(mini.active()) {
    if(y>=192 && x>=251) { mini.phase=MiniPhase::Off; loadWorld(); speech[0]=0; openClubPage(ClubPage::Quick); }
    else if(mini.kind!=MiniKind::Flight || mini.phase!=MiniPhase::Running) mini.tap(x,y);
    return;
  }
  if(game.stage==Stage::Hatch || affection.phase==Affection::Phase::Heart) return;
  affection.cancel();
  if(visitor.active) { stopVisitors(); friendWait=25000; }
  if(y<20) { menu=1; render(true); return; }
  if(game.moving()) { say("Coming in for a landing!"); return; }
  if(y>=192) {
    int which=x/80;
    if(which==0) { game.feed(); game.action(Motion::Eat); say("Thanks! Yum!"); }
    if(which==1) {stopVisitors();openClubPage(ClubPage::Home);return;}
    if(which==2) { menu=2; render(true); return; }
    if(which==3) { stopVisitors(); setNight(true); game.flyTo(PERCH_X,PERCH_Y,true); say("Goodnight."); }
    saveGame(); scheduleIdle(); return;
  }
  int worldX=x+game.camera();
  if(abs(worldX-int(game.x))<48 && y>=int(game.y)-65+20 && y<int(game.y)+30) {
    game.action(game.motion==Motion::Sleep ? Motion::Happy : Motion::Wave); say("Hi, friend!");
  } else if(const Landing* spot=landingAt(worldX,y-20)) {
    game.flyTo(spot->x,spot->y);say("What a lovely landing spot!");
  } else if(worldX>340 && worldX<565 && y<125) {
    game.flyTo(PERCH_X,PERCH_Y); say("Up to my tree!");
  } else { game.flyTo(worldX,GROUND_Y); say("Here I come!"); }
  scheduleIdle();
}

void setup() {
  Serial.begin(115200); gpio_deep_sleep_hold_dis();gpio_hold_dis(GPIO_NUM_21);gpio_hold_dis(GPIO_NUM_33);pinMode(21,OUTPUT); digitalWrite(21,LOW);
  // Turn off the board RGB indicator LEDs (active low). No physical controls.
  for(int pin: {4,16,17}) { pinMode(pin,OUTPUT); digitalWrite(pin,HIGH); }
  tft.init(); tft.setRotation(7); tft.setTextWrap(false); digitalWrite(21,HIGH);
  Serial.printf("Display profile ILI9341_2 rotation=7 inverted=1, %d x %d; ID04=%08lx IDD3=%08lx MADCTL=%08lx\n", tft.width(), tft.height(), (unsigned long)tft.readRegister(0x04,4), (unsigned long)tft.readRegister(0xd3,4), (unsigned long)tft.readRegister(0x0b,2));
  tft.fillScreen(INK); label("Forest Friends",76,70,2); label("Opening the forest...",92,115);
  if(esp_sleep_get_wakeup_cause()==ESP_SLEEP_WAKEUP_EXT0)rtc_gpio_deinit(GPIO_NUM_36);
  initTouch(); bool recalibrate=false;
  uint32_t held=0,start=millis();
  while(esp_sleep_get_wakeup_cause()!=ESP_SLEEP_WAKEUP_EXT0 && millis()-start<1400) {
    if(rawTouch().down) { if(!held) held=millis(); if(millis()-held>900) recalibrate=true; } else held=0;
    delay(20);
  }
  // Let slower cards settle and retry at a lower bus speed if needed.
  // Keep formatting disabled on every attempt to protect existing saves.
  pinMode(5,OUTPUT);
  digitalWrite(5,HIGH);
  sdSPI.begin(18,19,23,5);
  bool mounted=false;
  for(uint32_t hz : {20000000u,10000000u,4000000u}) {
    delay(300);
    if(SD.begin(5,sdSPI,hz,"/sd",5,false)) {
      Serial.printf("microSD mounted at %lu MHz\n",(unsigned long)(hz/1000000));
      mounted=true;
      break;
    }
    Serial.printf("microSD mount attempt at %lu MHz failed\n",(unsigned long)(hz/1000000));
    SD.end();
  }
  if(!mounted) fatal("The microSD could not be mounted. Power off, then reseat the card.");
  if(!SD.exists("/forest")) fatal("The forest folder is missing from the card.");
  if(!verifyAsset("/forest/forest-day.vbg","VBG1",WORLD_W,SCENE_H,1) ||
     !verifyAsset("/forest/forest-night.vbg","VBG1",WORLD_W,SCENE_H,1) ||
     !verifyAsset("/forest/owlet.vow","VOW1",FRAME_W,FRAME_H,16) ||
     !verifyAsset("/forest/adult.vow","VOW1",FRAME_W,FRAME_H,16) ||
     !verifyAsset("/forest/tiny.vow","VOW1",FRAME_W,FRAME_H,16)) fatal("Artwork is missing, incomplete, or corrupt.");
  for(const char* asset : {"sparrow","robin","bluejay","capybara","female","nest","gameprops","woodpecker"}) {
    char path[48]; snprintf(path,sizeof(path),"/forest/%s.vsp",asset);
    if(!verifyAsset(path,"VSP1",64,64,4)) fatal("New forest artwork is missing or corrupt.");
  }
  if(!verifyAsset("/forest/buttons.vui","VUI1",80,48,6) || !verifyAsset("/forest/snuggles.vcp","VCP1",112,96,4) ||
    !verifyAsset("/forest/canopy.vtr","VTR1",320,64,1) || !verifyAsset("/forest/flight-sky.vbg","VBG1",640,172,1)) fatal("V3 artwork is missing or corrupt.");
  if(!verifyAsset("/forest/needs.vow","VOW1",112,96,6))fatal("New owl expressions are missing or corrupt.");
  for(int season=0;season<4;season++)for(bool night:{false,true}) {
    if(!verifyAsset(seasonPath(Season(season),night),"VBG1",WORLD_W,SCENE_H,1))fatal("Seasonal artwork is missing or corrupt.");
  }
  if(!verifyAsset("/forest/club-icons.vci","VCI1",32,32,12))fatal("Forest Club artwork is missing or corrupt.");
  loadNewArt();
  loadClubIcons();
  background=(uint8_t*)malloc(BG_CACHE_W*SCENE_H); owlPixels=(uint8_t*)malloc(FRAME_W*FRAME_H);
  stripe.setColorDepth(16); stripe.setPsram(false);
  if(!background || !owlPixels || !stripe.createSprite(320,BAND_H)) fatal("Not enough memory for the artwork.");
  stripe.setTextWrap(false); restoreSave(); loadWorld(); readPhrases();
  Preferences prefs;
  if(prefs.begin("forest-touch",true)) { prefs.getBytes("cal",&cal,sizeof(cal)); prefs.end(); }
  if(recalibrate || !calibrationValid()) calibrate();
  randomSeed(esp_random()); lastTick=lastSave=millis(); nextSpeech=millis()+75000; scheduleIdle();
  render();
  Serial.printf("Forest Friends v6 ready; season %s; free heap %u; minimum %u\n",seasonName(seasonFor(game)),ESP.getFreeHeap(),ESP.getMinFreeHeap());
  Serial.printf("Forest Club: saved owl %s; family %lu; stage %u; lantern %u/3\n",
                saveExists ? "restored" : "new", (unsigned long)game.generation, uint8_t(game.stage),game.lantern.cleared);
}
void loop() {
  uint32_t now=millis(),dt=now-lastTick; lastTick=now;
  if(clubPage==ClubPage::Playing) stepClub(dt);
  if(!bootScreen && !menu && clubPage==ClubPage::Off) {
    if(mini.active()) {
      game.stepChallenge(dt);
      mini.step(dt);
      if(mini.completed && !miniRewarded) {
        miniRewarded=true; game.finishGame();
        say(mini.kind==MiniKind::Hide && mini.score==3 ? "You found me!" : "That was fun! Nice playing!",5000); saveGame();
      }
      if(!mini.active()) {loadWorld();speech[0]=0;openClubPage(ClubPage::Quick);}
    } else {
      game.step(dt);
      if(game.napComplete && game.motion==Motion::Sleep) {
        game.action(Motion::Happy); setNight(false); say("A lovely nap! Thanks!"); saveGame();
      }
      familyFlight=dt>=familyFlight ? 0 : familyFlight-dt;
      auto priorAffection=affection.phase;
      affection.step(dt,game.stage==Stage::Partner,!game.moving() && game.motion==Motion::Idle && !familyFlight && !visitor.active,game.milestoneReady());
      if(affection.active() && priorAffection!=affection.phase) {
        stopVisitors(); say(affection.phase==Affection::Phase::Heart ? "Our little family is growing!" : "My favorite place is beside you.",5000);
      }
      if((game.stage!=Stage::Partner || affection.eggSceneComplete) && game.advance()) {
        stopVisitors(); cachedAge=-1;
        if(game.stage==Stage::Medium) say("Look! I'm growing!",5500);
        else if(game.stage==Stage::Adult) say("I'm all grown up!",5500);
        else if(game.stage==Stage::Partner) { familyFlight=3500; say("Look! An owl friend came to stay!",6000); }
        else if(game.stage==Stage::Nest) { familyFlight=3500; game.flyTo(450,GROUND_Y); say("Let's keep our little egg cozy!",6000); }
        else if(game.stage==Stage::Hatch) { game.motion=Motion::Idle; game.x=450; game.y=GROUND_Y; say("Our egg is hatching!",5000); }
        else { game.night=false; say("Hi, friend! I'm your new little owl!",6000); }
        loadWorld();
        saveGame();
      }
      if(game.stage==Stage::Hatch && game.stageMs>=5000 && game.stageMs<5500) say("Our baby is in good hands!",6000);
      if(!affection.active())updateVisitors(dt);
      if(!affection.active() && !visitor.active && game.stage!=Stage::Hatch && game.motion==Motion::Idle && !speaking() && int32_t(now-nextWander)>=0) {
        if(random(3)==0) { game.flyTo(PERCH_X,PERCH_Y); say("I love my forest!"); }
        else game.flyTo(random(60,WORLD_W-59),GROUND_Y);
        scheduleIdle();
      }
      if(!affection.active() && !visitor.active && game.stage!=Stage::Hatch && game.motion==Motion::Idle && !speaking() && int32_t(now-nextSpeech)>=0) {
        if(game.needMood())say(game.needMood()==1 ? "My tummy is rumbling!" : (game.needMood()==2 ? "I'm bored. Let's play!" : "I'm sleepy. Time for a nap?"));
        else if(phraseCount) { int n=random(phraseCount); if(phraseCount>1 && n==previousPhrase) n=(n+1)%phraseCount; previousPhrase=n; say(phrases[n]); }
        else say("Hi, friend!");
        nextSpeech=now+(game.needMood() ? 20000 : random(70000,160000));
      }
    }
    if(now-lastSave>=60000) { saveGame(); lastSave=now; }
  }
  int x,y; if(tap(x,y)) handleTap(x,y);
  if(!bootScreen && !menu && now-lastDraw>=70) { lastDraw=now; render(); }
  delay(3);
}
