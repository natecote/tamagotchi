#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "LanternProgress.h"

namespace forest {
enum class ClubPage : uint8_t { Off, Home, Quick, Trail, More, Story, Playing, Pause, Result };
enum class TrailGame : uint8_t { Post, River, News, Rescue, Wind };

namespace club {
constexpr uint16_t ink=0x1925, cream=0xff57, gold=0xee08, border=0x632a;
constexpr uint16_t card=0x29e8, feature=0x3aa9, soft=0xc6d2, muted=0x9d2d;

struct Entry {
  const char* name;
  const char* caption;
  int icon;
};
constexpr Entry trails[]={
  {"Owl Post","Plan a route and deliver letters",0},
  {"River Works","Guide water into Capybara's ponds",7},
  {"Blue Jay's News Desk","Follow clues and check the gossip",6},
  {"Moonlight Rescue","Find a friend and guide them home",3},
  {"Wind Rider","Ride gusts and choose where to land",9}
};
constexpr Entry quick[]={
  {"Hide and Seek","Find the owl in three hiding spots",11},
  {"Follow the Firefly","Tap the moving glow",10},
  {"Flying Lesson","Flap past the birds and treetops",9}
};
constexpr TrailGame chapters[]={TrailGame::Post,TrailGame::River,TrailGame::Rescue};
constexpr const char* chapterStory[][2]={
  {"Deliver the night picnic invitations.","Take the letters to the forest friends."},
  {"The trail to the picnic is flooded.","Help Capybara open a dry path."},
  {"The picnic lantern has gone missing.","Follow clues through the night woods."}
};

inline const Entry& trail(TrailGame game) { return trails[uint8_t(game)]; }

template<class Canvas>
void centered(Canvas& c,int x,int y,int width,const char* text,uint16_t color,int size=1) {
  c.text(x+(width-int(strlen(text))*6*size)/2,y,text,color,size);
}
template<class Canvas>
void key(Canvas& c,int x,int y,int width,int height,const char* name,bool primary=false) {
  c.round(x,y,width,height,6,primary ? feature : card);
  centered(c,x,y+(height-8)/2,width,name,primary ? cream : soft);
}
template<class Canvas>
void entry(Canvas& c,int y,const Entry& item,bool primary=false,int height=44) {
  c.round(12,y,296,height,7,primary ? feature : card);
  c.icon(item.icon,21,y+(height-32)/2);
  c.text(65,y+(height-26)/2,item.name,cream,2);
  c.text(65,y+(height-26)/2+19,item.caption,primary ? cream : soft);

}
template<class Canvas>
void title(Canvas& c,const char* text,const char* kicker=nullptr) {
  c.text(14,11,text,cream,2);
  if(kicker)c.text(16,32,kicker,muted);
}
template<class Canvas>
void drawMenu(Canvas& c,ClubPage page,const LanternProgress& story,TrailGame selected,bool saved,bool inStory) {
  switch(page) {
    case ClubPage::Home:
      title(c,"Forest Club","What shall we play?");
      entry(c,52,{"The Missing Lantern",story.started() && !story.finished() ? "Resume the picnic adventure" : "A three-part picnic adventure",1},true,52);
      entry(c,109,{"Trail Games","Five longer games to explore",11});
      entry(c,158,{"Quick Games","Three short favorites",9});
      key(c,12,204,102,36,"Back to forest");
      break;
    case ClubPage::Quick: case ClubPage::Trail: case ClubPage::More: {
      bool isQuick=page==ClubPage::Quick;
      title(c,isQuick ? "Quick Games" : "Trail Games",isQuick ? "Choose a short game" : (page==ClubPage::More ? "More games, 2 of 2" : "Choose a game, 1 of 2"));
      const Entry* games=isQuick ? quick : trails+(page==ClubPage::More ? 3 : 0);
      int count=page==ClubPage::More ? 2 : 3;
      for(int i=0;i<count;i++) entry(c,52+49*i,games[i]);
      key(c,12,204,102,36,page==ClubPage::More ? "Previous" : "Back");
      if(page==ClubPage::Trail) key(c,202,204,106,36,"More games >",true);
      break;
    }
    case ClubPage::Story: {
      title(c,"The Missing Lantern",story.finished() ? "The picnic is saved!" : "The night picnic adventure");
      c.round(12,51,296,77,7,feature);
      c.icon(1,24,71);
      if(story.finished()) {
        c.text(65,67,"You found the lantern!",cream);
        c.text(65,88,"Everyone made it to the picnic.",soft);
      } else {
        c.text(65,67,chapterStory[story.cleared][0],cream);
        c.text(65,88,chapterStory[story.cleared][1],soft);
      }
      const char* steps[]={"1. Letters","2. River","3. Rescue"};
      for(int i=0;i<3;i++) {
        int x=12+100*i;
        c.round(x,139,96,31,5,i==story.cleared ? feature : card);
        centered(c,x,150,96,steps[i],i<=story.cleared ? cream : muted);
        if(i<story.cleared)c.fill(x+7,164,82,2,gold);
      }
      if(story.started()) c.text(15,185,saved ? "Chapter checkpoint saved." : "Card error. Check the save at camp.",saved ? muted : gold);
      key(c,12,202,62,36,"Back");
      key(c,80,202,64,36,"Camp");
      key(c,150,202,158,34,story.finished() ? "Play again" : story.started() ? "Continue" : "Start adventure",true);
      break;
    }
    case ClubPage::Pause:
      title(c,"Game paused");
      c.text(15,44,inStory ? "Camp saves completed chapters." : "Resume where you left off, or leave this game.",soft);
      key(c,12,66,296,43,"Resume game",true);
      key(c,12,118,296,43,"Restart game");
      key(c,12,170,296,43,inStory ? "Leave to camp" : "Back to games");
      break;
    case ClubPage::Result:
      title(c,"Nicely done!");
      entry(c,63,trail(selected),true,55);
      c.text(16,142,"+1 finished game toward growth",cream);
      c.text(16,159,saved ? "Progress saved." : "Card error. Save again at camp.",saved ? muted : gold);
      key(c,12,202,142,34,"Back to games");
      key(c,160,202,148,34,"Play again",true);
      break;
    default:
      break;
  }
}
}
}
