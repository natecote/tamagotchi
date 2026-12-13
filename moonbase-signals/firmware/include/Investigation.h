#pragma once

#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace moon {

struct Investigation {
  struct Case {
    const char* title;
    const char* incident;
    const char* witness;
    const char* observation;
    const char* scan;
    const char* signals[3];
    const char* sites[3];
    const char* causes[3];  // The evidence supports the first cause.
    const char* resolution;
  };

  enum { CaseCount = 12 };
  enum Page { Interview, Scanner, Relays, Report };
  enum Step { TraceSignal, FindStation, ExplainCause, Filed };

  static const Case& caseAt(uint8_t index) {
    static const Case cases[CaseCount] = {
      {"The Lost Lullaby",
       "An alien lullaby keeps playing in the empty crater nursery.",
       "Pip, night keeper",
       "I heard a three-note song. Each time a door slid shut, the last note cut off.",
       "The station's sound recorder clicks ON when the pressure drops. The singer's room is empty.",
       {"Chirp", "Pebble", "Bobble"}, {"Quiet Dome", "Rim Gate", "Glass Yard"},
       {"Pressure starts a recorder", "A musician is hiding", "An alarm is out of tune"},
       "A pressure switch was replaying an old song. Pip moves the recording to the nursery library."},
      {"The Floating Lunch",
       "Lunch boxes are drifting above their lockers at shift change.",
       "Kelo, lunch runner",
       "Only boxes with metal clips rise. A plastic spoon stayed right where I dropped it.",
       "The floating clips point to one wall panel, even when the box is turned upside down.",
       {"Moth", "Socket", "Lark"}, {"Meal Hall", "Cable Bay", "South Ramp"},
       {"A magnet pulls the clips", "Gravity failed everywhere", "Air lifts all the boxes"},
       "A panel magnet had been left on. Kelo turns it off and lunch comes down."},
      {"The Crater Footprints",
       "Footprints cross a fenced crater, but no gate opened.",
       "Nim, dust gardener",
       "The prints come in pairs. The same little chip is missing from every left print.",
       "The prints end at a belt housing. The belt has two foot-shaped pads, one chipped.",
       {"Speck", "Finch", "Coil"}, {"Fence Hut", "Seed Dome", "Belt Shed"},
       {"A belt stamped the prints", "Two aliens crossed the fence", "A rock rolled through"},
       "The belt had been tossing dust from its foot-shaped pads. Nim makes one print for the case file."},
      {"The Orange Tunnel",
       "An orange glow sweeps along the tunnel wall after dark.",
       "Fenn, tram driver",
       "The glow moves when the tram moves. It vanishes if I close the little side shutter.",
       "A shiny panel faces the window. Darkness returns when I cover the panel with a cloth.",
       {"Pulse", "Skip", "Rivet"}, {"Tram Shed", "East Tube", "Dust Lock"},
       {"The panel reflects the tram", "The wall paint lights itself", "A lamp shines from the rock"},
       "The tram light was bouncing off a panel. Fenn angles it down and the tunnel goes dark."},
      {"The Bell Under Ice",
       "A bell rings from below the ice lab when nobody is there.",
       "Vala, ice cutter",
       "The ringing begins after the lab cools. It feels like a tiny knock under my boots.",
       "A metal pipe gets shorter as it cools. Its loose end touches the bell only when cold.",
       {"Frost", "Chime", "Mica"}, {"Ice Vault", "Pump Room", "Drill Porch"},
       {"A cooling pipe hits the bell", "A worker pulls a bell rope", "Meltwater shakes the bell"},
       "The pipe moved as it cooled. Vala moves the bell a handspan away and the shift stays quiet."},
      {"The Missing Seeds",
       "Rows of blue seeds vanish from a sealed growing bench.",
       "Jori, seed keeper",
       "They disappear just after the fans spin up. I never see the planter arm move.",
       "The tray is dry. Blue seed coats are caught in the mesh behind the fan intake.",
       {"Sprig", "Draft", "Bloom"}, {"Grow Shed", "Filter Loft", "West Lock"},
       {"The fan pulls in the seeds", "The planter buries the seeds", "The seeds dissolve in water"},
       "The intake pulled in the seeds. Jori frees them from the mesh and fits a new tray lid."},
      {"The Double Shadow",
       "A single alien statue has been casting two shadows.",
       "Sumi, night guard",
       "I held my hand beside the statue. One shadow pointed left and the other pointed right.",
       "The shadows go away one at a time when the two work lamps are switched off.",
       {"Glim", "Vane", "Patch"}, {"Lamp Deck", "Stone Court", "Visitor Lock"},
       {"Two lamps light the statue", "A second statue is hidden", "The floor paint left a mark"},
       "Two beams made two shadows. Sumi keeps both lamps on for an evening shadow show."},
      {"The Runaway Badge",
       "A shiny badge keeps sliding back to the same corner of a desk.",
       "Tavi, shift clerk",
       "The badge only moves when the machine next door hums. A round bead rolls to the same corner.",
       "A level confirms the desk tilts toward the low corner. The tabletop shakes in time with the machine.",
       {"Badge", "Gecko", "Nub"}, {"Clerk Office", "Mill Room", "Cabinet Row"},
       {"Shaking frees it to slide", "A magnet pulls every object", "The badge crawls by itself"},
       "Vibration freed the badge to slide down the tilted desk. Tavi levels the legs and adds rubber pads."},
      {"The Midnight Bloom",
       "Alien flowers open at midnight in a shelter with no windows.",
       "Omi, orchid minder",
       "The petals only open below the timer. A shadow across the tray keeps some flowers closed.",
       "A quick flash reaches the tray at midnight. Covering the timer display blocks it.",
       {"Ember", "Dot", "Glow"}, {"Leaf Shelter", "Timer Bench", "Water Room"},
       {"The timer light opens them", "Moonrise reaches the shelter", "The water valve opens them"},
       "The midnight timer flash woke the flowers. Omi moves the timer and gives the orchids a proper dawn."},
      {"The Rattling Parcel",
       "A parcel ticks like a clock whenever a rover drives past.",
       "Marn, post sorter",
       "It ticks even with the parcel power cell out. The sound stops if I press down on the lid.",
       "Two lid catches move during a rover pass. The packing and the parcel contents stay still.",
       {"Stamp", "Nut", "Jolt"}, {"Parcel Bay", "Wheel Dock", "Post Lift"},
       {"Loose catches tap the lid", "A clock inside is running", "The contents bounce around"},
       "The lid catches were rattling in time with the rovers. Marn tightens them and starts sorting again."},
      {"The Spotted Dome",
       "Tiny bright spots crawl across a dome wall after watering.",
       "Zev, dome painter",
       "I reached for a spot, but it landed on my glove instead. The spots vanish after the glass dries.",
       "Water beads bend the work-light beam. A dry patch of glass sends the beam straight through.",
       {"Dew", "Iris", "Flare"}, {"Glass Dome", "Wet Gallery", "Light Shelf"},
       {"Droplets focus the light", "Wet paint makes its own light", "Bright insects cross the wall"},
       "The droplets acted like little lenses. Zev keeps a photo of the spots and wipes the glass."},
      {"The Backward Message",
       "A friendly visitor sees every welcome sign written backward.",
       "Pax, gate host",
       "The letters look normal up close. Only the sign seen in the curved service panel looks backward.",
       "A paper arrow held beside the sign also appears flipped in the panel. The paper itself is unchanged.",
       {"Echo", "Atlas", "Loop"}, {"Guest Gate", "Tool Hatch", "Front Desk"},
       {"The panel reflects the sign", "The sign has a software bug", "Someone swapped the letters"},
       "Pax finds a reflected sign. The welcome board moves where every visitor can read it directly."}
    };
    return cases[index % CaseCount];
  }

  uint8_t caseIndex = 0;
  uint8_t difficulty = 0;
  uint8_t viewed = 1;
  uint8_t strikes = 0;
  uint8_t target = 0;
  uint8_t signalOrder[3] = {0, 1, 2};
  uint8_t stationOrder[3] = {0, 1, 2};
  uint8_t causeOrder[3] = {0, 1, 2};
  uint8_t stationForSignal[3] = {0, 1, 2};
  bool targetSteady = true;
  bool targetWarm = true;
  bool hint = false;
  Page page = Interview;
  Step step = TraceSignal;

  void begin(uint32_t seed, uint8_t level) {
    *this = Investigation{};
    difficulty = level > 2 ? 2 : level;
    caseIndex = seed % CaseCount;
    // Advancing seed by one picks the next case while remixing the evidence cards.
    uint32_t layout = seed ^ (0x9E3779B9u * (difficulty + 1u));
    target = next(layout) % 3;
    targetSteady = (next(layout) & 1u) != 0;
    targetWarm = (next(layout) & 1u) != 0;
    shuffle(signalOrder, layout);
    shuffle(stationOrder, layout);
    shuffle(causeOrder, layout);
    shuffle(stationForSignal, layout);
  }

  bool completed() const { return step == Filed; }

  bool steady(uint8_t signal) const {
    const bool matches = signal == target || signal == (target + 1) % 3;
    return matches == targetSteady;
  }

  bool warm(uint8_t signal) const {
    const bool matches = signal == target || signal == (target + 2) % 3;
    return matches == targetWarm;
  }

  uint8_t correctChoice() const {
    switch (step) {
      case TraceSignal: return target;
      case FindStation: return stationForSignal[target];
      case ExplainCause:
      case Filed: return 0;
    }
    return 0;
  }

  const uint8_t* choiceOrder() const {
    if (step == TraceSignal) return signalOrder;
    if (step == FindStation) return stationOrder;
    return causeOrder;
  }

  void tap(int x, int y) {
    if (completed() || x < 0 || x >= 320 || y < 0 || y >= 207) return;
    if (y >= 41 && y < 73 && x >= 6) {
      int tile = (x - 6) / 78;
      if (tile < 4 && (x - 6) % 78 < 75) {
        page = static_cast<Page>(tile);
        if (page != Report) viewed |= uint8_t(1u << tile);
      }
      return;
    }
    if (page != Report || (viewed & 7) != 7) return;
    if (x >= 252 && x < 313 && y >= 78 && y < 101) {
      hint = !hint;
      return;
    }
    if (x < 8 || x >= 312 || y < 102 || y >= 186) return;
    if ((y - 102) % 28 >= 25) return;
    const uint8_t selection = choiceOrder()[(y - 102) / 28];
    if (selection == correctChoice()) {
      step = static_cast<Step>(step + 1);
      strikes = 0;
      hint = false;
    } else {
      if (strikes < 3) ++strikes;
      if (strikes > difficulty) hint = true;
    }
  }

  template<class C> void draw(C& canvas) const {
    const Case& file = caseAt(caseIndex);
    canvas.fill(0, 0, 320, 207, BackgroundColor);
    canvas.fill(0, 0, 320, 38, HeaderColor);
    canvas.circle(293, 18, 14, MoonColor);
    canvas.circle(288, 14, 4, CraterColor);
    canvas.circle(300, 20, 3, CraterColor);
    canvas.circle(290, 25, 2, CraterColor);
    canvas.circle(270, 8, 1, MutedColor);
    canvas.circle(312, 29, 1, MutedColor);
    char folder[22];
    snprintf(folder, sizeof(folder), "CASE FILE %02u", unsigned(caseIndex + 1));
    canvas.text(11, 5, folder, AccentColor);
    canvas.text(11, 16, file.title, InkColor, 2);
    if (completed()) {
      drawResolution(canvas, file);
      return;
    }
    drawTabs(canvas);
    switch (page) {
      case Interview: drawInterview(canvas, file); break;
      case Scanner: drawScanner(canvas, file); break;
      case Relays: drawRelays(canvas, file); break;
      case Report: drawReport(canvas, file); break;
    }
  }

private:
  enum : uint16_t {
    BackgroundColor = 0x0863, HeaderColor = 0x192A, PanelColor = 0x21AC,
    ButtonColor = 0x2A0E, AccentColor = 0x6EBC, InkColor = 0xF7DE,
    MutedColor = 0xAE3A, MoonColor = 0xFF18, CraterColor = 0xCD94,
    SuccessColor = 0x9F71, WarmColor = 0xFE2F
  };

  static uint32_t next(uint32_t& state) {
    state = state * 1664525u + 1013904223u;
    uint32_t mixed = state;
    mixed ^= mixed >> 16;
    mixed *= 0x7FEB352Du;
    return mixed ^ (mixed >> 15);
  }

  static void shuffle(uint8_t (&list)[3], uint32_t& layout) {
    for (uint8_t end = 2; end > 0; --end) {
      const uint8_t swap = next(layout) % (end + 1);
      const uint8_t value = list[end];
      list[end] = list[swap];
      list[swap] = value;
    }
  }

  template<class C>
  static int wrap(C& canvas, int x, int y, const char* message, uint16_t color) {
    char line[47];
    const size_t limit = sizeof(line) - 1;
    size_t length = strlen(message);
    while (length) {
      size_t take = length < limit ? length : limit;
      if (take < length && message[take] != ' ') {
        size_t space = take;
        while (space && message[space] != ' ') --space;
        if (space) take = space;
      }
      memcpy(line, message, take);
      line[take] = '\0';
      canvas.text(x, y, line, color);
      message += take;
      length -= take;
      while (length && *message == ' ') {
        ++message;
        --length;
      }
      y += 10;
    }
    return y;
  }

  template<class C> void drawTabs(C& canvas) const {
    const char* labels[] = {"Witness", "Scanner", "Relays", "Report"};
    for (uint8_t i = 0; i < 4; ++i) {
      const int x = 6 + 78 * i;
      const bool seen = i < 3 && (viewed & (1u << i));
      canvas.round(x, 41, 75, 32, 6, page == i ? AccentColor : ButtonColor);
      canvas.text(x + 8, 52, labels[i], page == i ? BackgroundColor : InkColor);
      if (seen) canvas.circle(x + 65, 56, 2, page == i ? BackgroundColor : SuccessColor);
    }
  }

  template<class C> void drawInterview(C& canvas, const Case& file) const {
    canvas.round(8, 80, 304, 112, 8, PanelColor);
    wrap(canvas, 16, 88, file.incident, InkColor);
    canvas.line(16, 112, 304, 112, ButtonColor);
    canvas.text(16, 119, file.witness, AccentColor);
    wrap(canvas, 16, 134, file.observation, InkColor);
    canvas.text(16, 171, targetSteady ? "The relay marker stayed STEADY."
                                    : "The relay marker would BLINK.", WarmColor);
    canvas.text(10, 195, "Compare the witness with the scanner.", MutedColor);
  }

  template<class C> void drawScanner(C& canvas, const Case& file) const {
    canvas.round(8, 80, 304, 112, 8, PanelColor);
    canvas.text(16, 90, "FIELD SCANNER / INCIDENT RECORD", AccentColor);
    wrap(canvas, 16, 110, file.scan, InkColor);
    canvas.line(16, 153, 304, 153, ButtonColor);
    canvas.text(16, 171, targetWarm ? "The sender left a WARM trace."
                                   : "The sender left a COLD trace.", WarmColor);
    canvas.text(10, 195, "Check Relays for the two matching traits.", MutedColor);
  }

  template<class C> void drawRelays(C& canvas, const Case& file) const {
    canvas.text(14, 83, "SIGNAL", AccentColor);
    canvas.text(82, 83, "MARKER", AccentColor);
    canvas.text(141, 83, "TRACE", AccentColor);
    canvas.text(196, 83, "STATION", AccentColor);
    for (uint8_t i = 0; i < 3; ++i) {
      const int y = 97 + 29 * i;
      const uint8_t id = signalOrder[i];
      canvas.round(8, y, 304, 25, 5, PanelColor);
      canvas.text(14, y + 9, file.signals[id], InkColor);
      canvas.text(82, y + 9, steady(id) ? "STEADY" : "BLINK", InkColor);
      canvas.text(141, y + 9, warm(id) ? "WARM" : "COLD", InkColor);
      canvas.text(196, y + 9, file.sites[stationForSignal[id]], InkColor);
    }
    canvas.text(10, 195, "Every signal leads to one station.", MutedColor);
  }

  template<class C> void drawReport(C& canvas, const Case& file) const {
    if ((viewed & 7) != 7) {
      canvas.round(8, 80, 304, 104, 8, PanelColor);
      canvas.text(16, 94, "BUILD YOUR CASE", AccentColor, 2);
      wrap(canvas, 16, 121, "Read Witness, Scanner, and Relays before filing your report.", InkColor);
      return;
    }
    const char* prompts[] = {"1. Which signal matches?", "2. Which station sent it?", "3. What caused the incident?"};
    const char* tips[] = {"Combine the marker and trace clues.",
                          "Read the matching signal's station in Relays.",
                          "What fits both the witness and scanner?"};
    const char* const* labels = step == TraceSignal ? file.signals
                               : step == FindStation ? file.sites : file.causes;
    canvas.text(10, 87, prompts[step], InkColor);
    canvas.round(252, 78, 61, 23, 5, hint ? AccentColor : ButtonColor);
    canvas.text(270, 86, "Hint", hint ? BackgroundColor : InkColor);
    const uint8_t* order = choiceOrder();
    for (int i = 0; i < 3; ++i) {
      const int y = 102 + i * 28;
      canvas.round(8, y, 304, 25, 5, PanelColor);
      canvas.text(16, y + 9, labels[order[i]], InkColor);
    }
    if (hint) canvas.text(10, 195, tips[step], WarmColor);
    else if (strikes) canvas.text(10, 195, "That doesn't fit. Recheck the evidence.", WarmColor);
    else canvas.text(10, 195, "You can reopen any evidence tab.", MutedColor);
  }

  template<class C> void drawResolution(C& canvas, const Case& file) const {
    canvas.round(8, 47, 304, 148, 8, PanelColor);
    canvas.text(16, 59, "CASE CLOSED", SuccessColor, 2);
    canvas.line(16, 82, 304, 82, ButtonColor);
    canvas.text(16, 95, "Signal secured", MutedColor);
    canvas.text(120, 95, file.signals[target], InkColor);
    canvas.text(16, 111, "Station traced", MutedColor);
    canvas.text(120, 111, file.sites[stationForSignal[target]], InkColor);
    wrap(canvas, 16, 138, file.resolution, InkColor);
  }
};

}  // namespace moon
