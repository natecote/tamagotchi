#include <cassert>
#include <cstdio>
#include <cstring>
#include "../firmware/include/MoonRescue.h"
#include "../firmware/include/WindRider.h"

struct TestCanvas {
  int scene = -1;
  void forest(int camera) { assert(camera >= 0 && camera <= 960); scene = camera; }
  void fill(int x, int y, int w, int h, uint16_t) {
    assert(x >= 0 && y >= 22 && w >= 0 && h > 0 && x + w <= 320 && y + h <= 197);
  }
  void rect(int x, int y, int w, int h, uint16_t color) { fill(x, y, w, h, color); }
  void round(int x, int y, int w, int h, int, uint16_t color) { fill(x, y, w, h, color); }
  void line(int x1, int y1, int x2, int y2, uint16_t) {
    assert(x1 >= 0 && x1 < 320 && x2 >= 0 && x2 < 320);
    assert(y1 >= 22 && y1 <= 196 && y2 >= 22 && y2 <= 196);
  }
  void circle(int x, int y, int r, uint16_t color) { fill(x-r, y-r, r*2+1, r*2+1, color); }
  void text(int x, int y, const char* s, uint16_t, int size = 1) {
    assert(x >= 0 && x + int(std::strlen(s)) * 6 * size <= 320);
    assert(y >= 22 && y + 8 * size <= 197);
  }
  void icon(int id, int x, int y) {
    assert(id >= 0 && id < 12);
    fill(x,y,32,32,0);
  }
  void owl(int x, int y, bool, bool = false) {
    assert(x >= 0 && x < 320 && y >= 66 && y <= 196);
  }
  void canopy(int scroll, int top) { assert(scroll >= 0 && scroll < 320 && top >= 100 && top < 197); }
  void bird(int species, int x, int y, bool) {
    assert(species >= 0 && species < 3 && x >= -16 && x < 336 && y >= 22 && y <= 196);
  }
};

static void rescue(unsigned seed, unsigned season, bool story) {
  forest::MoonRescue game;
  using Phase = forest::MoonRescue::Phase;
  TestCanvas c;
  game.begin(seed, story, season);
  game.draw(c);
  assert(!game.completed && game.phase == Phase::Briefing);
  game.tap(164,180);
  for (int page = 0; page < 4; ++page) {
    assert(game.page == page && game.camera == page*320);
    int spot = game.safe[page];
    game.tap(forest::MoonRescue::landmarkX(spot),135);
    game.draw(c);
    game.tap(164,180);
    assert(game.marked[page] == spot);
    if (page != 3) {
      game.tap(286,180); // trail clue is required before advancing
      assert(game.page == page);
    }
    game.tap(forest::MoonRescue::landmarkX(game.routeClue[page]),135);
    assert(game.signRead[page]);
    if (page != 3) {
      game.tap(286,180);
      int camera = game.camera;
      game.step(200);
      assert(game.camera > camera && game.camera < (page+1)*320);
      game.tap(286,180); // no double-skip while scrolling
      assert(game.page == page+1);
      game.step(700);
    }
  }
  if (game.phase != Phase::Found) {
    game.tap(forest::MoonRescue::landmarkX(game.finder),135);
    game.draw(c);
    game.tap(164,180);
  }
  assert(game.phase == Phase::Found && !game.completed);
  game.draw(c);
  game.tap(164,180);
  for (int page = 3; page >= 0; --page) {
    assert(game.phase == Phase::Escort && game.page == page);
    const int safeStop = game.escortSafe();
    if (game.hasDetour()) assert(safeStop != game.marked[page]);
    int wrong = (safeStop+1)%3;
    game.tap(forest::MoonRescue::landmarkX(wrong),135);
    assert(game.actionMs == 0 && game.page == page);
    game.draw(c);
    game.tap(164,180);
    game.draw(c);
    game.tap(forest::MoonRescue::landmarkX(safeStop),135);
    assert(game.actionMs && !game.completed);
    game.draw(c);
    game.step(1500);
  }
  assert(game.phase == Phase::Reunited && !game.completed);
  game.draw(c);
  game.tap(164,180);
  assert(game.completed);
}

static void wind(unsigned seed, unsigned season, bool high) {
  forest::WindRider game;
  using Phase = forest::WindRider::Phase;
  TestCanvas c;
  game.begin(seed, false, season);
  game.draw(c);
  for (int leg = 0; leg < forest::WindRider::legCount; ++leg) {
    assert(game.phase == Phase::Route);
    game.tap(high ? 220 : 84, 148);
    assert(game.phase == Phase::Flight && game.high == high);
    // Read the ring and flap before falling below its height. Repeat across
    // seasons and bird seeds without putting game state on the desired track.
    for (int frame = 0; game.phase == Phase::Flight; ++frame) {
      const float target = float(game.targetY());
      if (game.y > target + 10 && game.speedY > -6) game.tap(104,115);
      game.step(25);
      assert(game.y >= 68 && game.y <= 143);
      if (frame % 10 == 0) game.draw(c);
      assert(frame < 1300);
    }
    if (game.phase != Phase::Approach) {
      std::fprintf(stderr, "Missed seed %u season %u route %d leg %d gates %u\n", seed, season, high, leg, game.gates);
    }
    assert(game.phase == Phase::Approach && game.gates >= 2);
    game.tap(160,175); // the platform has not arrived yet
    assert(game.leg == leg);
    game.step(4200); // circle back after the first approach
    assert(game.leg == leg);
    game.step(700);
    assert(game.canLand());
    game.draw(c);
    game.tap(160,175);
    assert(game.leg == leg+1 && !game.completed);
  }
  assert(game.phase == Phase::Finish);
  assert(!high || game.feathers >= 10);
  game.draw(c);
  game.tap(160,175);
  assert(game.completed);
}

int main() {
  for (unsigned season = 0; season < 4; ++season) {
    for (unsigned seed = 1; seed <= 24; ++seed) {
      rescue(seed, season, seed % 2 == 0);
      wind(seed, season, seed % 2 == 0);
    }
  }
  forest::WindRider retry;
  retry.begin(1, false, 0);
  retry.tap(220, 148);
  retry.step(30000);
  assert(retry.phase == forest::WindRider::Phase::Missed && !retry.completed);
  retry.tap(160, 176);
  assert(retry.phase == forest::WindRider::Phase::Route && retry.leg == 0);
  std::puts("PASS Moonlight Rescue and Wind Rider across 96 seeds/seasons/routes; tap paths, retry, landing timing and drawn bounds");
}
