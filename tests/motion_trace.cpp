#include "../firmware/include/Game.h"
#include <iostream>
using namespace forest;
void emit(Game& g,int age) {std::cout<<age<<","<<g.x<<","<<g.y<<","<<g.camera()<<","<<g.frame()<<","<<g.mirror()<<","<<g.night<<"\n";}
int main(){
 for(int age=0;age<2;age++){
  Game g;g.stage=age==0 ? Stage::Medium : Stage::Adult;g.action(Motion::Wave);
  for(int i=0;i<20;i++){emit(g,age);g.step(90);}
  g.flyTo(565,GROUND_Y);while(g.moving()){emit(g,age);g.step(90);}
  g.flyTo(75,GROUND_Y);while(g.moving()){emit(g,age);g.step(90);}
  g.night=true;g.flyTo(PERCH_X,PERCH_Y,true);while(g.moving()){emit(g,age);g.step(90);}
  for(int i=0;i<20;i++){emit(g,age);g.step(90);}
 }
}
