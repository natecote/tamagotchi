#pragma once
#include "Game.h"
namespace forest {
enum class Season : uint8_t { Spring, Summer, Fall, Winter };
inline Season seasonFor(const Game& g) {
 // Six milestones per family; continue rotating across the next baby's arrival.
 return Season(((uint64_t(g.generation)-1)*6+uint8_t(g.stage))%4);
}
inline const char* seasonName(Season s) {
 const char* names[]={"Spring","Summer","Fall","Winter"};return names[uint8_t(s)];
}
inline const char* seasonPath(Season s,bool night) {
 const char* paths[4][2]={
  {"/forest/spring-day.vbg","/forest/spring-night.vbg"},
  {"/forest/forest-day.vbg","/forest/forest-night.vbg"},
  {"/forest/fall-day.vbg","/forest/fall-night.vbg"},
  {"/forest/winter-day.vbg","/forest/winter-night.vbg"}
 };
 return paths[uint8_t(s)][night ? 1 : 0];
}
}
