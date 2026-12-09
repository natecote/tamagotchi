#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <climits>
#include <vector>
#include "Game.h"
#include "SaveFormat.h"
#include "Seasons.h"
#include "MiniGame.h"
using namespace forest;

static Game game;
static MiniGame mini;
static bool miniRewarded,saveWarning;
static uint32_t lastTick,lastDraw,fakeClock;
static int saveCount,renderCount;
static constexpr int BAND_H=8;
static constexpr uint16_t INK=0x1925,CREAM=0xff57,GOLD=0xee08;
static uint8_t clubSave[CLUB_SAVE_SIZE];
static uint8_t background[640*SCENE_H],owlPixels[112*96],couplePixels[112*96],canopyPixels[320*64];
static uint16_t bgPalette[256],owlPalette[256],couplePalette[256],canopyPalette[256];
static int worldWidth=WORLD_W,bgOrigin=0,coupleFrame;
static constexpr int BG_CACHE_W=640;
static uint32_t millis(){return fakeClock;}
static uint32_t esp_random(){return 0x5c4a8b72;}
static void loadWorld(const char* path=nullptr,int width=640){worldWidth=path?width:WORLD_W;}
static void render(bool){++renderCount;}
static void scheduleIdle() {}
static void stopVisitors(){}
static void say(const char*,uint32_t){}
static void fatal(const char*){assert(false);}
static bool saveGame(){encodeClubSave(game,++saveCount,clubSave);return true;}
static void loadOwl(int){}
static void ensureWorld(int camera){bgOrigin=std::max(0,camera-320);}
static void blitBand(const uint8_t*,const uint16_t*,int,int,int,int,int,int,bool=false){}
static void bandLabel(const char*,int,int,int,uint16_t){}
static struct Sprite {uint8_t pixels[4096]{}; uint16_t palette[256]{}; void load(const char*,int){};} birdArt,friendArt,femaleArt;
using SpriteArt=Sprite;
static struct {
  uint16_t buffer[320*8]{};
  void fillSprite(uint16_t){}
  void fillRect(int,int,int,int,uint16_t){}
  void drawRect(int,int,int,int,uint16_t){}
  void fillRoundRect(int,int,int,int,int,uint16_t){}
  void drawLine(int,int,int,int,uint16_t){}
  void fillCircle(int,int,int,uint16_t){}
  void setClipRect(int,int,int,int){}
  void clearClipRect(){}
  void pushSprite(int,int){}
  void* getBuffer(){return buffer;}
} stripe;
using File=struct FakeFile { int read(uint8_t*,int n){return n;} };
static constexpr int FILE_READ=0;
static struct {File open(const char*,int){return {};}} SD;
static bool header(File&,const char*,int,int,int){return true;}
static struct {
  template<class... Args> void printf(const char*,Args...){}
} Serial;

#include "ForestClubRuntime.h"

struct CheckedMenu {
  void area(int x,int y,int w,int h) {assert(x>=0 && y>=0 && x+w<=320 && y+h<=240);}
  void fill(int x,int y,int w,int h,uint16_t){area(x,y,w,h);}
  void round(int x,int y,int w,int h,int,uint16_t){area(x,y,w,h);}
  void icon(int id,int x,int y){assert(id>=0 && id<12);area(x,y,32,32);}
  void text(int x,int y,const char* s,uint16_t,int size=1){area(x,y,6*int(strlen(s))*size,8*size);}
};

int main(){
  CheckedMenu bounds;
  clubPage=ClubPage::Home;
  for(ClubPage p: {ClubPage::Home,ClubPage::Quick,ClubPage::Trail,ClubPage::More,ClubPage::Story,ClubPage::Pause,ClubPage::Result})
    for(bool story:{false,true})for(int i=0;i<5;i++)
      club::drawMenu(bounds,p,game.lantern,TrailGame(i),!story,story);

  clubTap(200,169);
  assert(clubPage==ClubPage::Quick);
  for(int i=0;i<3;i++){
    clubTap(150,72+49*i);
    assert(clubPage==ClubPage::Off && mini.active() && mini.kind==MiniKind(i));
    mini.phase=MiniPhase::Off;
    clubPage=ClubPage::Quick;
  }
  clubTap(60,220);
  assert(clubPage==ClubPage::Home);
  clubTap(160,128);
  assert(clubPage==ClubPage::Trail);
  clubTap(260,220);
  assert(clubPage==ClubPage::More);
  clubTap(150,125);
  assert(clubGame==TrailGame::Wind && clubPage==ClubPage::Playing);
  drawClub(true);
  clubTap(250,220);
  assert(clubPage==ClubPage::Pause);
  clubTap(160,88);
  assert(clubPage==ClubPage::Playing);
  clubTap(250,220);
  clubTap(160,191);
  assert(clubPage==ClubPage::More && game.games==0);

  clubPage=ClubPage::Home;
  clubTap(180,75);
  clubTap(225,222);
  assert(clubPage==ClubPage::Playing && clubGame==TrailGame::Post && clubInStory);
  uint32_t seed=game.lantern.seed;
  assert(seed!=0 && game.lantern.cleared==0);
  const float food=game.food,joy=game.joy,rest=game.rest;
  stepClub(120000);
  assert(game.food==food && game.joy==joy && game.rest==rest && game.stageMs==120000);
  // The module tests solve each game by touch. Here drive their finish signal
  // through the actual shared menu and save code paths.
  for(int i=0;i<3;i++) {
    if(i==0) owlPost.completed=true;
    if(i==1) riverWorks.completed=true;
    if(i==2) moonRescue.completed=true;
    stepClub(5);
    assert(clubPage==ClubPage::Story && game.games==i+1 && game.lantern.cleared==i+1);
    stepClub(5);
    assert(game.games==i+1);
    Game rebooted;
    uint32_t sequence;
    assert(decodeClubSave(clubSave,rebooted,sequence));
    assert(rebooted.games==i+1 && rebooted.lantern.seed==seed && rebooted.lantern.cleared==i+1);
    assert(!game.lantern.finishChapter(i));
    club::drawMenu(bounds,clubPage,game.lantern,clubGame,true,true);
    clubTap(110,220);
    assert(clubPage==ClubPage::Off);
    game=rebooted;
    if(i<2) {
      clubPage=ClubPage::Home;
      clubTap(175,73);
      clubTap(240,220);
      assert(clubPage==ClubPage::Playing && clubChapter==i+1 && clubGame==club::chapters[i+1]);
    }
  }
  uint8_t old[SAVE_SIZE];
  Game oldGame;
  uint32_t seq;
  encodeSave(game,1,old);
  assert(decodeSave(old,oldGame,seq) && oldGame.games==3 && !oldGame.lantern.started());
  for(size_t i=0;i<CLUB_SAVE_SIZE;i++) {
    clubSave[i]^=1;
    assert(!decodeClubSave(clubSave,oldGame,seq));
    clubSave[i]^=1;
  }
  game.stage=Stage::Hatch;
  game.stageMs=12000;
  assert(game.advance() && game.stage==Stage::Tiny && game.lantern.finished());
  std::puts("PASS Forest Club menus and hit zones, original quick games, pause/leave, three saved chapters, no duplicate credits, V5 migration, corrupted records, generation transition, and care freeze");
}
