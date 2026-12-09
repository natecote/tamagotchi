#pragma once
#include <stdint.h>
#include <stdio.h>

namespace forest {

struct OwlPost {
  enum class Page : uint8_t { Brief, Plan, Fly, Mail, RoundDone };
  struct Landmark { int x, y; const char* name; int icon; };

  static Landmark landmark(int id) {
    const Landmark landmarks[] = {
      {35, 106, "Nest", 11}, {112, 86, "Chipmunk", 4},
      {207, 86, "Blue Jay", 6}, {284, 106, "Capybara", 5},
      {112, 143, "Stump", 10}, {207, 143, "Brook", 8}
    };
    return landmarks[id];
  }

  static constexpr uint16_t ink=0x1124, panel=0x2228, light=0xFFE0,
      cream=0xFF57, muted=0xBDB1, green=0x64ED, pathColor=0x7C6A;

  bool completed=false, story=false;
  uint8_t season=0, round=0, current=0, mailCount=0, delivered=0;
  uint8_t mail[3]{}, planned[4]{}, planCount=0, flightLeg=0, flightOrigin=0, energy=5;
  uint8_t rests=0;
  uint16_t earned=0;
  uint32_t random=1, flightMs=0;
  Page page=Page::Brief;
  const char* message="Choose a trail on the map.";

  uint32_t next() {
    random ^= random<<13; random ^= random>>17; random ^= random<<5;
    return random;
  }

  void begin(uint32_t seed,bool inStory,uint8_t seasonIndex) {
    *this=OwlPost{};
    random=seed ? seed : 1;
    story=inStory;
    season=seasonIndex%4;
    setupRound();
  }

  void setupRound() {
    current=0;
    planCount=0;
    delivered=0;
    flightLeg=0;
    rests=0;
    energy=5;
    mailCount=round==0 ? 1 : (round==1 ? 2 : 3);
    mail[0]=1; mail[1]=2; mail[2]=3;
    for(int i=2;i>0;i--) {
      const int j=next()%(i+1);
      const uint8_t saved=mail[i]; mail[i]=mail[j]; mail[j]=saved;
    }
    page=Page::Brief;
    message="Tap connected stops to plan.";
  }

  static bool shortcut(int a,int b) {
    return (a==1 && b==5) || (a==5 && b==1);
  }

  static bool edge(int a,int b) {
    if(a>b) {int temp=a; a=b; b=temp;}
    return (a==0 && (b==1 || b==4)) ||
           (a==1 && (b==2 || b==4 || b==5)) ||
           (a==2 && (b==3 || b==5)) ||
           (a==3 && b==5) || (a==4 && b==5);
  }

  bool windy() const {
    return round==2 || (round==3 && (season%2)==1);
  }

  int cost(int a,int b) const {
    if(shortcut(a,b)) return windy() ? 3 : 1;
    return ((a==1 && b==2) || (a==2 && b==1)) ? 2 : 1;
  }

  unsigned plannedCost() const {
    int prev=current;
    unsigned sum=0;
    for(int n=0;n<planCount;n++) {sum+=cost(prev,planned[n]); prev=planned[n];}
    return sum;
  }

  bool waitingAt(int node) const {
    for(int i=0;i<mailCount;i++) if(mail[i]==node && !(delivered&(1u<<i)))return true;
    return false;
  }

  void chooseStop(int node) {
    if(planCount && planned[planCount-1]==node) {
      --planCount;
      message="Last stop removed.";
      return;
    }
    const int last=planCount ? planned[planCount-1] : current;
    if(!edge(last,node) || (shortcut(last,node) && round==0)) {
      message="Follow a line from the last stop.";
      return;
    }
    if(planCount==4) {message="Four stops planned. Fly or undo."; return;}
    if(plannedCost()+cost(last,node)>energy) {
      message="Not enough wing power. Undo or rest.";
      return;
    }
    planned[planCount++]=node;
    message=waitingAt(node) ? "Letter due here. Fly to land." : "Add a stop or tap Fly.";
  }

  void launch() {
    if(!planCount) {message="Tap a connected stop first."; return;}
    energy-=plannedCost();
    flightLeg=0;
    flightOrigin=current;
    flightMs=0;
    page=Page::Fly;
  }

  void step(uint32_t ms) {
    while(page==Page::Fly && ms) {
      const uint32_t left=980-flightMs;
      if(ms<left) {flightMs+=ms; return;}
      ms-=left;
      flightMs=0;
      current=planned[flightLeg++];
      if(waitingAt(current)) {
        page=Page::Mail;
        message="Which envelope goes here?";
      } else if(flightLeg==planCount) {
        planCount=0;
        page=Page::Plan;
        message="Landed! A gold stop has mail due.";
      }
    }
  }

  void handoff(int slot) {
    if(slot>=mailCount || delivered&(1u<<slot))return;
    if(mail[slot]!=current) {message="Check the name on the envelope."; return;}
    delivered|=1u<<slot;
    earned+=10+energy;
    if(delivered==(1u<<mailCount)-1) {
      if(!rests)earned+=5;
      planCount=0;
      page=Page::RoundDone;
      message=story ? "The invitations made it!" : "Every letter found its home!";
    } else if(flightLeg<planCount) {
      page=Page::Fly;
    } else {
      planCount=0;
      page=Page::Plan;
      message="Delivered! Pick another gold stop.";
    }
  }

  void tap(int x,int y) {
    if(completed || x<0 || x>319 || y<22 || y>196)return;
    if(page==Page::Brief || page==Page::RoundDone) {
      if(x<174 || x>304 || y<148 || y>190)return;
      if(page==Page::Brief)page=Page::Plan;
      else if(round==3)completed=true;
      else {++round; setupRound();}
      return;
    }
    if(page==Page::Mail) {
      if(y<98 || y>=163 || x<8 || x>=311)return;
      handoff((x-8)/103);
      return;
    }
    if(page==Page::Fly)return;
    if(y>=163 && y<=194) {
      if(x>=10 && x<100) {
        if(planCount)--planCount;
        message="Tap a stop to plan a trail.";
      } else if(x>=106 && x<206) {
        if(energy<5 && rests<255)++rests;
        energy=5;
        message="Wing power is full.";
      } else if(x>=214 && x<=309) launch();
      return;
    }
    int closest=-1, distance=100000;
    for(int i=0;i<6;i++) {
      auto stop=landmark(i);
      const int dx=x-stop.x,dy=y-stop.y,d=dx*dx+dy*dy;
      if(d<distance && d<=22*22) {closest=i;distance=d;}
    }
    if(closest>=0)chooseStop(closest);
  }

  template<class Canvas>
  static void button(Canvas& canvas,int x,int y,int w,int h,const char* title,bool primary) {
    canvas.round(x,y,w,h,6,primary ? 0xB645 : 0x3C4C);
    canvas.text(x+9,y+(h-8)/2,title,primary ? 0x1124 : cream);
  }

  template<class Canvas>
  void draw(Canvas& canvas) const {
    canvas.fill(0,22,320,175,ink);
    char counter[28];
    if(page==Page::Brief || page==Page::RoundDone) {
      canvas.round(12,30,296,161,9,panel);
      canvas.icon(0,23,42);
      snprintf(counter,sizeof(counter),"Delivery %u / 4",unsigned(round+1));
      const char* briefTitles[]={"First delivery", "An extra envelope", "Gusty trails", "Across the forest"};
      canvas.text(65,43,page==Page::Brief ? briefTitles[round] : "Letters delivered",cream,2);
      canvas.text(66,66,counter,muted);
      if(page==Page::Brief) {
        canvas.text(23,92,story ? "Bring picnic invitations to our friends." : "Bring the envelopes to the right friends.",cream);
        canvas.text(23,112,round==0 ? "Tap linked stops. Fly to the gold one." :
                        (windy() ? "The dotted crosswind trail costs 3 power." : "The dotted shortcut costs 1 wing power."),muted);
        canvas.text(23,128,round==0 ? "Rest to refill. No rests earns a bonus." :
                         "Pass gold stops to deliver along the way.",muted);
      } else {
        canvas.text(23,95,message,cream);
        snprintf(counter,sizeof(counter),"Post points: %u",unsigned(earned));
        canvas.text(23,113,counter,muted);
        if(!rests)canvas.text(23,128,"+5 points for a trip with no rests.",green);
      }
      button(canvas,174,148,130,42,page==Page::Brief ? "Open map" :
                                      (round==3 ? "Finish" : "Next delivery"),true);
      return;
    }
    if(page==Page::Mail) {
      canvas.round(9,27,302,163,8,panel);
      const auto stop=landmark(current);
      canvas.icon(stop.icon,18,36);
      canvas.text(57,38,stop.name,cream,2);
      canvas.text(57,63,message,muted);
      for(int i=0;i<mailCount;i++) if(!(delivered&(1u<<i))) {
        const int x=8+i*103;
        canvas.round(x+4,98,94,63,7,0x3C4C);
        canvas.icon(0,x+35,102);
        canvas.text(x+10,140,landmark(mail[i]).name,cream);
      }
      canvas.text(20,174,"Tap the envelope with the matching name.",muted);
      return;
    }

    snprintf(counter,sizeof(counter),"Wing power %u/5",unsigned(energy));
    canvas.text(11,27,counter,cream);
    snprintf(counter,sizeof(counter),"Delivery %u/4",unsigned(round+1));
    canvas.text(224,27,counter,cream);
    if(page==Page::Fly)canvas.text(11,41,"Follow the trail to your next landing.",cream);
    else canvas.text(11,41,message,cream);
    for(int a=0;a<6;a++) for(int b=a+1;b<6;b++) {
      if(!edge(a,b) || (shortcut(a,b) && round==0))continue;
      const auto p=landmark(a),q=landmark(b);
      if(shortcut(a,b)) {
        for(int s=0;s<10;s+=2) canvas.line(p.x+(q.x-p.x)*s/10,p.y+(q.y-p.y)*s/10,
                                p.x+(q.x-p.x)*(s+1)/10,p.y+(q.y-p.y)*(s+1)/10,windy() ? 0xF927 : green);
      } else canvas.line(p.x,p.y,q.x,q.y,pathColor);
    }
    int prev=page==Page::Fly ? flightOrigin : current;
    for(int i=0;i<planCount;i++) {
      const auto p=landmark(prev),q=landmark(planned[i]);
      canvas.line(p.x,p.y,q.x,q.y,light);
      canvas.line(p.x,p.y+1,q.x,q.y+1,light);
      prev=planned[i];
    }
    for(int i=0;i<6;i++) {
      const auto stop=landmark(i);
      canvas.circle(stop.x,stop.y,19,waitingAt(i) ? 0xDE45 : (i==current ? green : pathColor));
      canvas.circle(stop.x,stop.y,16,panel);
      canvas.icon(stop.icon,stop.x-16,stop.y-16);
      if(i==current && page==Page::Plan)canvas.circle(stop.x-13,stop.y-11,4,green);
      const int labelWidth=(i==1 || i==3 ? 8 : (i==2 ? 8 : (i==0 ? 4 : 5)))*6;
      canvas.text(stop.x-labelWidth/2,stop.y-28,stop.name,cream);
    }
    if(page==Page::Fly) {
      const auto a=landmark(flightLeg ? planned[flightLeg-1] : flightOrigin),b=landmark(planned[flightLeg]);
      const int f=int(flightMs);
      const int x=a.x+(b.x-a.x)*f/980;
      int feet=a.y+(b.y-a.y)*f/980-14*4*f*(980-f)/(980*980);
      // An owl pose reaches 80px above its foot anchor.
      if(feet<102)feet=102;
      canvas.owl(x,feet,true,b.x<a.x);
      canvas.text(11,179,"Flying...",muted);
    } else {
      button(canvas,10,165,90,30,"Undo",false);
      button(canvas,106,165,100,30,"Rest",false);
      button(canvas,214,165,96,30,"Fly",true);
      if(planCount) {
        const auto p=landmark(planned[planCount-1]);
        canvas.circle(p.x+14,p.y-12,4,light);
      }
    }
  }
};

} // namespace forest
