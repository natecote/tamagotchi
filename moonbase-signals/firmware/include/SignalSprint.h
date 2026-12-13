#pragma once
#include "MoonGame.h"
#include <stdio.h>

namespace moon {

// An optional memory challenge. Players can always replay the signal before replying.
struct SignalSprint {
  uint8_t pattern[8] = {};
  uint8_t count = 3, cursor = 0, round = 0;
  uint32_t seed = 0, timer = 0;
  bool finished = false, showing = false, missed = false;
  static constexpr uint32_t BeatMs = 550;
  static constexpr uint32_t LitMs = 390;

  void transmit() {
    cursor = 0;
    timer = 0;
    showing = true;
    missed = false;
  }
  void begin(uint32_t start, uint8_t difficulty) {
    seed = start;
    round = 0;
    count = difficulty + 2;
    finished = false;
    prepare();
  }
  void prepare() {
    uint32_t sequence = seed ^ (round * 0x1f123bb5u);
    for (unsigned i = 0; i < count; i++) {
      sequence = mix(sequence + i + 1);
      pattern[i] = sequence & 3;
    }
    transmit();
  }
  bool tick(uint32_t ms) {
    if (!showing) return false;
    const unsigned earlier = timer / BeatMs;
    const bool earlierLit = timer % BeatMs < LitMs;
    timer += ms;
    if (timer / BeatMs >= count) { showing = false; return true; }
    return earlier != timer / BeatMs || earlierLit != (timer % BeatMs < LitMs);
  }
  void tap(int x, int y) {
    if (finished || showing) return;
    if (y >= 163 && y < 201) { transmit(); return; }
    if (missed || y < 89 || y >= 147 || x < 10 || x >= 310) return;
    const unsigned key = (x - 10) / 75;
    if (pattern[cursor] != key) { cursor = 0; missed = true; return; }
    if (++cursor != count) return;
    if (++round == 3) { finished = true; return; }
    ++count;
    prepare();
  }
  template<class C> void draw(C& c) const {
    const uint16_t bg=0x10c6, panel=0x298d, white=0xff7a, muted=0xbdfb;
    c.fill(0,0,320,207,bg);
    c.text(12,10,"Signal Relay",white,2);
    if (finished) {
      c.text(17,66,"Message received!",white,2);
      c.text(17,102,"Moonbot: Three clear transmissions.",muted);
      c.text(17,119,"Your antenna and mine make a team.",muted);
      return;
    }
    char line[34];
    snprintf(line,sizeof(line),"Packet %u of 3   %u pulses",round+1,count);
    c.text(12,40,line,muted);
    c.text(12,60,showing ? "Watch the transmission." :
           (missed ? "Different pulse. Replay the signal." : "Repeat the pulses in order."),white);
    static const uint16_t colors[] = {0x3478,0xd453,0x45f2,0xccac};
    for (unsigned i=0;i<4;i++) {
      const bool lit=showing && timer%BeatMs<LitMs && pattern[timer/BeatMs]==i;
      c.round(10+i*75,89,68,58,8,lit?white:colors[i]);
      char key[2]={char('1'+i),0};
      c.text(39+i*75,109,key,lit?bg:white,2);
    }
    c.round(10,164,300,36,8,panel);
    if (showing) c.text(105,178,"Receiving signal",muted);
    else {
      snprintf(line,sizeof(line),"Replay signal   %u/%u",cursor,count);
      c.text(94,178,line,white);
    }
  }
};
}
