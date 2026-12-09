#include "OwlPost.h"
#include "NewsDesk.h"
#include <assert.h>
#include <limits.h>
#include <string.h>

struct CanvasBounds {
  static void check(int x,int y,int w,int h) {
    if(!(x>=0 && y>=22 && w>0 && h>0 && x+w<=320 && y+h<=197)) {
      fprintf(stderr,"Outside play area: %d,%d %dx%d\n",x,y,w,h);
      assert(false);
    }
  }
  void fill(int x,int y,int w,int h,uint16_t) {check(x,y,w,h);}
  void round(int x,int y,int w,int h,int,uint16_t) {check(x,y,w,h);}
  void circle(int x,int y,int r,uint16_t) {check(x-r,y-r,2*r+1,2*r+1);}
  void line(int x,int y,int x2,int y2,uint16_t) {check(x,y,1,1);check(x2,y2,1,1);}
  void owl(int x,int y,bool,bool) {assert(x>=0 && x<320 && y>=102 && y<=196);}
  void icon(int id,int x,int y) {assert(id>=0 && id<12);check(x,y,32,32);}
  void text(int x,int y,const char* line,uint16_t,int size=1) {check(x,y,strlen(line)*6*size,8*size);}
};

int nextHop(const forest::OwlPost& game,int first,int last) {
  int distance[6], preceding[6];
  bool done[6]{};
  for(int i=0;i<6;++i) {distance[i]=INT_MAX/2;preceding[i]=-1;}
  distance[first]=0;
  for(int i=0;i<6;++i) {
    int from=-1;
    for(int n=0;n<6;++n) if(!done[n] && (from<0 || distance[n]<distance[from]))from=n;
    done[from]=true;
    for(int to=0;to<6;++to) if(game.edge(from,to) && (game.round || !game.shortcut(from,to))) {
      const int sum=distance[from]+game.cost(from,to);
      if(sum<distance[to]) {distance[to]=sum;preceding[to]=from;}
    }
  }
  assert(preceding[last]>=0);
  while(preceding[last]!=first)last=preceding[last];
  return last;
}

int main() {
  using Post=forest::OwlPost;
  using News=forest::NewsDesk;
  CanvasBounds canvas;
  for(uint32_t seed=0;seed<64;seed++) {
    Post post;
    post.begin(seed,seed%2,seed%4);
    for(int round=0;round<=3;round++) {
      assert(!post.completed && post.page==Post::Page::Brief && post.round==round);
      post.draw(canvas);
      post.tap(238,170);
      post.tap(260,180); // Empty plan cannot fly.
      assert(post.page==Post::Page::Plan);
      post.tap(284,106); // Non-adjacent destination cannot be planned.
      assert(!post.planCount);
      for(int i=0;i<post.mailCount;i++) {
        const int dest=post.mail[i];
        if(post.delivered&(1u<<i))continue;
        for(int step=0;post.current!=dest;++step) {
          assert(step<6);
          post.tap(155,180);
          const int next=nextHop(post,post.current,dest);
          auto p=post.landmark(next);
          post.tap(p.x,p.y);
          assert(post.planCount==1);
          post.tap(p.x,p.y); // Undo using the highlighted stop.
          assert(post.planCount==0);
          post.tap(p.x,p.y);
          post.draw(canvas);
          post.tap(260,180);
          assert(post.page==Post::Page::Fly && post.energy<5);
          post.step(490);
          post.draw(canvas);
          assert(post.page==Post::Page::Fly);
          post.step(UINT32_MAX);
          if(post.current!=dest && post.page==Post::Page::Mail) {
            for(int j=i+1;j<post.mailCount;j++) if(post.mail[j]==post.current) {
              // It is valid to deliver out of order. Leave this landing by
              // delivering and then skip its envelope in the usual loop.
              post.tap(20+j*103,125);
              assert(post.delivered&(1u<<j));
              break;
            }
          }
        }
        if(post.delivered&(1u<<i))continue;
        assert(post.page==Post::Page::Mail);
        post.draw(canvas);
        for(int j=i+1;j<post.mailCount;j++) if(!(post.delivered&(1u<<j))) {
          const int delivered=post.delivered;
          post.tap(20+j*103,125);
          assert(post.delivered==delivered && post.page==Post::Page::Mail);
        }
        post.tap(20+i*103,125);
      }
      assert(post.page==Post::Page::RoundDone && post.earned>0);
      post.draw(canvas);
      post.tap(238,170);
    }
    assert(post.completed && post.earned>=90 && post.earned<=155);
    News news;
    news.begin(seed,false,seed%4);
    unsigned seen=0;
    for(int round=0;round<4;round++) {
      const auto& current=news.current();
      assert(!(seen&(1u<<news.order[news.round])));
      seen|=1u<<news.order[news.round];
      news.draw(canvas);
      news.tap(220,172);
      news.tap(220,170);
      assert(news.page==News::Page::Sources); // Cannot guess before investigating.
      for(int clue=0;clue<3;clue++) {
        news.draw(canvas);
        news.tap(50+104*clue,90);
        assert(news.page==News::Page::Evidence && news.reading==clue);
        news.draw(canvas);
        news.tap(220,170);
      }
      assert(news.inspected==7);
      news.draw(canvas);
      news.tap(220,170);
      assert(news.page==News::Page::Verdict);
      int correct=0;
      while(news.choices[correct]!=current.correct)++correct;
      if(round==0) {
        news.tap(155,58+(correct+1)%3*37);
        assert(news.errors==1 && news.page==News::Page::Verdict);
      }
      news.draw(canvas);
      news.tap(155,58+correct*37);
      if(round>=2) {
        assert(news.page==News::Page::Proof);
        news.draw(canvas);
        if(round==2) {
          news.tap(155,58+((current.proof+1)%3)*37);
          assert(news.proofWrong && news.page==News::Page::Proof);
          news.draw(canvas);
        }
        news.tap(155,58+current.proof*37);
      }
      assert(news.page==News::Page::Result);
      news.draw(canvas);
      news.tap(220,170);
    }
    assert(news.completed && news.scoops==2);
  }
  // A planned route stops for both deliveries, even when both are on one flight.
  Post route;
  route.begin(2,true,0);
  route.round=1;
  route.setupRound();
  route.mail[0]=1;
  route.mail[1]=2;
  route.tap(238,170);
  route.tap(112,86);
  route.tap(207,86);
  assert(route.plannedCost()==3);
  route.tap(260,180);
  route.step(2500);
  assert(route.current==1 && route.page==Post::Page::Mail);
  route.tap(20,125);
  assert(route.page==Post::Page::Fly);
  route.draw(canvas);
  route.step(2500);
  assert(route.current==2 && route.page==Post::Page::Mail);
  route.tap(123,125);
  assert(route.page==Post::Page::RoundDone && route.earned==29);
  puts("Owl Post and News Desk: 64 seeded full runs each, wrong answers, UI bounds and progression passed");
}
