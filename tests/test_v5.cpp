#include "../firmware/include/Seasons.h"
#include "../firmware/include/SaveFormat.h"
#include <cassert>
#include <cstring>
#include <set>
#include <string>
#include <iostream>
using namespace forest;
int main() {
 Game g;assert(seasonFor(g)==Season::Spring);
 std::set<std::string> paths;
 for(int n=0;n<72;n++) {
  assert(uint8_t(seasonFor(g))==n%4);
  auto day=seasonPath(seasonFor(g),false),night=seasonPath(seasonFor(g),true);
  assert(strcmp(day,night));paths.insert(day);paths.insert(night);
  uint8_t record[SAVE_SIZE];uint32_t seq;Game restored;encodeSave(g,42,record);
  assert(decodeSave(record,restored,seq)&&seq==42&&seasonFor(restored)==seasonFor(g));
  auto target=goal(g.stage);g.naps=target.naps;g.games=target.games;g.feeds=target.feeds;g.care=target.care;g.stageMs=target.seconds*1000;
  assert(g.advance());
 }
 assert(paths.size()==8);
 g.generation=0xffffffffu;
 for(int s=0;s<6;s++){g.stage=Stage(s);assert(uint8_t(seasonFor(g))==((uint64_t(g.generation)-1)*6+s)%4);}
 std::cout<<"PASS v5: 72 consecutive season transitions, all eight day/night paths, saved-stage restoration and maximum-family arithmetic.\n";
}
