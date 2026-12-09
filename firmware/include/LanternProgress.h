#pragma once
#include <stdint.h>

namespace forest {
struct LanternProgress {
  static constexpr uint8_t chapterCount=3;
  uint32_t seed=0;
  uint8_t cleared=0;
  bool started() const { return seed!=0; }
  bool finished() const { return cleared==chapterCount; }

  void start(uint32_t newSeed) {
    seed=newSeed ? newSeed : 1;
    cleared=0;
  }
  uint32_t chapterSeed() const {
    return seed ^ (0x9e3779b9u*(uint32_t(cleared)+1));
  }
  bool finishChapter(uint8_t chapter) {
    if(!started() || finished() || chapter!=cleared) return false;
    ++cleared;
    return true;
  }
};
}
