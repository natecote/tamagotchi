#pragma once
#include <stdint.h>
#include <stdio.h>

namespace forest {

// Each case has an initial rumor, one physical clue and two witness statements.
// The players report the explanation that accounts for all three statements.
struct NewsCase {
  const char* title;
  const char* rumor[2];
  const char* source[3];
  int icon[3];
  const char* evidence[3][3];
  const char* note[3];
  const char* answer[3];
  uint8_t correct, proof;
  const char* proofPrompt;
  const char* ending[2];
};

static constexpr NewsCase newsCases[] = {
  {"The missing picnic", {"Jay thinks Fox took the picnic basket.", "Find out what happened before printing."},
   {"Mouse tracks", "Ask Capybara", "Ask Chipmunk"}, {3,5,4},
   {{"Tiny tracks circle the empty spot.", "They lead toward the dry hollow log.", "A few acorn caps lie along the trail."},
    {"Rain reached the picnic clearing.", "I saw Fox sheltering by the pond", "before the basket was moved."},
    {"I pulled something heavy uphill.", "I left it under cover for everyone.", "Come look in the dry hollow log!"}},
   {"Tiny prints head to the dry log.", "Fox was by the pond when it moved.", "Chipmunk hauled something to cover."},
   {"Fox took it to the pond.", "Rain swept the basket away.", "Chipmunk saved it from rain."}, 2, 2,
   "Who says they moved something to shelter?", {"Picnic saved! Chipmunk moved the basket.", "You get the first berry."}},

  {"Lights under the bridge", {"Jay saw a glow beneath the bridge.", "Is it a lantern, the moon, or bugs?"},
   {"See the glow", "Ask Chipmunk", "Ask Capybara"}, {1,4,5},
   {{"Several dots blink at different times.", "One leaves the water and rises", "up through the grass."},
    {"Our lantern is still at the nest.", "I brought it home before dark.", "It was glowing steadily."},
    {"A cloud hid the moon completely.", "Those little lights stayed visible.", "I saw one land on a reed."}},
   {"Separate lights blink and rise.", "Our lantern stayed at the nest.", "A cloud hid the moon."},
   {"The light came from fireflies.", "The lantern fell in the water.", "It was a moon reflection."}, 0, 0,
   "Which clue shows the lights themselves move?", {"Fireflies made their own light show.", "We'll watch again from the bank!"}},

  {"Who rang the bell?", {"Somebody rang the bell beside the log.", "Jay is sure an animal pulled the rope."},
   {"Inspect the rope", "Ask Blue Jay", "Ask Capybara"}, {9,6,5},
   {{"A loose feather is stuck near the top.", "The rope is tied high off the ground.", "The bell hangs just under a branch."},
    {"I saw a strong gust bend the branch.", "My feather blew away at that moment.", "I was too far away to pull the rope."},
    {"I heard the bell once with each gust.", "I saw the branch brush the bell.", "There were no animals next to it."}},
   {"The bell hangs below a branch.", "The gust blew Jay's feather away.", "The branch touched the bell."},
   {"Blue Jay pulled the rope.", "Wind knocked a branch into it.", "Capybara rang it for lunch."}, 1, 2,
   "Who saw the branch make contact?", {"The wind rang the bell all by itself.", "The bell is getting a quieter spot."}},

  {"The vanishing trail", {"You see tracks that stop at the brook.", "Jay thinks the rabbit jumped across."},
   {"Read the tracks", "Ask Chipmunk", "Ask Capybara"}, {3,4,5},
   {{"The prints stop at a flat rock.", "A dragged leafy line keeps going.", "There are no prints on the far bank."},
    {"Rabbit boarded a leafy stick raft.", "I saw it drift around the bend.", "The rabbit stayed dry."},
    {"I was swimming downstream.", "A rabbit floated past on a raft.", "It waved both ears at me."}},
   {"No footprints on the far bank.", "Chipmunk saw the rabbit board.", "Capybara saw a raft downstream."},
   {"Rabbit jumped over the brook.", "Rabbit went back up the trail.", "Rabbit floated away on a raft."}, 2, 1,
   "Who saw Rabbit climb onto the raft?", {"A leafy raft carried Rabbit downstream.", "Jay calls it the first forest ferry."}},

  {"The empty feeder", {"The seed feeder emptied before sunrise.", "Can you tell where the seeds went?"},
   {"Check the ground", "Ask Capybara", "Ask Blue Jay"}, {2,5,6},
   {{"Seeds lie in a line beneath the feeder.", "Its little trap door hangs open.", "The chain and roof are still intact."},
    {"A cold gust shook that feeder hard.", "I heard seeds hit the ground.", "The tray was empty right after."},
    {"My flock got here later in the day.", "We couldn't reach the old feeder.", "We found plenty on the ground."}},
   {"The loose door is hanging open.", "The feeder shook in a strong gust.", "The flock arrived after sunrise."},
   {"Wind shook the seeds out.", "Jay's flock ate them at dawn.", "A squirrel carried the feeder off."}, 0, 1,
   "Who saw when the feeder shook and emptied?", {"The loose door spilled the seeds.", "Now the birds can eat from the ground."}},

  {"Red marks on the stump", {"Bright red marks appeared on the stump.", "Jay wonders if someone left a warning."},
   {"Look at the marks", "Ask Blue Jay", "Ask Chipmunk"}, {10,6,4},
   {{"The red spots are sticky and sweet.", "Small berry seeds dot the bark.", "A few spots ran down the stump."},
    {"A berry basket tipped yesterday.", "I saw it beside this stump.", "It was almost full when it fell."},
    {"I helped pick up the spilled fruit.", "Some berries had already burst.", "The berries were very ripe."}},
   {"The marks contain berry seeds.", "A berry basket tipped there.", "Some spilled berries had burst."},
   {"A bird wrote a warning.", "Spilled berries stained the bark.", "Red leaves scratched the wood."}, 1, 0,
   "Which clue shows what was inside the marks?", {"Ripe berries left a sticky red stain.", "The stump smells like jam."}},

  {"The traveling feather", {"A feather from the nest reached the brook.", "Jay suspects someone took it."},
   {"Inspect the bank", "Ask Blue Jay", "Ask Chipmunk"}, {9,6,4},
   {{"A clean feather is caught on a reed.", "There are no footprints nearby.", "The tall grass bends toward water."},
    {"I shed an old feather near the nest.", "A gust caught it before it landed.", "I watched it fly past the stump."},
    {"I was right at the stream.", "A feather blew over my head.", "It settled gently on the reeds."}},
   {"The reed held an unmarked feather.", "Jay saw a gust pick up the feather.", "It blew past Chipmunk into the reeds."},
   {"Capybara took it for bedding.", "A gust carried it to the brook.", "Someone dropped it from a boat."}, 1, 1,
   "Who saw what first set the feather in motion?", {"It was a windy day for a loose feather.", "It will make a fine nest lining now."}},

  {"The blocked brook", {"The shallow trail is suddenly flooded.", "Jay saw Capybara near the crossing."},
   {"Check the current", "Ask Chipmunk", "Ask Capybara"}, {8,4,5},
   {{"Water backs up behind a fallen branch.", "The branch lies across both rocks.", "A pile of leaves fills the gaps."},
    {"The rain brought that branch down.", "It wedged between those rocks.", "The trail flooded right afterward."},
    {"I came when I heard it crack.", "I waded out to check the trail.", "I didn't move the branch."}},
   {"Water backs up behind the branch.", "The branch fell during rain.", "Capybara arrived after it fell."},
   {"Capybara built a dam.", "The rocks sank into the stream.", "A fallen branch dammed the brook."}, 2, 0,
   "Which clue shows what holds the water back?", {"A fallen branch blocked the stream.", "Capybara is helping clear a channel."}},
};

struct NewsDesk {
  enum class Page : uint8_t { Brief, Sources, Evidence, Verdict, Proof, Result };
  static constexpr unsigned caseCount=sizeof(newsCases)/sizeof(newsCases[0]);
  static constexpr uint16_t ink=0x1124, panel=0x2228, cream=0xFF57,
      soft=0xC638, gold=0xDE45, positive=0x654D, coral=0xFD8B;
  bool completed=false;
  uint8_t order[caseCount]{}, round=0, inspected=0, reading=0, errors=0, scoops=0;
  uint8_t choices[3]{}, lastWrong=3;
  bool proofWrong=false;
  Page page=Page::Brief;

  const NewsCase& current() const {return newsCases[order[round]];}

  void begin(uint32_t seed,bool story,uint8_t season) {
    (void)story;
    *this=NewsDesk{};
    uint32_t random=seed ? seed : 1;
    for(unsigned i=0;i<caseCount;i++)order[i]=i;
    for(unsigned i=caseCount-1;i>0;i--) {
      random^=random<<13; random^=random>>17; random^=random<<5;
      const unsigned j=random%(i+1);
      const uint8_t tmp=order[i];order[i]=order[j];order[j]=tmp;
    }
    for(int i=0;i<3;i++)choices[i]=(i+(seed+season)%3)%3;
  }

  void step(uint32_t ms) {(void)ms;}

  void publish() {
    if(!errors)++scoops;
    page=Page::Result;
  }

  void tap(int x,int y) {
    if(completed || x<8 || x>=312 || y<22 || y>196)return;
    switch(page) {
      case Page::Brief:
        if(x>=162 && y>=145 && y<190)page=Page::Sources;
        break;
      case Page::Sources:
        if(y>=69 && y<111 && x<108)reading=0;
        else if(y>=69 && y<111 && x<212)reading=1;
        else if(y>=69 && y<111)reading=2;
        else {
          if(x>=162 && y>=154 && y<194 && inspected==7)page=Page::Verdict;
          return;
        }
        page=Page::Evidence;
        inspected|=1u<<reading;
        break;
      case Page::Evidence:
        if(x>=162 && y>=147 && y<191)page=Page::Sources;
        break;
      case Page::Verdict:
        if(x<110 && y>=158 && y<=194) {page=Page::Sources;return;}
        if(y<44 || y>=155)return;
        {
          const int row=(y-44)/37;
          if(choices[row]==current().correct) {
            lastWrong=3;
            if(round>=2) {proofWrong=false;page=Page::Proof;}
            else publish();
          } else {
            lastWrong=row;
            if(errors<255)++errors;
          }
        }
        break;
      case Page::Proof:
        if(x<110 && y>=158 && y<=194) {page=Page::Sources;return;}
        if(y<44 || y>=155)return;
        if((y-44)/37==current().proof)publish();
        else {
          proofWrong=true;
          if(errors<255)++errors;
        }
        break;
      case Page::Result:
        if(x<162 || y<145 || y>=190)return;
        if(round==3) {completed=true;return;}
        ++round;inspected=errors=0;lastWrong=3;
        {
          const uint8_t first=choices[0];choices[0]=choices[1];choices[1]=choices[2];choices[2]=first;
        }
        page=Page::Brief;
        break;
    }
  }

  template<class C>
  static void button(C& c,int x,int y,int w,int h,const char* text,bool active) {
    c.round(x,y,w,h,6,active ? 0xB645 : 0x3C4C);
    c.text(x+10,y+(h-8)/2,text,active ? ink : cream);
  }

  template<class C>
  void draw(C& c) const {
    c.fill(0,22,320,175,ink);
    const auto& item=current();
    char number[24];
    snprintf(number,sizeof(number),"Story %u / 4",unsigned(round+1));
    if(page==Page::Brief || page==Page::Result) {
      c.round(10,28,300,165,8,panel);
      c.icon(6,23,39);
      const char* title=page==Page::Brief ? item.title : "Story published!";
      int titleLen=0;while(title[titleLen])++titleLen;
      const int titleSize=titleLen<=20 ? 2 : 1;
      c.text(65,titleSize==2 ? 42 : 46,title,cream,titleSize);
      c.text(66,63,number,soft);
      const char* const* lines=page==Page::Brief ? item.rumor : item.ending;
      c.text(22,93,lines[0],cream);
      c.text(22,113,lines[1],cream);
      if(page==Page::Result) {
        snprintf(number,sizeof(number),"First-try scoops: %u",unsigned(scoops));
        c.text(22,135,number,positive);
      }
      button(c,162,145,137,45,page==Page::Brief ? "Find clues" :
                                  (round==3 ? "Finish" : "Next story"),true);
      return;
    }
    if(page==Page::Evidence) {
      c.round(10,29,300,163,8,panel);
      c.icon(item.icon[reading],22,39);
      c.text(65,43,item.source[reading],cream,2);
      c.text(65,62,"Added to your notebook",positive);
      for(int i=0;i<3;i++)c.text(22,88+i*15,item.evidence[reading][i],cream);
      button(c,162,147,137,44,"Notebook",true);
      return;
    }
    if(page==Page::Proof) {
      c.text(10,28,item.proofPrompt,cream);
      for(int row=0;row<3;row++) {
        c.round(9,44+row*37,302,34,6,panel);
        c.text(20,57+row*37,item.note[row],cream);
      }
      button(c,10,158,100,36,"Notebook",false);
      c.text(122,167,proofWrong ? "Look for direct evidence." : "Jay needs proof for the paper.",proofWrong ? coral : soft);
      if(proofWrong)c.text(122,180,"Read the question again.",soft);
      return;
    }
    if(page==Page::Verdict) {
      c.text(10,28,"Which story fits all your clues?",cream);
      for(int row=0;row<3;row++) {
        bool wrong=lastWrong==row;
        c.round(9,44+row*37,302,34,6,wrong ? 0x6147 : panel);
        c.text(20,57+row*37,item.answer[choices[row]],wrong ? coral : cream);
      }
      button(c,10,158,100,36,"Notebook",false);
      if(lastWrong<3) {
        c.text(122,167,"Try another story.",coral);
        c.text(122,180,"Your clues are in the notebook.",soft);
      } else c.text(122,174,"Tap a story to publish it.",soft);
      return;
    }

    c.text(10,28,number,soft);
    c.text(10,47,"Tap all three sources to collect clues.",cream);
    for(int i=0;i<3;i++) {
      const int x=8+i*104;
      c.round(x,69,96,41,6,panel);
      c.icon(item.icon[i],x+4,73);
      const char* labels[]={"Clue","Witness","Witness"};
      c.text(x+42,88,labels[i],(inspected&(1u<<i)) ? positive : cream);
      if(inspected&(1u<<i))c.circle(x+82,78,3,positive);
    }
    for(int i=0;i<3;i++) if(inspected&(1u<<i)) {
      const int knownBefore = ((i>0 && (inspected&1)) ? 1 : 0) + ((i>1 && (inspected&2)) ? 1 : 0);
      c.circle(14,117+11*knownBefore,2,gold);
      c.text(22,114+11*knownBefore,item.note[i],soft);
    }
    if(inspected==7)button(c,162,154,137,40,"Choose story",true);
    else c.text(10,171,"Your notebook fills as you investigate.",soft);
  }
};

} // namespace forest
