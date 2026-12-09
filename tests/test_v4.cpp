#include "../firmware/include/Game.h"
#include "../firmware/include/SaveFormat.h"
#include "../firmware/include/BackgroundWindow.h"
#include "../firmware/include/Landings.h"
#include "../firmware/include/Dialogue.h"
#include "../firmware/include/Shutdown.h"
#include <vector>
#include <cassert>
#include <cstring>
#include <iostream>
using namespace forest;
int main() {
 std::vector<int> order;
 auto run=[&](bool saved,bool armed){order.clear();return prepareShutdown([&]{order.push_back(1);return saved;},[&]{order.push_back(2);},[&]{order.push_back(3);return armed;});};
 assert(run(false,true)==ShutdownResult::SaveFailed&&order==std::vector<int>({1}));
 assert(run(true,false)==ShutdownResult::WakeFailed&&order==std::vector<int>({1,2,3}));
 assert(run(true,true)==ShutdownResult::Ready&&order==std::vector<int>({1,2,3}));
 Game a,b;a.step(60000);for(int i=0;i<6000;i++)b.step(10);
 assert(a.food==68&&a.joy==77&&a.rest==84);
 assert(a.food==b.food&&a.joy==b.joy&&a.rest==b.rest);
 Game c;c.step(4999);assert(c.food==80);c.step(1);assert(c.food==79);
 c.food=15;c.feed();assert(c.food==45);c.joy=15;c.finishGame();assert(c.joy==50);
 c.rest=5;c.motion=Motion::Sleep;c.napMs=0;c.napComplete=false;c.step(19999);assert(c.rest==5);c.step(1);assert(c.rest==55&&c.naps==1);
 float recovered=c.rest;c.step(50000);assert(c.rest==recovered); // one recovery per completed nap
 Game d,e;d.flyTo(PERCH_X,PERCH_Y,true);e=d;d.step(30000);for(int i=0;i<3000;i++)e.step(10);
 assert(d.food==e.food&&d.joy==e.joy&&d.rest==e.rest&&d.naps==e.naps);
 for(int n=1;n<=3;n++){Game g;if(n==1)g.food=35;if(n==2)g.joy=35;if(n==3)g.rest=35;assert(g.needMood()==n);}
 c.food=10;c.joy=10;c.rest=10;assert(c.needMood()==1);c.food=80;assert(c.needMood()==2);c.joy=80;assert(c.needMood()==3);
 for(int width:{640,1280})for(int camera=0;camera<=width-320;camera++) {
  int origin=backgroundOrigin(camera,width);assert(origin>=0&&origin+640<=width&&camera>=origin&&camera+320<=origin+640);
 }
 Game flyer;flyer.flyTo(1224,GROUND_Y);while(flyer.moving())flyer.step(90);assert(flyer.x==1224&&flyer.camera()==960);
 for(const auto& p:LANDINGS){assert(p.y>=PERCH_Y&&p.y<=GROUND_Y);assert(landingAt(p.x,p.y)==&p);flyer.flyTo(p.x,p.y);while(flyer.moving())flyer.step(90);assert(flyer.x==p.x&&flyer.y==p.y);}
 assert(!landingAt(10,10));
 assert(JAY_CHAT_COUNT==20);for(auto& chat:JAY_CHATS)for(auto line:chat)assert(strlen(line)<=46);
 for(int i=0;i<20;i++)for(int j=i+1;j<20;j++)assert(strcmp(JAY_CHATS[i][0],JAY_CHATS[j][0]));
 uint8_t save[SAVE_SIZE];uint32_t seq;Game loaded;encodeSave(c,19,save);assert(decodeSave(save,loaded,seq)&&seq==19&&loaded.food==c.food&&loaded.joy==c.joy&&loaded.rest==c.rest);
 std::cout<<"PASS v4: fixed-point timing and frame independence, recovery and warning priority, sleeping transitions, all background windows, extended flight, landing targets, 20 unique gossip stories, save parity and shutdown save/wake failure guards.\n";
}
