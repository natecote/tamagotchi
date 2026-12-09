#pragma once
#include <stdint.h>
#include <string.h>

namespace forest {

// Water follows mutually connected channel arms. A winning layout must supply
// every pond without opening a leak or letting water enter the marked trail.
struct RiverWorks {
  static constexpr int Cols=5, Rows=3, Cells=Cols*Rows;
  static constexpr int GridX=45, GridY=48, TileW=46, TileH=36;
  static constexpr uint8_t North=1, East=2, South=4, West=8;
  static constexpr int PuzzleCount=6;
  enum class Phase : uint8_t { Build, Testing, Retry, Passed };
  enum class Issue : uint8_t { None, Blocked, Trail, Leak, Pond };

  struct Layout {
    const char* title;
    // Hex strings are the solved channel masks, row by row, N/E/S/W = 1/2/4/8.
    const char* channels;
    const char* locks;
    uint8_t inlet;
    uint8_t ponds;
    int8_t trail;
  };
  static const Layout& layout(int index) {
    static constexpr Layout all[PuzzleCount]={
      {"The first pond",  "00000" "aaaaa" "00000", "00000" "10001" "00000", 1,2,-1},
      {"Round the bend",  "ac000" "03ac0" "0003a", "10000" "00100" "00001", 0,4,-1},
      {"Share the stream","006aa" "aad00" "003aa", "00001" "10000" "00001", 1,5,-1},
      {"Save the trail",  "06aaa" "ad000" "03aaa", "00001" "10000" "00001", 1,5,7},
      {"The lower ford",  "006aa" "007aa" "aa900", "00001" "00001" "10000", 2,3,6},
      {"Picnic crossing", "ac06a" "03ad0" "0003a", "10000" "00100" "00001", 0,5,2},
    };
    return all[index];
  }

  struct Flow {
    uint8_t reached=0;
    uint8_t steps=0;
    int8_t distance[Cells];
    int8_t spill=-1;
    Issue issue=Issue::None;
    bool won() const { return issue==Issue::None; }
  };

  bool completed=false;
  bool storyMode=false;
  bool mirrored=false;
  uint8_t season=0;
  uint8_t puzzle=0, inlet=0, ponds=0;
  int8_t trail=-1, hint=-1;
  uint32_t random=1, elapsed=0;
  uint8_t channel[Cells]{}, solved[Cells]{};
  bool locked[Cells]{};
  Phase phase=Phase::Build;
  Flow flow{};

  static uint8_t rotate(uint8_t mask) { return uint8_t(((mask<<1)|(mask>>3))&15); }
  static uint8_t verticalMirror(uint8_t mask) {
    return uint8_t((mask&(East|West)) | ((mask&North)<<2) | ((mask&South)>>2));
  }
  static uint8_t decode(char hex) { return hex<='9' ? uint8_t(hex-'0') : uint8_t(hex-'a'+10); }
  static int centerX(int position) { return GridX+(position%Cols)*TileW+TileW/2; }
  static int centerY(int position) { return GridY+(position/Cols)*TileH+TileH/2; }
  uint32_t nextRandom() {
    random^=random<<13; random^=random>>17; random^=random<<5;
    return random;
  }
  void begin(uint32_t seed,bool story,uint8_t currentSeason) {
    *this=RiverWorks{};
    random=seed ? seed : 1;
    storyMode=story;
    season=currentSeason;
    prepare();
  }
  void prepare() {
    const Layout& source=layout(puzzle);
    mirrored=(nextRandom()&1)!=0;
    inlet=mirrored ? Rows-1-source.inlet : source.inlet;
    ponds=mirrored ? verticalMirror(source.ponds) : source.ponds;
    trail=-1;
    for(int i=0;i<Cells;++i) {
      int original=mirrored ? (Rows-1-i/Cols)*Cols+i%Cols : i;
      uint8_t mask=decode(source.channels[original]);
      solved[i]=mirrored ? verticalMirror(mask) : mask;
      locked[i]=source.locks[original]=='1';
      if(original==source.trail) trail=int8_t(i);
      channel[i]=solved[i];
      if(channel[i] && !locked[i]) {
        unsigned turns=nextRandom()%4;
        if(puzzle==0) turns=1;
        while(turns--) channel[i]=rotate(channel[i]);
      }
    }
    // Even an unusually lucky seed leaves at least one gate that needs a turn.
    if(evaluate().won()) for(int i=0;i<Cells;++i) {
      if(channel[i] && !locked[i]) { channel[i]=rotate(channel[i]); break; }
    }
    phase=Phase::Build;
    hint=-1;
    elapsed=0;
  }
  Flow evaluate() const {
    Flow result{};
    for(auto& d:result.distance) d=-1;
    const int source=inlet*Cols;
    if(!(channel[source]&West)) { result.issue=Issue::Blocked; result.spill=int8_t(source); return result; }
    constexpr int dx[]={0,1,0,-1};
    constexpr int dy[]={-1,0,1,0};
    int queue[Cells], first=0, last=0;
    result.distance[source]=0;
    queue[last++]=source;
    while(first<last) {
      int i=queue[first++], x=i%Cols,y=i/Cols;
      uint8_t distance=uint8_t(result.distance[i]);
      if(distance>result.steps) result.steps=distance;
      for(int direction=0;direction<4;++direction) {
        if(!(channel[i]&(1<<direction))) continue;
        int nx=x+dx[direction], ny=y+dy[direction];
        if(nx>=0 && nx<Cols && ny>=0 && ny<Rows) {
          int n=ny*Cols+nx;
          if(n==trail) { result.issue=Issue::Trail;result.spill=int8_t(n); }
          if(!(channel[n]&(1<<((direction+2)%4)))) {
            if(result.issue!=Issue::Trail) { result.issue=Issue::Leak;result.spill=int8_t(i); }
          } else if(result.distance[n]<0) {
            result.distance[n]=int8_t(distance+1);
            queue[last++]=n;
          }
        } else if(nx==Cols && (ponds&(1<<y))) {
          result.reached|=uint8_t(1<<y);
        } else if(!(i==source && nx==-1)) {
          if(result.issue!=Issue::Trail) { result.issue=Issue::Leak;result.spill=int8_t(i); }
        }
      }
    }
    if(result.issue==Issue::None && result.reached!=ponds) result.issue=Issue::Pond;
    return result;
  }
  void step(uint32_t ms) {
    if(phase!=Phase::Testing) return;
    const uint32_t finish=500+uint32_t(flow.steps+1)*125;
    if(ms>=finish-elapsed) { elapsed=finish;phase=flow.won() ? Phase::Passed : Phase::Retry; }
    else elapsed+=ms;
  }
  void tap(int x,int y) {
    if(completed || phase==Phase::Testing) return;
    if(y>=160 && y<197) {
      if(x>=13 && x<154) {
        if(phase==Phase::Passed) {
          if(puzzle+1==PuzzleCount) completed=true;
          else { ++puzzle;prepare(); }
        } else { flow=evaluate();hint=-1;elapsed=0;phase=Phase::Testing; }
      } else if(x>=167 && x<307 && phase!=Phase::Passed) {
        // Highlight the first incorrect unlocked gate. The turn still belongs to the player.
        for(int i=0;i<Cells;++i) if(channel[i]!=solved[i] && !locked[i]) { hint=int8_t(i);break; }
      }
      return;
    }
    if(phase==Phase::Passed || x<GridX || x>=GridX+Cols*TileW || y<GridY || y>=GridY+Rows*TileH) return;
    int cell=((y-GridY)/TileH)*Cols+(x-GridX)/TileW;
    if(channel[cell] && !locked[cell]) {
      channel[cell]=rotate(channel[cell]);
      if(cell==hint && channel[cell]==solved[cell]) hint=-1;
      phase=Phase::Build;
    }
  }

  template<class Canvas> void draw(Canvas& c) const {
    constexpr uint16_t Ink=0x1925, Cream=0xff57, Gold=0xee08, Muted=0xb5b2;
    constexpr uint16_t Frame=0x3b49, Fixed=0x3187, Gate=0x434b, Wood=0x9c4b;
    constexpr uint16_t Water=0x4dbd, DarkWater=0x2253, Moss=0x3ca9, Warning=0xfb0c;
    c.fill(0,22,320,175,Ink);
    c.text(12,24,layout(puzzle).title,Cream);
    char counter[]={'B','o','a','r','d',' ','1','/','6',0};
    counter[6]=char('1'+puzzle);
    c.text(254,24,counter,Gold);
    const char* guidance= "Tap a gate to turn it. Then test.";
    if(puzzle==0 && storyMode) guidance="Turn the gates to drain the picnic trail.";
    if(puzzle>=3) guidance="Fill both ponds. Keep the trail dry.";
    if(phase==Phase::Testing) guidance="Here comes the water...";
    if(phase==Phase::Retry) {
      switch(flow.issue) {
        case Issue::Blocked: guidance="The inlet is blocked. Turn its gate.";break;
        case Issue::Trail: guidance="The trail got wet. Turn water away.";break;
        case Issue::Leak: guidance="Water spilled. Join the open ends.";break;
        default: guidance="A pond is still dry. Check its route.";break;
      }
    }
    if(phase==Phase::Passed) {
      if(puzzle+1==PuzzleCount) guidance=storyMode ? "Both ponds full. Picnic trail open!" : "Both ponds full. The trail is dry!";
      else guidance=trail>=0 ? "Both ponds full. The trail stayed dry!" : "The water made it!";
    }
    if(hint>=0) guidance="Try turning the outlined gate.";
    c.text(12,35,guidance,phase==Phase::Retry ? Warning : Muted);
    c.round(42,47,236,111,5,Frame);
    const bool showFlow=phase!=Phase::Build;
    for(int i=0;i<Cells;++i) {
      int x=centerX(i),y=centerY(i), gx=x-TileW/2,gy=y-TileH/2;
      bool isTrail=i==trail;
      c.round(gx+2,gy+1,TileW-4,TileH-2,4,isTrail ? Wood : (channel[i] ? (locked[i] ? Fixed : Gate) : Ink));
      if(isTrail) {
        c.text(x-15,y-3,"TRAIL",Cream);
        if(showFlow && phase!=Phase::Testing && flow.issue==Issue::Trail)
          c.rect(gx+2,gy+1,TileW-4,TileH-2,Warning);
        continue;
      }
      if(!channel[i]) continue;
      bool wet=showFlow && flow.distance[i]>=0 && (phase!=Phase::Testing || elapsed>=uint32_t(flow.distance[i])*125);
      uint16_t stream=wet ? Water : 0xb574;
      if(channel[i]&North) c.fill(x-3,gy,7,y-gy+1,stream);
      if(channel[i]&East) c.fill(x,y-3,gx+TileW-x,7,stream);
      if(channel[i]&South) c.fill(x-3,y,7,gy+TileH-y,stream);
      if(channel[i]&West) c.fill(gx,y-3,x-gx+1,7,stream);
      c.circle(x,y,4,stream);
      if(wet && phase==Phase::Testing) c.circle(x,y,2,Cream);
      if(locked[i]) c.fill(gx+5,gy+5,4,4,Muted);
      if(i==hint) c.rect(gx+2,gy+1,TileW-4,TileH-2,Gold);
      else if(phase==Phase::Retry && flow.spill==i) c.rect(gx+2,gy+1,TileW-4,TileH-2,Warning);
    }
    int sourceY=centerY(inlet*Cols);
    c.fill(32,sourceY-3,13,7,Water);
    c.icon(8,5,sourceY-16);
    for(int row=0;row<Rows;++row) if(ponds&(1<<row)) {
      int y=centerY(row*Cols+Cols-1);
      int last=row*Cols+Cols-1;
      bool wet=showFlow && (flow.reached&(1<<row)) && (phase!=Phase::Testing || elapsed>=uint32_t(flow.distance[last]+1)*125);
      c.fill(275,y-3,10,7,wet ? Water : DarkWater);
      c.round(282,y-10,25,20,8,wet ? Water : DarkWater);
      if(wet) c.line(286,y-2,302,y-2,Cream);
    }
    const char* action=phase==Phase::Passed ? (puzzle+1==PuzzleCount ? "Finish" : "Next pond") : "Test water";
    c.round(13,161,141,34,6,phase==Phase::Testing ? Frame : Moss);
    c.text(83-int(strlen(action))*6,170,action,Cream,2);
    if(phase!=Phase::Passed) {
      c.round(167,161,140,34,6,phase==Phase::Testing ? Frame : Fixed);
      c.text(212,170,"Hint",Cream,2);
    } else {
      c.icon(5,170,163);
      c.text(207,174,"Great work!",Gold);
    }
  }
};
}
