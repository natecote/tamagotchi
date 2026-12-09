#pragma once
#include "Game.h"
#include <string.h>
namespace forest {
inline uint32_t crc32(const uint8_t* data,size_t length) {
  uint32_t crc=0xffffffff;
  for(size_t i=0;i<length;i++) { crc^=data[i]; for(int b=0;b<8;b++) crc=(crc>>1)^(0xedb88320u & (0u-(crc&1))); }
  return ~crc;
}
inline void put32(uint8_t* p,uint32_t v) { for(int i=0;i<4;i++) p[i]=uint8_t(v>>(8*i)); }
inline uint32_t get32(const uint8_t* p) { return uint32_t(p[0]) | uint32_t(p[1])<<8 | uint32_t(p[2])<<16 | uint32_t(p[3])<<24; }
constexpr size_t SAVE_SIZE=80;
inline void encodeSave(const Game& g,uint32_t seq,uint8_t* p) {
  memset(p,0,SAVE_SIZE); memcpy(p,"VSV2",4); put32(p+4,seq); put32(p+8,uint32_t(g.playedMs/1000));
  put32(p+12,uint32_t(g.food*100)); put32(p+16,uint32_t(g.joy*100)); put32(p+20,uint32_t(g.rest*100));
  put32(p+24,uint8_t(g.stage)); put32(p+28,g.night); put32(p+32,g.generation); put32(p+36,g.stageMs);
  put32(p+40,g.naps); put32(p+44,g.games); put32(p+48,g.feeds); put32(p+52,g.care);
  put32(p+56,g.nextGame); put32(p+60,g.conversation); put32(p+64,g.feedCooldown); put32(p+68,g.careCooldown);
  put32(p+72,2); put32(p+76,crc32(p,76));
}
inline bool decodeSave(const uint8_t* p,Game& g,uint32_t& seq) {
  if(memcmp(p,"VSV2",4) || get32(p+76)!=crc32(p,76) || get32(p+72)!=2) return false;
  if(get32(p+12)>10000 || get32(p+16)>10000 || get32(p+20)>10000 || get32(p+24)>5 || get32(p+28)>1 || !get32(p+32)) return false;
  for(int offset=40;offset<=52;offset+=4) if(get32(p+offset)>65535) return false;
  if(get32(p+56)>2 || get32(p+60)>9 || get32(p+64)>30000 || get32(p+68)>20000) return false;
  Game restored;
  seq=get32(p+4); restored.playedMs=uint64_t(get32(p+8))*1000; restored.food=get32(p+12)/100.f;
  restored.joy=get32(p+16)/100.f; restored.rest=get32(p+20)/100.f; restored.stage=Stage(get32(p+24)); restored.night=get32(p+28);
  restored.generation=get32(p+32); restored.stageMs=get32(p+36); restored.naps=get32(p+40); restored.games=get32(p+44);
  restored.feeds=get32(p+48); restored.care=get32(p+52); restored.nextGame=get32(p+56); restored.conversation=get32(p+60);
  restored.feedCooldown=get32(p+64); restored.careCooldown=get32(p+68); if(restored.stage>=Stage::Nest) restored.x=450; g=restored; return true;
}
inline bool decodeLegacySave(const uint8_t* p,Game& g,uint32_t& seq) {
  if(memcmp(p,"VSV1",4) || get32(p+36)!=crc32(p,36) || get32(p+32)!=1) return false;
  if(get32(p+12)>10000 || get32(p+16)>10000 || get32(p+20)>10000 || get32(p+24)>2 || get32(p+28)>1) return false;
  Game restored; seq=get32(p+4); restored.playedMs=uint64_t(get32(p+8))*1000;
  restored.food=get32(p+12)/100.f; restored.joy=get32(p+16)/100.f; restored.rest=get32(p+20)/100.f; restored.night=get32(p+28);
  // Respect an existing adult; younger legacy pets begin the new baby milestones.
  if(get32(p+24)==2 || (get32(p+24)==0 && get32(p+8)>=10800)) restored.stage=Stage::Adult;
  if(restored.stage>=Stage::Nest) restored.x=450; g=restored; return true;
}
// Extend old records in place. The same verified A/B write carries both the owl
// and adventure credit so a power cut cannot commit one without the other.
constexpr size_t CLUB_SAVE_SIZE=96;
inline void encodeClubSave(const Game& g,uint32_t seq,uint8_t* p) {
  encodeSave(g,seq,p);
  memcpy(p+80,"VLC1",4);
  put32(p+84,g.lantern.seed);
  put32(p+88,g.lantern.cleared);
  put32(p+92,crc32(p,92));
}
inline bool decodeClubSave(const uint8_t* p,Game& g,uint32_t& seq) {
  if(memcmp(p+80,"VLC1",4) || get32(p+92)!=crc32(p,92)) return false;
  uint32_t seed=get32(p+84), cleared=get32(p+88);
  if(cleared>LanternProgress::chapterCount || (!seed && cleared)) return false;
  if(!decodeSave(p,g,seq)) return false;
  g.lantern.seed=seed;
  g.lantern.cleared=uint8_t(cleared);
  return true;
}
inline bool newer(uint32_t a,uint32_t b) { return int32_t(a-b)>0; }
}
