#pragma once
#include "ForestClubView.h"
#include "OwlPost.h"
#include "RiverWorks.h"
#include "NewsDesk.h"
#include "MoonRescue.h"
#include "WindRider.h"

uint8_t clubIcons[12*32*32];
uint16_t clubPalette[256];
// The snuggle cache is unused while Forest Club is active. Reuse it for the
// perched frame so drawing both owl poses costs no second sprite allocation.
uint8_t* const clubPerchedPixels=couplePixels;
uint16_t* const clubPerchedPalette=couplePalette;

#include "ForestClubCanvas.h"

ClubPage clubPage=ClubPage::Off;
TrailGame clubGame=TrailGame::Post;
bool clubInStory=false;
uint8_t clubChapter=0;
uint32_t clubSeed=1,clubActiveMs=0;
OwlPost owlPost;
RiverWorks riverWorks;
NewsDesk newsDesk;
MoonRescue moonRescue;
WindRider windRider;

void render(bool force);
void scheduleIdle();

void loadClubIcons() {
  File f=SD.open("/forest/club-icons.vci",FILE_READ);
  if(!header(f,"VCI1",32,32,12) || f.read((uint8_t*)clubPalette,512)!=512 ||
     f.read(clubIcons,sizeof(clubIcons))!=sizeof(clubIcons)) fatal("Forest Club icons could not be loaded.");
}
void openClubPage(ClubPage next) {
  clubPage=next;
  if(next==ClubPage::Playing) lastDraw=0;
  lastTick=millis();
  render(true);
}
void dismissClub() {
  clubInStory=false;
  loadWorld();
  scheduleIdle();
  openClubPage(ClubPage::Off);
}
void beginTrail(TrailGame kind, bool story, uint32_t seed) {
  clubGame=kind;
  clubInStory=story;
  clubSeed=seed;
  clubActiveMs=0;
  auto season=seasonFor(game);
  uint8_t artSeason=uint8_t(season);
  switch(kind) {
    case TrailGame::Post: owlPost.begin(seed,story,artSeason); break;
    case TrailGame::River: riverWorks.begin(seed,story,artSeason); break;
    case TrailGame::News: newsDesk.begin(seed,story,artSeason); break;
    case TrailGame::Rescue:
      loadWorld(seasonPath(season,true),WORLD_W);
      moonRescue.begin(seed,story,artSeason);
      break;
    case TrailGame::Wind:
      loadWorld("/forest/flight-sky.vbg");
      windRider.begin(seed,story,artSeason);
      break;
  }
  // Keep the home's owl motion and needs intact during play.
  if(kind==TrailGame::Rescue) {
    loadOwl(0);
    memcpy(clubPerchedPixels,owlPixels,FRAME_W*FRAME_H);
    memcpy(clubPerchedPalette,owlPalette,512);
    coupleFrame=-1;
  }
  openClubPage(ClubPage::Playing);
}
void startQuick(uint8_t selection) {
  clubPage=ClubPage::Off;
  stopVisitors();
  mini.begin(selection,esp_random());
  if(mini.kind==MiniKind::Flight)loadWorld("/forest/flight-sky.vbg");
  else loadWorld();
  miniRewarded=false;
  say(mini.announcement(),3000);
  lastTick=millis();
  render(true);
}
bool clubHit(int x,int y,int left,int top,int w,int h) {
  return x>=left && x<left+w && y>=top && y<top+h;
}
void clubTap(int x,int y) {
  using namespace club;
  if(clubPage==ClubPage::Playing) {
    if(y>=200) {
      if(clubHit(x,y,195,202,113,36))openClubPage(ClubPage::Pause);
      return;
    }
    if(y<22 || y>196)return;
    switch(clubGame) {
      case TrailGame::Post: owlPost.tap(x,y); break;
      case TrailGame::River: riverWorks.tap(x,y); break;
      case TrailGame::News: newsDesk.tap(x,y); break;
      case TrailGame::Rescue: moonRescue.tap(x,y); break;
      case TrailGame::Wind: windRider.tap(x,y); break;
    }
    return;
  }
  if(clubPage==ClubPage::Home) {
    if(clubHit(x,y,12,52,296,52))openClubPage(ClubPage::Story);
    else if(clubHit(x,y,12,109,296,44))openClubPage(ClubPage::Trail);
    else if(clubHit(x,y,12,158,296,44))openClubPage(ClubPage::Quick);
    else if(clubHit(x,y,12,204,102,36))dismissClub();
    return;
  }
  if(clubPage==ClubPage::Quick || clubPage==ClubPage::Trail || clubPage==ClubPage::More) {
    const bool more=clubPage==ClubPage::More;
    for(int i=0;i<(more ? 2 : 3);i++) if(clubHit(x,y,12,52+49*i,296,44)) {
      if(clubPage==ClubPage::Quick)startQuick(i);
      else beginTrail(TrailGame(i+(more ? 3 : 0)),false,esp_random());
      return;
    }
    if(clubHit(x,y,12,204,102,36))openClubPage(more ? ClubPage::Trail : ClubPage::Home);
    else if(clubPage==ClubPage::Trail && clubHit(x,y,202,202,106,38))openClubPage(ClubPage::More);
    return;
  }
  if(clubPage==ClubPage::Story) {
    if(clubHit(x,y,12,202,62,36))openClubPage(ClubPage::Home);
    else if(clubHit(x,y,80,202,64,36)) {saveGame();dismissClub();}
    else if(clubHit(x,y,150,202,158,36)) {
      if(!game.lantern.started() || game.lantern.finished())game.lantern.start(esp_random());
      saveGame();
      clubChapter=game.lantern.cleared;
      beginTrail(chapters[clubChapter],true,game.lantern.chapterSeed());
    }
    return;
  }
  if(clubPage==ClubPage::Pause) {
    if(clubHit(x,y,12,66,296,43))openClubPage(ClubPage::Playing);
    else if(clubHit(x,y,12,118,296,43))beginTrail(clubGame,clubInStory,clubSeed);
    else if(clubHit(x,y,12,170,296,43)) {
      if(clubInStory) { saveGame();dismissClub(); }
      else openClubPage(uint8_t(clubGame)>=3 ? ClubPage::More : ClubPage::Trail);
    }
    return;
  }
  if(clubPage==ClubPage::Result) {
    if(clubHit(x,y,12,202,142,36))openClubPage(uint8_t(clubGame)>=3 ? ClubPage::More : ClubPage::Trail);
    else if(clubHit(x,y,160,202,148,36))beginTrail(clubGame,false,esp_random());
  }
}
bool fastClubTap(int x,int y) {
  if(clubPage!=ClubPage::Playing || clubGame!=TrailGame::Wind ||
     windRider.phase!=WindRider::Phase::Flight || x<0 || x>=320 || y<22 || y>=154)return false;
  windRider.tap(x,y);
  return true;
}
void stepClub(uint32_t dt) {
  if(clubPage!=ClubPage::Playing)return;
  game.stepChallenge(dt);
  clubActiveMs+=std::min(dt,250u);
  bool complete=false;
  switch(clubGame) {
    case TrailGame::Post: owlPost.step(dt); complete=owlPost.completed; break;
    case TrailGame::River: riverWorks.step(dt); complete=riverWorks.completed; break;
    case TrailGame::News: newsDesk.step(dt); complete=newsDesk.completed; break;
    case TrailGame::Rescue: moonRescue.step(dt); complete=moonRescue.completed; break;
    case TrailGame::Wind: windRider.step(dt); complete=windRider.completed; break;
  }
  if(!complete)return;
  if(!clubInStory || game.lantern.finishChapter(clubChapter))game.finishGame();
  saveGame();
  Serial.printf("Forest Club finished game %u, story chapters %u\n",uint8_t(clubGame),game.lantern.cleared);
  openClubPage(clubInStory ? ClubPage::Story : ClubPage::Result);
}
void drawClub(bool full) {
  bool playing=clubPage==ClubPage::Playing;
  if(playing) {
    constexpr int flyingFrames[]={5,14,6,15,7,15,6,14};
    if(clubGame==TrailGame::Post || clubGame==TrailGame::Rescue || clubGame==TrailGame::Wind)
      loadOwl(flyingFrames[(clubActiveMs/105)%8]);
    if(clubGame==TrailGame::Wind) {
      const char* birds[]={"sparrow","robin","bluejay"};
      SpriteArt* cache[]={&birdArt,&friendArt,&femaleArt};
      for(int i=0;i<3;i++)cache[i]->load(birds[i],(clubActiveMs/110+i)%3);
    }
  }
  int start=full || !playing ? 0 : 16;
  int end=full || !playing ? 240 : 200;
  for(int y=start;y<end;y+=BAND_H) {
    stripe.fillSprite(INK);
    ForestClubCanvas canvas{y,BAND_H};
    if(playing) {
      stripe.setClipRect(0,22-y,320,175);
      switch(clubGame) {
        case TrailGame::Post: owlPost.draw(canvas); break;
        case TrailGame::River: riverWorks.draw(canvas); break;
        case TrailGame::News: newsDesk.draw(canvas); break;
        case TrailGame::Rescue: moonRescue.draw(canvas); break;
        case TrailGame::Wind: windRider.draw(canvas); break;
      }
      stripe.clearClipRect();
      canvas.fill(0,0,320,22,INK);
      canvas.fill(0,196,320,44,INK);
      canvas.text(12,7,club::trail(clubGame).name,CREAM);
      if(clubInStory) {
        char part[16];
        snprintf(part,sizeof(part),"Chapter %u/3",unsigned(clubChapter+1));
        canvas.text(240,7,part,GOLD);
      }
      canvas.line(10,198,310,198,club::border);
      canvas.text(13,217,"Needs paused",club::muted);
      club::key(canvas,195,204,113,32,"Pause / Exit");
    } else {
      club::drawMenu(canvas,clubPage,game.lantern,clubGame,!saveWarning,clubInStory);
    }
    stripe.pushSprite(0,y);
  }
}
