#pragma once

#include <algorithm>
#include <stdint.h>
#include <stdio.h>
#include "Canopy.h"

namespace forest {

struct WindRider {
  enum class Phase : uint8_t { Route, Flight, Approach, Missed, Finish };
  struct Bird {
    float x = -25;
    float y = 0;
    uint8_t species = 0;
    bool hit = false;
  };

  bool completed = false;
  Phase phase = Phase::Route;
  static constexpr uint8_t legCount = 5;
  uint8_t leg = 0;
  uint8_t season = 0;
  uint8_t feathers = 0;
  uint8_t legFeathers = 0;
  uint8_t gates = 0;
  uint8_t lastSection = 0;
  uint32_t time = 0;
  uint32_t clock = 0;
  uint32_t rng = 1;
  uint32_t stunned = 0;
  uint32_t sinceFlap = 0;
  float y = 100;
  float speedY = 0;
  Bird flock[3];
  bool high = false;
  bool nextHigh = false;
  bool incomingGust = false;
  bool laneCleared = false;
  static constexpr int duration = 29000;
  static constexpr int approachTime = 3600;
  static constexpr int canopyY = 111;
  static constexpr uint16_t night = 0x1128, ivory = 0xFF78, amber = 0xFE45;
  static constexpr uint16_t leaf = 0xA6E9, blue = 0x7DDD, orange = 0xFD0D;

  uint32_t next() {
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return rng;
  }

  void begin(uint32_t seed, bool, uint8_t currentSeason) {
    *this = WindRider{};
    rng = seed ? seed : 1;
    season = currentSeason % 4;
  }

  void launch(bool routeHigh) {
    time = 0;
    stunned = 0;
    sinceFlap = 180;
    legFeathers = 0;
    gates = 0;
    lastSection = 0;
    high = routeHigh;
    nextHigh = high;
    y = high ? 100 : 125;
    speedY = 0;
    for (unsigned i = 0; i < 3; ++i) {
      flock[i] = Bird{};
      flock[i].x = 385 + i * 155 + float(next() % 42);
      flock[i].y = 64 + float(next() % 68);
      flock[i].species = uint8_t(next() % 3);
    }
    phase = Phase::Flight;
  }

  int targetY() const { return nextHigh ? 97 : 132; }
  int currentSection() const { return int(time / 5100); }
  bool inGate() const {
    return currentSection() > 0 && int(time % 5100) < 2600;
  }
  bool risingAir() const {
    return time % 5100 >= 1100 && time % 5100 < 2500 && (currentSection() + leg + season) % 2 == 0;
  }
  int floorY() const {
    int height = 172;
    const int scroll = int(time / 25 % 320);
    for (int x = 72; x <= 85; ++x) {
      const int top = canopyY + int(CANOPY_TOP[(x + scroll) % 320]) - 108;
      height = std::min(height, top);
    }
    return std::min(143, height - 2);
  }
  bool gust() const {
    return high && time % 5100 >= 2950 && time % 5100 < 4050 && (currentSection() + season + leg) % 3 == 0;
  }

  void step(uint32_t dt) {
    clock += dt;
    // Only enough work to complete the current leg, even after a long pause.
    while (dt && (phase == Phase::Flight || phase == Phase::Approach)) {
      const uint32_t slice = std::min(20u, static_cast<unsigned>(dt));
      dt -= slice;
      time += slice;
      sinceFlap = std::min(200u, static_cast<unsigned>(sinceFlap + slice));
      if (stunned > slice) stunned -= slice;
      else stunned = 0;

      const float seconds = slice / 1000.0f;
      if (phase == Phase::Flight) {
        const int section = currentSection();
        if (section != lastSection) {
          lastSection = uint8_t(section);
          nextHigh = high || (section + season + leg) % 3 == 0;
          laneCleared = false;
        }
        incomingGust = gust();
        const bool updraft = risingAir() && y < 121;
        speedY += (updraft ? -16.f : incomingGust ? 36.f : 18.f) * seconds;
        speedY = std::max(-62.f, std::min(35.f, speedY));
        for (auto& bird : flock) {
          bird.x -= (47.f + leg * 3.f + (high ? 12.f : 0.f)) * seconds;
          if (bird.x < -30) {
            bird.x += 485;
            bird.y = 58 + float(next() % 82);
            bird.species = uint8_t(next() % 3);
            bird.hit = false;
          }
          const float dx = bird.x - 78;
          const float dy = bird.y - (y - 10);
          if (!bird.hit && dx * dx + dy * dy < 19 * 19) {
            bird.hit = true;
            speedY += 18;
            stunned = 650;
          }
        }
        const float delta = y - targetY();
        const float ringTolerance = nextHigh ? 12.f : 24.f;
        if (!laneCleared && inGate() && delta * delta < ringTolerance * ringTolerance) {
          laneCleared = true;
          ++gates;
          if (high && nextHigh) ++legFeathers;
        }
      } else {
        // The final chute levels out so it can be read as a landing cue.
        const float desired = high ? 96 : 132;
        speedY += ((desired - y) * 1.7f - speedY * 1.3f) * seconds;
      }
      y += speedY * seconds;
      if (y < 83) {
        y = 83;
        speedY = 0;
      }
      const int floor = phase == Phase::Flight ? floorY() : 143;
      if (y > floor) {
        y = float(floor);
        speedY = -17;
        stunned = 700;
      }
      if (phase == Phase::Flight && time >= duration) {
        if (gates < 2) phase = Phase::Missed;
        else {
          time = 0;
          phase = Phase::Approach;
        }
      } else if (phase == Phase::Approach && time >= approachTime) {
        // Missed first pass; circle back to the platform without losing the leg.
        time = 0;
      }
    }
  }

  bool canLand() const { return phase == Phase::Approach && time >= 480 && time < 3200; }

  void tap(int x, int sy) {
    if (completed || x < 0 || x >= 320 || sy < 22 || sy > 196) return;
    if (phase == Phase::Route) {
      if (sy >= 116 && sy < 178) {
        if (x >= 10 && x < 155) launch(false);
        if (x >= 165 && x < 310) launch(true);
      }
      return;
    }
    if (phase == Phase::Missed) {
      if (sy >= 155 && x >= 75 && x <= 245) phase = Phase::Route;
      return;
    }
    if (phase == Phase::Finish) {
      if (sy >= 155 && x >= 75 && x <= 245) completed = true;
      return;
    }
    if (canLand() && sy >= 155 && x >= 92 && x <= 228) {
      feathers = uint8_t(feathers + legFeathers);
      if (++leg == legCount) phase = Phase::Finish;
      else phase = Phase::Route;
      return;
    }
    if (sy < 154 && sinceFlap >= 145) {
      speedY = -42;
      sinceFlap = 0;
    }
  }

  static const char* destination(uint8_t index) {
    static const char* const places[legCount] = {
      "Pine lookout", "Little pond", "Boulder ledge", "Fern hollow", "Home oak"
    };
    return places[index];
  }

  template<class Canvas>
  static void headline(Canvas& c, const char* title, const char* cue, uint16_t accent) {
    c.round(6, 24, 308, 37, 6, night);
    c.text(13, 29, title, accent);
    c.text(13, 44, cue, ivory);
  }

  template<class Canvas>
  static void wideButton(Canvas& c, const char* title, uint16_t accent) {
    c.round(75, 157, 170, 35, 7, accent);
    int length = 0;
    while (title[length]) ++length;
    c.text(160 - 3 * length, 171, title, night);
  }

  template<class Canvas>
  void draw(Canvas& c) const {
    c.forest(phase == Phase::Flight ? int(time / 45 % 320) : 0);
    if (phase == Phase::Route) {
      char title[48];
      snprintf(title, sizeof(title), "LEG %u OF %u   %s", unsigned(leg + 1),
               unsigned(legCount), destination(leg));
      headline(c, title, leg ? "Nice landing! Pick your next route." : "Pick a route. Fly through two rings.", amber);
      c.round(9, 72, 302, 30, 7, night);
      c.text(19, 83, "Tap to flap. Let go to glide.", ivory);
      c.round(10, 116, 145, 62, 7, night);
      c.round(165, 116, 145, 62, 7, night);
      c.text(20, 128, "LOW ROUTE", leaf, 2);
      c.text(175, 128, "HIGH ROUTE", amber, 2);
      c.text(20, 153, "Steady air", ivory);
      c.text(175, 153, "Gusts + feathers", ivory);
      c.icon(9, 269, 142);
      return;
    }
    if (phase == Phase::Missed) {
      headline(c, "TRY THAT LEG AGAIN", "Follow the glowing ring height.", orange);
      c.round(19, 84, 282, 57, 8, night);
      c.text(29, 96, "Enter at least two rings per leg.", ivory);
      c.text(29, 120, "The low route has gentler winds.", leaf);
      wideButton(c, "Choose route", amber);
      return;
    }
    if (phase == Phase::Finish) {
      char recap[48];
      snprintf(recap, sizeof(recap), "%u feathers   Five safe landings!", unsigned(feathers));
      headline(c, "THE HOME OAK", "You flew the whole forest route!", amber);
      c.round(19, 84, 282, 57, 8, night);
      c.icon(9, 30, 100);
      c.text(66, 112, recap, ivory);
      wideButton(c, "Finish flight", amber);
      return;
    }

    c.canopy(int(time / 25 % 320), phase == Phase::Flight ? canopyY : 143);
    if (phase == Phase::Approach) {
      c.owl(78 + int(time / 35), int(y), true);
      c.round(101, 149, 118, 6, 2, leaf);
      headline(c, "FINAL APPROACH", "Tap Land as the ledge comes past.", leaf);
      if (canLand()) wideButton(c, "Land here", leaf);
      else {
        c.round(75, 157, 170, 35, 7, night);
        c.text(106, 172, "Ledge coming...", ivory);
      }
      return;
    }

    char title[48];
    snprintf(title, sizeof(title), "LEG %u/%u   Rings %u/2   %lus", unsigned(leg + 1),
             unsigned(legCount), unsigned(gates), static_cast<unsigned long>((duration - time + 999) / 1000));
    const char* cue = "Tap to flap. Glide between rings.";
    if (risingAir()) cue = "Blue updraft! Ride it a little higher.";
    else if (incomingGust) cue = "Gust! A flap can steady your wings.";
    else if (stunned) cue = "Small bump. Keep going!";
    else if (inGate()) cue = laneCleared ? "Through the ring!" :
              (nextHigh ? "Fly up into the glowing ring." : "Glide down into the glowing ring.");
    if (risingAir()) {
      for (int i = 0; i < 3; ++i) {
        const int x = 39 + i * 22;
        c.line(x, 156, x, 116, blue);
        c.line(x-4, 122, x, 116, blue);
        c.line(x+4, 122, x, 116, blue);
      }
    }
    if (inGate()) {
      const int center = targetY() - 10;
      c.circle(80, center, 22, laneCleared ? leaf : amber);
      c.circle(80, center, 18, night);
    } else {
      // Distant guide shows the upcoming ring lane before it reaches the owl.
      const bool followingHigh = high || (lastSection + 1 + season + leg) % 3 == 0;
      const int x = 299 - int(time % 5100) / 28;
      c.circle(x, followingHigh ? 87 : 122, 6, amber);
    }
    for (const auto& bird : flock) {
      if (bird.x >= -14 && bird.x <= 333) {
        c.bird(bird.species, int(bird.x), int(bird.y), true);
      }
    }
    c.owl(78, int(y), true);
    c.round(6, 153, 308, 42, 7, night);
    c.text(13, 158, title, amber);
    c.text(13, 171, cue, ivory);
    const int progress = int(time) * 282 / duration;
    if (progress) c.round(19, 184, progress, 7, 3, high ? amber : leaf);
  }
};

} // namespace forest
