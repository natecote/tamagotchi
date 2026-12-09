#pragma once

#include <stdint.h>
#include <stdio.h>

namespace forest {

// Search four stretches, make a trail of safe landmarks, then guide the
// chipmunk back through those same landmarks in the dark.
struct MoonRescue {
  enum class Phase : uint8_t { Briefing, Search, Found, Escort, Reunited };

  bool completed = false;
  bool story = false;
  Phase phase = Phase::Briefing;
  uint8_t season = 0;
  uint8_t page = 0;
  uint8_t safe[4] = {};
  uint8_t checked[4] = {};
  uint8_t marked[4] = {3, 3, 3, 3};
  uint8_t routeClue[4] = {};
  bool signRead[4] = {};
  uint8_t finder = 0;
  uint8_t detours = 0;
  uint8_t note = 0;
  uint8_t mistakes = 0;
  uint8_t inspected = 3;
  uint8_t waypoint = 0;
  int lastOwlX = 27;
  static constexpr uint32_t hopTime = 1450;
  int camera = 0;
  uint32_t actionMs = 0;
  uint32_t seedState = 1;

  static constexpr uint16_t dark = 0x1128, rim = 0x44B0, cream = 0xFF78;
  static constexpr uint16_t gold = 0xFE45, green = 0x9E87, muted = 0xB632;

  uint32_t next() {
    seedState ^= seedState << 13;
    seedState ^= seedState >> 17;
    seedState ^= seedState << 5;
    return seedState;
  }

  void begin(uint32_t seed, bool inStory, uint8_t currentSeason) {
    *this = MoonRescue{};
    seedState = seed ? seed : 1;
    story = inStory;
    season = currentSeason % 4;
    for (uint8_t i = 0; i < 4; ++i) {
      safe[i] = uint8_t(next() % 3);
      routeClue[i] = uint8_t((safe[i] + 1 + next() % 2) % 3);
    }
    finder = routeClue[3];
    routeClue[3] = uint8_t(3 - safe[3] - finder);
    // A change in the woods can close a marked crossing on the way home.
    detours = uint8_t(1u << (1 + next() % 2));
    if (season == 3) detours = uint8_t(detours | (1u << 3));
  }

  static const char* place(uint8_t p, uint8_t location) {
    static const char* const names[4][3] = {
      {"Hollow log", "Low branch", "Little cairn"},
      {"Pine roots", "Reed bank", "Flat rock"},
      {"Birch nook", "Bent fern", "Stepping log"},
      {"Mossy arch", "Snowberry", "Crow's post"}
    };
    return names[p][location];
  }

  bool hasDetour() const { return (detours & (1u << page)) != 0; }
  uint8_t escortSafe() const { return hasDetour() ? routeClue[page] : safe[page]; }

  static int landmarkX(int i) { return 55 + i * 105; }
  static int landmarkIcon(uint8_t p, uint8_t i) {
    static const int icons[4][3] = {{7,9,3},{2,8,11},{9,2,7},{7,10,9}};
    return icons[p][i];
  }
  static int choiceAt(int x, int y) {
    if (y < 112 || y >= 159 || x < 7 || x >= 313) return -1;
    const int slot = (x - 7) / 105;
    return (x - 7) % 105 < 96 ? slot : -1;
  }

  void step(uint32_t ms) {
    if (actionMs) {
      if (ms < actionMs) {
        actionMs -= ms;
      } else {
        actionMs = 0;
        if (phase == Phase::Escort && note == 7) {
          if (page == 0) {
            phase = Phase::Reunited;
          } else {
            --page;
            inspected = 3;
            mistakes = 0;
            lastOwlX = 291;
            note = 6;
          }
        }
      }
    }
    const int target = int(page) * 320;
    const int distance = ms > 1000 ? 320 : int(ms * 3 / 5);
    if (camera < target) camera = camera + distance > target ? target : camera + distance;
    else if (camera > target) camera = camera - distance < target ? target : camera - distance;
  }

  void tap(int x, int y) {
    if (completed || actionMs || x < 0 || x >= 320 || y < 22 || y > 196) return;
    const int choice = choiceAt(x, y);
    const bool footer = y >= 163 && y <= 196;
    if (phase == Phase::Briefing) {
      if (footer && x >= 76 && x <= 244) phase = Phase::Search;
      return;
    }
    if (phase == Phase::Found) {
      if (footer && x >= 76 && x <= 244) {
        phase = Phase::Escort;
        note = 6;
        inspected = 3;
      }
      return;
    }
    if (phase == Phase::Reunited) {
      if (footer && x >= 76 && x <= 244) completed = true;
      return;
    }
    if (camera != int(page) * 320) return;
    if (phase == Phase::Search) {
      if (choice >= 0) {
        inspected = uint8_t(choice);
        checked[page] |= uint8_t(1u << choice);
        if (inspected == routeClue[page]) signRead[page] = true;
        note = (finder == inspected && page == 3) ? 4 :
               (routeClue[page] == inspected ? 3 : (safe[page] == inspected ? 1 : 2));
      } else if (footer && x >= 69 && x <= 250 && inspected < 3) {
        if (inspected == safe[page]) marked[page] = inspected;
        if (page == 3 && inspected == finder) {
          if (marked[page] == safe[page] && signRead[page]) phase = Phase::Found;
          else note = 10;
        } else if (inspected == safe[page]) {
          note = 5;
        } else {
          note = 2;
        }
      } else if (footer && x < 65 && page > 0) {
        --page;
        inspected = 3;
        note = 0;
      } else if (footer && x > 254 && page < 3) {
        if (marked[page] == safe[page] && signRead[page]) {
          ++page;
          inspected = 3;
          note = 0;
        } else {
          note = 10;
        }
      }
      return;
    }
    if (choice >= 0) {
      inspected = uint8_t(choice);
      if (inspected == escortSafe()) {
        note = 7;
        waypoint = inspected;
        actionMs = hopTime;
      } else {
        note = 8;
        if (mistakes < 3) ++mistakes;
      }
    } else if (footer && x >= 69 && x <= 250) {
      note = 9;
    }
  }

  const char* unsafe() const {
    static const char* const hazards[] = {
      "Rain made the moss slippery.",
      "Bramble thorns block this way.",
      "Loose leaves hide a deep dip.",
      "Thin ice. Find a dry way around."
    };
    return hazards[season];
  }

  template<class Canvas>
  static void button(Canvas& c, int x, int y, int w, const char* label, uint16_t color) {
    c.round(x, y, w, 33, 7, color);
    int count = 0;
    while (label[count]) ++count;
    c.text(x + (w - 6 * count) / 2, y + 12, label, dark);
  }

  template<class Canvas>
  void drawStory(Canvas& c, const char* headline, const char* first,
                 const char* second, const char* action, int iconId) const {
    c.round(25, 47, 270, 109, 10, dark);
    c.icon(iconId, 144, 53);
    c.text(39, 92, headline, gold, 2);
    c.text(42, 119, first, cream);
    c.text(42, 133, second, cream);
    button(c, 76, 163, 168, action, gold);
  }

  template<class Canvas>
  void draw(Canvas& c) const {
    c.forest(camera);
    if (phase == Phase::Briefing) {
      drawStory(c, story ? "Find the lantern" : "A lost friend",
                story ? "Chipmunk saw where it rolled." : "Chipmunk missed the trip home.",
                "Find a clue and mark a safe spot.", "Start searching", story ? 1 : 4);
      return;
    }
    if (phase == Phase::Found) {
      drawStory(c, story ? "Lantern found!" : "Hello, Chipmunk!",
                story ? "Chipmunk has the picnic lantern." : "Chipmunk wants to go home.",
                "Guide us back by safe stops.", "Guide Chipmunk", 4);
      return;
    }
    if (phase == Phase::Reunited) {
      drawStory(c, story ? "Picnic is saved!" : "Safe at home!",
                story ? "The lantern lights the picnic." : "Chipmunk is safe with friends.",
                "Thanks for lighting the way!", "Finish rescue", 1);
      return;
    }

    const bool escort = phase == Phase::Escort;
    const int to = landmarkX(waypoint);
    const int owlX = actionMs ? to + (lastOwlX - to) * int(actionMs) / int(hopTime) :
                     (escort ? lastOwlX : 33);
    c.owl(owlX, 115, actionMs != 0, actionMs ? to < lastOwlX : escort);
    if (escort) {
      const int chipmunkX = owlX > 260 ? owlX - 60 : owlX + 20;
      c.icon(4, chipmunkX, 84);
    }
    if (!escort && note == 4) c.icon(4, landmarkX(finder) - 16, 83);
    for (int i = 0; i < 3; ++i) {
      const int x = 7 + 105 * i;
      const bool markedHere = marked[page] == i;
      c.round(x, 117, 96, 42, 6, dark);
      const bool clueHere = signRead[page] && i == routeClue[page];
      const bool blocked = escort && hasDetour() && markedHere;
      c.rect(x + 1, 118, 94, 40, blocked ? 0xFC31 : markedHere ? green : inspected == i ? gold : rim);
      c.icon(landmarkIcon(page, uint8_t(i)), x + 32, 110);
      const char* name = place(page, uint8_t(i));
      int chars = 0;
      while (name[chars]) ++chars;
      c.text(x + (96 - 6 * chars) / 2, 143, name, cream);
      if (blocked) {
        c.text(x + 76, 124, "X", 0xFC31);
      } else if (markedHere || clueHere || (!escort && (checked[page] & (1u << i)))) {
        c.circle(x + 85, 125, 3, markedHere ? green : clueHere ? gold : muted);
      }
    }
    c.round(7, 25, 306, 46, 7, dark);
    char range[40];
    if (escort) {
      snprintf(range, sizeof(range), "GUIDE HOME   %u of 4 safe stops", unsigned(4 - page));
    } else {
      snprintf(range, sizeof(range), "SEARCH   Stretch %u of 4", unsigned(page + 1));
    }
    c.text(15, 30, range, gold);
    const char* hint = "Tap a landmark to look closely.";
    if (note == 1) hint = "Firm ground. Mark this safe spot.";
    else if (note == 2 || note == 8) hint = unsafe();
    else if (note == 3) hint = page == 3 ? "Clue: Chipmunk stopped at..." : "Clue found! The tracks go east.";
    else if (note == 4) hint = story ? "Chipmunk has a lantern. Say hello!" : "You found Chipmunk! Say hello.";
    else if (note == 5) hint = "Safe place marked on your map.";
    else if (note == 6) hint = hasDetour() ? "Our marked path closed. Find a detour." :
                                "Pick a safe landmark to hop to.";
    else if (note == 7) hint = "Safe! Chipmunk is following.";
    else if (note == 9) hint = "Follow the dry, firm ground here.";
    else if (note == 10) hint = marked[page] != safe[page] ? "Mark a safe spot before moving." :
                                "Check the other spots for a clue.";
    c.text(15, 46, hint, cream);
    if (note == 3 && page == 3) c.text(15, 59, place(page, finder), green);
    if (note == 9 || (note == 8 && mistakes >= 2)) {
      c.text(15, 59, place(page, escortSafe()), green);
    } else if (escort && hasDetour() && (note == 6 || note == 8)) {
      c.text(15, 59, "The old clue marks the backup path.", green);
    }

    if (escort) {
      button(c, 69, 163, 182, "Trail hint", muted);
    } else {
      if (page) button(c, 7, 163, 56, "< Back", muted);
      if (page < 3) button(c, 257, 163, 56, "Onward", signRead[page] && marked[page] < 3 ? gold : muted);
      if (note == 4 || (inspected < 3 && safe[page] == inspected)) {
        button(c, 69, 163, 182, note == 4 ? "Say hello" : "Mark safe spot", gold);
      }
    }
  }
};

} // namespace forest
