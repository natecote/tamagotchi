#pragma once
#include <stdio.h>
#include "MoonGame.h"
#include "MoonStory.h"
#include "BranchStory.h"
#include "Crew.h"
#include "Engineering.h"
#include "Investigation.h"
#include "Exploration.h"
#include "SignalSprint.h"

namespace moon {

enum class Page : uint8_t { Home, Board, Archive, Advance, Case, Survey, Circuit, Relay, Route, Decision, Outcome, Chat, Crew, CareScene };
enum Backdrop : unsigned { HabitatArt, RidgeArt, FeedArt, NapArt, DiscoveryArt, BackdropCount };
constexpr uint16_t Ink=0x0883, Panel=0x1949, Light=0xffbd, Dim=0xbd19, Mint=0x8ed9, Amber=0xfe0e;
constexpr int ActorWidth=72, ActorHeight=80, GroundY=169;

struct Session {
  Progress save=Progress::start(0);
  Page page=Page::Home;
  Investigation investigation;
  Exploration exploration;
  Engineering engineering;
  SignalSprint relay;
  const char* who="Sprout";
  const char* first="Hello, moon explorer!";
  const char* second="The mission board has our first lead.";
  uint32_t clockMs=0, chatMs=0;
  uint32_t careSceneMs=0;
  uint16_t hopMs=0;
  uint8_t hopFrame=0;
  bool napping=false;
  int petX=124, destination=124;
  uint8_t replay=0, archiveOffset=0, archiveChoice=0, chatterIndex=0;
  uint8_t guest=2, nextGuest=0, topic=0, chatBeat=0, reply=0;
  uint8_t sceneCursor[2]={};
  uint32_t seenThisSol=0;
  uint32_t visitMs=0;
  bool newMemory=false, greeted=false;
  bool missionActive[3]={};
  bool dirty=true, motionDirty=false, writeRequested=false, practice=false;
  bool storageError=false;

  bool isMission() const { return page>=Page::Case && page<=Page::Circuit; }
  Mission mission() const { return Mission(uint8_t(page)-uint8_t(Page::Case)); }
  void speak(const char* name,const char* a,const char* b) {
    who=name; first=a; second=b;
    dirty=true;
  }
  void ambientLine() {
    const Line& line=chatter(chatterIndex);
    chatterIndex=(chatterIndex+1)%36;
    speak(line.who,line.first,line.second);
  }
  void invite() {
    if(guest<2) return;
    guest=nextGuest;
    nextGuest^=1;
    if(!sceneCursor[guest] && save.lastTopic[guest]) sceneCursor[guest]=save.lastTopic[guest]%SocialCount;
    int best=-1;
    for(unsigned offset=0;offset<SocialCount;offset++) {
      const unsigned index=(sceneCursor[guest]+offset)%SocialCount;
      const Visit& option=scene(index);
      if(option.guest!=guest || !eligible(option,save)) continue;
      const int rank=(save.remembers(index)?0:4)+(option.when!=Cue::Any?1:0)+
        ((seenThisSol&(1u<<index))?0:2);
      if(rank>best) { topic=index; best=rank; }
    }
    sceneCursor[guest]=(topic+1)%SocialCount;
    visitMs=0;
    greeted=false;
    speak(visitorName(guest),guest==0?"Pip is at the habitat steps.":"Moonbot is hovering by the hatch.",
          "Tap Talk to see what brought them.");
  }
  void startChat() {
    if(guest>=2 || greeted) return;
    newMemory=!save.remembers(topic);
    chatBeat=save.lastTopic[guest] && save.lastTopic[guest]!=topic+1 ? 0 : 1;
    reply=0;
    page=Page::Chat;
  }
  void finishChat() {
    page=Page::Home;
    visitMs=0;
    greeted=true;
    seenThisSol|=1u<<topic;
    speak("Sprout",guest==0?"I like hanging out with Pip.":"Moonbot always listens.",
          "We can call the crew again later.");
  }
  void reactToCare(Care care) {
    if(care==Care::Feed && guest==0) speak("Pip","Is that starfruit? Save me a slice!","Sprout: Only if you help me cut it.");
    else if(care==Care::Feed && guest==1) speak("Moonbot","Meal served. One sticky paw noted.","Sprout: You forgot the other paw.");
    else if(care==Care::Rest && guest==0) speak("Pip","Shh. I'll sit on the steps for a bit.","Sprout: Wake me if the stars come out.");
    else if(care==Care::Rest && guest==1) speak("Moonbot","Rest lights on. I'll watch the hatch.","Sprout: Thanks. See you in a minute.");
    else if(care==Care::Feed) speak("Sprout","Crunchy starfruit!","My antennae are buzzing.");
    else speak("Sprout","That was a good little nap.","I dreamed I could hop to Earth.");
  }
  void showCare(Care care) {
    save.care(care);
    writeRequested=true;
    reactToCare(care);
    napping=care==Care::Rest;
    careSceneMs=napping?3800:3000;
    page=Page::CareScene;
  }
  void tick(uint32_t ms) {
    if (page==Page::Relay && relay.tick(ms)) motionDirty=true;
    if(page==Page::CareScene) {
      if(ms>=careSceneMs) { careSceneMs=0; page=Page::Home; dirty=true; }
      else careSceneMs-=ms;
    }
    if(page==Page::Home && petX!=destination) {
      hopMs+=ms>150?150:ms;
      while(hopMs>=42 && petX!=destination) {
        hopMs-=42;
        const int delta=destination-petX;
        petX+=delta>6?6:(delta< -6?-6:delta);
        hopFrame=(hopFrame+1)%8;
        motionDirty=true;
      }
      if(petX==destination) { hopMs=0; hopFrame=0; }
    }
    if(page==Page::Home) {
      if(guest<2) {
        const uint32_t before=visitMs;
        visitMs+=ms;
        if((before<840 && before/42!=visitMs/42) ||
           (guest==1 && before/300!=visitMs/300)) motionDirty=true;
        if(visitMs>=(greeted?14000u:65000u)) {
          guest=2;
          chatMs=0;
          speak("Sprout","See you around the dome!","We can call the crew if we miss them.");
        }
      } else {
        const uint32_t before=chatMs;
        chatMs+=ms;
        if(chatMs>=26000) { chatMs=0; invite(); }
        else if(before<12000 && chatMs>=12000) ambientLine();
      }
    }
    clockMs+=ms;
    if(clockMs>=1000) {
      const uint32_t seconds=clockMs/1000;
      clockMs %= 1000;
      const auto oldCharge=save.charge;
      const bool oldPending=save.pendingSol();
      save.tick(seconds,page==Page::Home);
      if((page==Page::Home && oldCharge!=save.charge) ||
         ((page==Page::Board || page==Page::Advance) && oldPending!=save.pendingSol())) dirty=true;
    }
  }
  void startMission(Mission kind) {
    practice=save.cleared(kind);
    page=Page(uint8_t(Page::Case)+uint8_t(kind));
    if(missionActive[uint8_t(kind)]) return;
    missionActive[uint8_t(kind)]=true;
    uint32_t seed=save.missionSeed(kind,practice?++replay:0);
    uint8_t difficulty=save.difficulty();
    if(kind==Mission::Case) {
      // Cycle through every authored case before repeating during a new expedition.
      const unsigned slide=(save.route==2?5:0)+(practice?replay:0);
      const unsigned slot=((save.sol-1)%12+slide)%12;
      seed=(seed%250000000u)*12+slot;
      investigation.begin(seed,difficulty-1);
      if(save.carry==1) investigation.hint=true;
    }
    if(kind==Mission::Survey) exploration.begin(seed,difficulty-1,save.carry==2?4:0);
    if(kind==Mission::Circuit) engineering.begin(seed,difficulty);
  }
  bool finished() const {
    if (page==Page::Case) return investigation.completed();
    if (page==Page::Survey) return exploration.completed();
    if (page==Page::Circuit) return engineering.completed();
    return page==Page::Relay && relay.finished;
  }
  void home() { page=Page::Home; }
  void tap(int x,int y) {
    dirty=true;
    if(isMission() || page==Page::Relay) {
      if(y>=207) {
        if(finished() && x>=128) {
          if(page==Page::Relay) {
            save.care(Care::Play); writeRequested=true; home();
            speak("Moonbot","All three signals received.","Let's try a longer one later.");
          } else {
            missionActive[uint8_t(mission())]=false;
            page=save.canResolve() && !practice ? Page::Decision : Page::Board;
          }
        } else if(x<128 && !finished()) { page=isMission()?Page::Board:Page::Home; }
        return;
      }
      if(page==Page::Case) investigation.tap(x,y);
      else if(page==Page::Survey) exploration.tap(x,y);
      else if(page==Page::Circuit) engineering.tap(x,y);
      else relay.tap(x,y);
      if (isMission() && finished() && !practice) {
        const bool opening=!save.grown();
        writeRequested=save.claim(mission());
        if(opening && save.grown())
          speak("Sprout","My feet got bigger!","Think I can jump a whole crater now?");
      }
      return;
    }
    if(page==Page::Home) {
      if(y>=140 && y<170 && x<85) { page=Page::Crew; return; }
      if(y>=140 && y<170 && x>=217) {
        if(guest>=2 || greeted) { guest=2; invite(); }
        startChat();
        return;
      }
      if(y<204) {
        if(guest<2 && !greeted && x>=233 && y>=79 && y<170) { startChat(); return; }
        if(y>=64 && y<170) destination=x<68?32:(x>232?196:x-36);
        if(y>=170 && guest>=2) ambientLine();
        return;
      }
      const int key=x/80;
      if(key==0) {
        showCare(Care::Feed);
      } else if(key==1) {
        relay.begin(save.missionSeed(Mission::Case,++replay),save.difficulty());
        page=Page::Relay;
      } else if(key==2) {
        showCare(Care::Rest);
      } else page=Page::Board;
      return;
    }
    if(page==Page::CareScene) {
      if(y>=204) { careSceneMs=0; home(); }
      return;
    }
    if(page==Page::Crew) {
      if(y>=207) home();
      return;
    }
    if(page==Page::Chat) {
      if(chatBeat==2) {
        const uint8_t pick=y>=122&&y<157?1:y>=163&&y<198?2:0;
        if(pick && x>=8 && x<312) {
          reply=pick;
          save.remember(guest,topic,reply);
          writeRequested=true;
          chatBeat=3;
        }
      }
      if(y>=207 && x<103 && chatBeat<3) { home(); return; }
      if(y>=207 && x>=127) {
        if(chatBeat<2) ++chatBeat;
        else if(chatBeat==3) finishChat();
      }
      return;
    }
    if(page==Page::Archive) {
      if(y>=207) { page=Page::Board; return; }
      if(y>=158 && y<194) {
        archiveOffset=(archiveOffset+ArchiveSlots+(x<160?-1:1))%ArchiveSlots;
        archiveChoice=0;
      } else if(y>=111 && y<146) {
        archiveChoice=x/80;
      }
      return;
    }
    if(page==Page::Advance) {
      if(y<146) return;
      if(x>=160) {
        save.advanceSol(); writeRequested=true;
        seenThisSol=0;
        for(bool& active:missionActive) active=false;
      }
      page=Page::Board;
      return;
    }
    if(page==Page::Route || page==Page::Decision) {
      if(y>=207) { page=Page::Board; return; }
      const uint8_t choice=y>=94&&y<140?1:y>=150&&y<196?2:0;
      if(!choice || x<8 || x>=312) return;
      if(page==Page::Route && save.chooseRoute(choice)) {
        writeRequested=true;
        page=Page::Board;
      } else if(page==Page::Decision && save.chooseResolution(choice)) {
        writeRequested=true;
        page=Page::Outcome;
      }
      return;
    }
    if(page==Page::Outcome) {
      if(y>=207) page=Page::Board;
      return;
    }
    if(y>=207) {
      if(x<82) home();
      else if(x<184) { page=Page::Archive; archiveOffset=save.site(); archiveChoice=0; }
      else page=Page::Advance;
      return;
    }
    if(y>=59 && y<85 && x>=8 && x<312) {
      if(!save.route) page=Page::Route;
      else if(save.canResolve()) page=Page::Decision;
      else if(save.resolution) page=Page::Outcome;
      return;
    }
    if(y<85) return;
    const int row=(y-85)/40;
    if(x>=8 && x<312 && row<3 && (y-85)%40<36) {
      if(save.route) startMission(Mission(row));
      else page=Page::Route;
    }
  }
};

template<class C> void chip(C& c,int x,int y,int w,int h,const char* text,
                            uint16_t color=Light,uint16_t face=Panel) {
  c.round(x,y,w,h,7,face);
  c.text(x+(w-int(strlen(text))*6)/2,y+(h-8)/2,text,color);
}

template<class C> void shadow(C& c,int x,int y,int width,uint8_t strength) {
  // A soft contact shadow anchors each sprite to the dust during a hop.
  c.shade(x-width/2,y-2,width,3,strength/2,Ink);
  c.shade(x-width/2+3,y-1,width-6,2,strength,Ink);
}

template<class C> void draw(C& c,const Session& state) {
  const Progress& p=state.save;
  const Expedition& e=expedition(p.site());
  const Crossroads& story=crossroads(p.site());
  char buffer[48];
  if(state.page!=Page::Home && state.page!=Page::Chat && state.page!=Page::CareScene &&
     !(state.page==Page::Outcome && p.site()==1)) c.fill(0,0,320,240,Ink);
  if(state.page==Page::Home) {
    c.backdrop(p.site()%2?RidgeArt:HabitatArt);
    c.shade(0,0,320,27,225,Ink);
    const char* names[]={"Food","Joy","Rest"};
    const uint8_t values[]={p.charge,p.spark,p.rest};
    for (int i=0;i<3;i++) {
      const int x=8+i*105;
      c.text(x,3,names[i],Light);
      c.round(x,15,91,6,2,Panel);
      const int width=(values[i]*91+99)/100;
      if(width>=4) c.round(x,15,width,6,2,values[i]<=25?Amber:Mint);
      else if(width) c.fill(x,15,width,6,Amber);
    }
    static const int hopHeight[]={0,4,8,11,12,10,6,3};
    const int rise=hopHeight[state.hopFrame];
    shadow(c,state.petX+36,GroundY-5,(p.grown()?46:52)-rise,(uint8_t)(99-rise*4));
    c.sprite(p.grown()?1:0,state.petX,GroundY-ActorHeight-rise);
    if(state.guest<2) {
      const int arrival=state.visitMs<840?17-int(state.visitMs/42):0;
      const int x=231+(arrival>0?arrival:0);
      static const int hover[]={0,2,4,3};
      const int lift=state.guest==0?0:17+hover[(state.visitMs/300)%4];
      shadow(c,x+36,GroundY-5,state.guest==0?42:33,state.guest==0?91:49);
      c.sprite(state.guest==0?2:3,x,GroundY-ActorHeight-lift);
    }
    c.shade(0,170,320,70,230,Ink);
    c.line(0,170,319,170,Panel);
    c.text(9,174,state.who,Mint);
    c.text(9,184,state.first,Light);
    c.text(9,194,state.second,Light);
    chip(c,5,143,77,25,"Crew log",Light,Ink);
    const bool visitor=state.guest<2 && !state.greeted;
    chip(c,220,143,95,25,visitor?"Talk":"Call crew",visitor?Ink:Light,visitor?Mint:Ink);
    static const char* actions[]={"Feed","Play","Nap","Missions"};
    for(int i=0;i<4;i++) chip(c,4+i*80,205,72,31,actions[i],i==3?Ink:Light,i==3?Mint:Panel);
  } else if(state.page==Page::CareScene) {
    c.backdrop(state.napping?NapArt:FeedArt);
    c.shade(0,0,320,23,205,Ink);
    c.text(9,8,state.napping?"SLEEPING POD":"GREENHOUSE",Light);
    c.shade(0,205,320,35,225,Ink);
    c.text(9,219,state.napping?"Rest restored":"Food restored",Mint);
    chip(c,151,208,163,28,"Back to Habitat",Light,Panel);
  } else if(state.page==Page::Crew) {
    c.text(10,9,"Crew Log",Light,2);
    unsigned memories=0;
    for(unsigned i=0;i<SocialCount;i++) if(p.remembers(i)) ++memories;
    snprintf(buffer,sizeof(buffer),"%u / %u crew memories",memories,SocialCount);
    c.text(10,37,buffer,Dim);
    for(unsigned i=0;i<2;i++) {
      const int y=55+i*71;
      c.round(8,y,304,63,7,Panel);
      c.text(16,y+8,visitorName(i),Light);
      c.text(222,y+8,bondName(p.bond[i]),Mint);
      if(p.lastTopic[i]) {
        const Visit& last=scene(p.lastTopic[i]-1);
        c.text(16,y+25,last.title,Amber);
        c.text(16,y+43,last.memories[p.lastReply[i]-1],Light);
      } else c.text(16,y+32,"Say hello at the habitat to get to know them.",Dim);
    }
    chip(c,8,208,304,28,"Back to Habitat");
  } else if(state.page==Page::Chat) {
    const Visit& visit=scene(state.topic);
    const uint8_t guest=state.guest;
    c.backdrop(HabitatArt);
    c.shade(0,0,320,109,128,Ink);
    c.fill(0,103,320,137,Ink);
    c.text(10,7,visit.title,Light,2);
    c.sprite(p.grown()?1:0,23,23);
    c.sprite(guest==0?2:3,222,guest==0?23:14);
    c.text(97,51,"Sprout",Mint);
    c.text(169,51,visitorName(guest),Amber);
    if(p.resolution && (visit.when==Cue::Shared || visit.when==Cue::Local || visit.when==Cue::Finale)) {
      const char* discovery=story.entries[p.outcome()];
      c.text(160-int(strlen(discovery))*3,77,discovery,Dim);
    }
    c.round(8,102,304,state.chatBeat==2?18:93,7,Panel);
    if(state.chatBeat==0) {
      const Visit& last=scene(p.lastTopic[guest]-1);
      c.text(16,111,visitorName(guest),Amber);
      c.text(16,135,last.memories[p.lastReply[guest]-1],Light);
    } else if(state.chatBeat==1) {
      c.text(16,115,visit.arrival,Light);
      c.text(16,145,visit.sprout,Mint);
    } else if(state.chatBeat==2) {
      c.text(16,107,visit.question,Light);
      chip(c,8,122,304,35,visit.replies[0]);
      chip(c,8,163,304,35,visit.replies[1]);
    } else {
      c.text(16,112,visit.responses[state.reply-1],Light);
      c.text(16,138,"Sprout: I'm glad you came by.",Mint);
      c.text(16,170,state.newMemory?"New memory in the Crew Log":"Memory updated in the Crew Log",Amber);
    }
    if(state.chatBeat<3) chip(c,8,208,90,28,"Later");
    if(state.chatBeat!=2) chip(c,128,208,184,28,state.chatBeat==3?"Return to Habitat":"Continue",Ink,Mint);
  } else if(state.page==Page::Board) {
    c.text(10,8,"Mission Board",Light,2);
    snprintf(buffer,sizeof(buffer),"SOL %lu", (unsigned long)p.sol);
    const int solX=314-int(strlen(buffer))*6;
    c.text(solX,14,buffer,Mint);
    c.text(10,32,e.site,Mint);
    c.text(10,49,e.briefing,Light);
    if(!p.route || p.canResolve() || p.resolution) {
      c.round(8,60,304,23,5,p.resolution?Panel:Mint);
      c.text(15,68,!p.route?"Choose your lead >":p.resolution?"Read today's outcome >":"Make the final call >",p.resolution?Light:Ink);
    } else c.text(10,71,p.route==1?"Field route: investigate + survey":"Station route: investigate + repair",Dim);
    static const char* titles[]={"Investigate","Lunar Survey","Repair Circuit"};
    static const char* desc[]={"Compare evidence and trace a signal","Explore, scan, and make it back","Reconnect power through a puzzle grid"};
    for(int i=0;i<3;i++) {
      const int y=85+40*i;
      c.round(8,y,304,36,7,Panel);
      c.text(17,y+5,titles[i],Light);
      c.text(17,y+20,desc[i],Dim);
      if(p.cleared(Mission(i))) c.text(264,y+5,"REPLAY",Mint);
      else if(p.route) c.text(258,y+5,(p.required()&(1u<<i))?"STORY":"EXTRA",Mint);
    }
    chip(c,5,207,72,28,"Habitat");
    chip(c,82,207,97,28,"Archive");
    const bool ready=p.resolution||p.pendingSol();
    chip(c,184,207,131,28,ready?"New briefing ready":"Next Sol",ready?Ink:Light,ready?Mint:Panel);
  } else if(state.page==Page::Archive) {
    const Expedition& record=expedition(state.archiveOffset);
    c.text(10,10,"Discovery Archive",Light,2);
    unsigned stamps=0;
    for(unsigned i=0;i<ArchiveSlots;i++) if(p.stamps&(1u<<i)) ++stamps;
    snprintf(buffer,sizeof(buffer),"%u / %u discoveries",stamps,ArchiveSlots);
    c.text(10,37,buffer,Mint);
    snprintf(buffer,sizeof(buffer),"Record %u | %s",state.archiveOffset+1,record.site);
    c.text(10,56,buffer,Light);
    snprintf(buffer,sizeof(buffer),"%lu XP",(unsigned long)p.credits);
    c.text(314-int(strlen(buffer))*6,37,buffer,Amber);
    c.round(8,72,304,32,6,Panel);
    const Crossroads& archived=crossroads(state.archiveOffset);
    if(p.found(state.archiveOffset,state.archiveChoice)) {
      c.text(17,78,archived.entries[state.archiveChoice],Amber);
      c.text(17,91,archived.consequences[state.archiveChoice],Light);
    } else if((p.stamps&(1u<<state.archiveOffset)) && !(p.paths>>(4*state.archiveOffset)&15)) {
      c.text(17,78,record.relic,Amber);
      c.text(17,91,record.record,Light);
    } else {
      c.text(17,78,"Outcome undiscovered",Dim);
      c.text(17,91,"Take a different route or make another call.",Light);
    }
    static const char* labels[]={"Field A","Field B","Base A","Base B"};
    for(unsigned i=0;i<4;i++) {
      const bool selected=i==state.archiveChoice;
      chip(c,5+80*i,111,70,35,labels[i],selected?Ink:p.found(state.archiveOffset,i)?Mint:Dim,selected?Mint:Panel);
    }
    chip(c,8,158,148,36,"Previous site");
    chip(c,164,158,148,36,"Next site");
    chip(c,8,208,304,28,"Back to Mission Board");
  } else if(state.page==Page::Advance) {
    c.text(12,14,"New Expedition",Light,2);
    c.text(12,53,p.resolution?"The next signal is ready.":"Starting a new Sol ends this briefing.",Mint);
    c.text(12,78,"The active mission board will refresh.",Dim);
    c.text(12,96,"Your archive and pet progress stay.",Dim);
    chip(c,8,148,144,46,"Stay here");
    chip(c,168,148,144,46,"Start next Sol",Ink,Mint);
  } else if(state.page==Page::Route || state.page==Page::Decision) {
    const bool route=state.page==Page::Route;
    c.text(10,12,route?"Choose Your Lead":"Make the Final Call",Light,2);
    c.text(10,39,e.site,Mint);
    c.text(10,59,route?e.lead:"Pip: Same discovery. Two ways to use it.",Light);
    if(route && p.carry==1) c.text(10,74,"A crew sent back a starting clue.",Amber);
    if(route && p.carry==2) c.text(10,74,"Your base packed 4 extra survey oxygen.",Amber);
    for(int i=0;i<2;i++) {
      const int y=94+56*i;
      c.round(8,y,304,46,7,Panel);
      c.text(16,y+8,route?(i?story.station:story.trail):(i?story.secondChoice:story.firstChoice),Light);
      c.text(16,y+26,route?(i?"Investigate + repair a circuit":"Investigate + survey the terrain"):
             (i?"Next Sol: +4 survey oxygen":"Next Sol: start with a case hint"),Mint);
    }
    chip(c,8,208,304,28,"Back to Mission Board");
  } else if(state.page==Page::Outcome) {
    if(p.site()==1) {
      c.backdrop(DiscoveryArt);
      c.shade(0,0,320,38,210,Ink);
      c.shade(0,161,320,79,230,Ink);
      c.text(10,10,"Discovery Logged",Light,2);
      c.text(10,28,e.site,Mint);
      c.text(10,168,story.entries[p.outcome()],Amber,2);
      c.text(10,191,story.consequences[p.outcome()],Light);
      chip(c,8,208,304,28,"Back to Mission Board");
      if(state.storageError) c.text(237,231,"SAVE ERROR",Amber);
      return;
    }
    c.text(10,13,p.site()==ArchiveSlots-1?"Beacon Finale":"Discovery Logged",Light,2);
    c.text(10,48,e.site,Mint);
    c.round(8,70,304,85,8,Panel);
    c.text(16,85,story.entries[p.outcome()],Amber,2);
    c.text(16,124,story.consequences[p.outcome()],Light);
    c.text(10,173,"Find the other outcomes on a later Sol.",Dim);
    chip(c,8,208,304,28,"Back to Mission Board");
  } else {
    if(state.page==Page::Case) state.investigation.draw(c);
    if(state.page==Page::Survey) state.exploration.draw(c);
    if(state.page==Page::Circuit) state.engineering.draw(c);
    if(state.page==Page::Relay) state.relay.draw(c);
    c.fill(0,207,320,33,Ink);
    if(state.finished()) chip(c,132,208,181,29,state.isMission() && !state.practice && p.canResolve()?"Make the final call":"Continue",Ink,Mint);
    else chip(c,7,208,110,29,state.isMission()?"Mission Board":"Habitat");
  }
  if(state.storageError) c.text(237,231,"SAVE ERROR",Amber);
}

}
