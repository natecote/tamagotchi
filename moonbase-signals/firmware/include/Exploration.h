#pragma once

#include <stdint.h>
#include <stdio.h>

namespace moon {

struct Exploration {
  enum { Columns = 6, Rows = 5, Tiles = Columns * Rows, Lander = 12,
         BoardX = 10, BoardY = 47, TileW = 32, TileH = 29,
         PanelX = 211, ScanY = 117, ScanH = 29, ScanCost = 2,
         SampleCount = 3, Unreachable = 99 };
  enum Terrain : uint8_t { Dust, Ridge, Crater };
  enum State : uint8_t { Exploring, Stranded, Returned };
  enum Feedback : uint8_t { Briefing, Moving, TooFar, Blocked, Signal,
                             Scanned, CacheUsed, NoSignal, SamplesReady,
                             LowOxygen, Landed };
  enum Color : uint16_t {
    Background = 0x0822, Panel = 0x1108, Edge = 0x326D, White = 0xEF7F,
    Muted = 0xA659, Aqua = 0x5FBE, Purple = 0xBCBF, Yellow = 0xFF11,
    Red = 0xFCF1, DustColor = 0x3230, RidgeColor = 0x494E,
    CraterColor = 0x10A6, BaseColor = 0x136D, Dark = 0x1907
  };

  struct Record {
    const char *name;
    const char *lines[4];
  };

  Terrain terrain[Tiles];
  uint8_t sites[SampleCount];
  uint8_t recordIds[SampleCount];
  uint8_t homeCost[Tiles];
  uint32_t missionSeed;
  uint8_t difficulty;
  uint8_t location;
  uint8_t oxygen;
  uint8_t capacity;
  uint8_t supply;
  uint8_t cache;
  uint8_t samples;
  int8_t latest;
  bool cacheUsed;
  State state;
  Feedback feedback;

  static const Record &record(uint8_t id) {
    static const Record entries[] = {
      {"MARE BASALT", {"Old lava cooled", "into dark rock.", "Lava filled", "low lunar plains"}},
      {"ANORTHOSITE", {"Pale minerals", "floated up in", "early Moon magma", "and formed crust"}},
      {"IMPACT GLASS", {"A crash melted", "bits of rock.", "Droplets cooled", "into tiny beads."}},
      {"BRECCIA", {"Broken rocks", "fused together", "under the heat", "of an impact."}},
      {"POLAR ICE", {"Water ice can", "last in craters", "where sunlight", "never reaches."}},
      {"TITANIUM ORE", {"Dark ilmenite", "contains iron,", "titanium, and", "oxygen."}},
      {"REGOLITH", {"Impacts ground", "the surface into", "dust and gravel", "over eons."}},
      {"ORANGE BEADS", {"Volcanic spray", "cooled to orange", "glass beads.", "Apollo found it."}},
      {"OLIVINE", {"This green", "mineral can form", "as molten rock", "cools."}}
    };
    return entries[id];
  }

  static uint32_t nextRandom(uint32_t &rng) {
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return rng;
  }

  static bool adjacent(int a, int b) {
    const int dx = a % Columns - b % Columns;
    const int dy = a / Columns - b / Columns;
    return (dx == 0 && (dy == 1 || dy == -1)) ||
           (dy == 0 && (dx == 1 || dx == -1));
  }

  uint8_t moveCost(int tile) const { return terrain[tile] == Ridge ? 2 : 1; }

  int siteAt(int tile) const {
    for (int i = 0; i < SampleCount; ++i) {
      if (sites[i] == tile) return i;
    }
    return -1;
  }

  void distances(int start, uint8_t (&cost)[Tiles]) const {
    bool settled[Tiles] = {};
    for (int tile = 0; tile < Tiles; ++tile) cost[tile] = Unreachable;
    cost[start] = 0;
    for (int step = 0; step < Tiles; ++step) {
      int best = -1;
      int shortest = Unreachable;
      for (int tile = 0; tile < Tiles; ++tile) {
        if (!settled[tile] && cost[tile] < shortest) {
          best = tile;
          shortest = cost[tile];
        }
      }
      if (best < 0) break;
      settled[best] = true;
      static const int offsets[] = {-1, 1, -Columns, Columns};
      for (int offset : offsets) {
        const int tile = best + offset;
        if (tile < 0 || tile >= Tiles || !adjacent(best, tile) ||
            terrain[tile] == Crater) continue;
        const int candidate = shortest + moveCost(tile);
        if (candidate < cost[tile]) cost[tile] = static_cast<uint8_t>(candidate);
      }
    }
  }

  uint8_t routeCost() const {
    uint8_t costs[SampleCount + 1][Tiles];
    distances(Lander, costs[0]);
    for (int i = 0; i < SampleCount; ++i) distances(sites[i], costs[i + 1]);

    int best = Unreachable;
    for (int first = 0; first < SampleCount; ++first) {
      for (int last = 0; last < SampleCount; ++last) {
        if (first == last) continue;
        const int middle = 3 - first - last;
        const int oxygenNeeded = costs[0][sites[first]] + costs[first + 1][sites[middle]] +
                                 costs[middle + 1][sites[last]] + costs[last + 1][Lander] +
                                 ScanCost * SampleCount;
        if (oxygenNeeded < best) best = oxygenNeeded;
      }
    }
    return static_cast<uint8_t>(best);
  }

  void begin(uint32_t seed, uint8_t level, uint8_t extraOxygen = 0) {
    missionSeed = seed;
    difficulty = level > 2 ? 2 : level;
    supply = extraOxygen;
    uint32_t rng = seed ? seed : 0x42EC53A9u;

    uint8_t oxygenNeeded = Unreachable;
    for (int attempt = 0; attempt < 28; ++attempt) {
      int craterCount = 0;
      for (int tile = 0; tile < Tiles; ++tile) {
        const int roll = nextRandom(rng) % 100;
        terrain[tile] = roll < 18 ? Crater : roll < 51 ? Ridge : Dust;
        if (terrain[tile] == Crater) ++craterCount;
      }
      if (craterCount < 4 || craterCount > 9) continue;
      const int northColumn = 2 + nextRandom(rng) % 2;
      const int eastColumn = 4 + nextRandom(rng) % 2;
      const int southColumn = 1 + nextRandom(rng) % 3;
      sites[0] = northColumn + Columns * (nextRandom(rng) % 2);
      sites[1] = eastColumn + Columns * (nextRandom(rng) % Rows);
      sites[2] = southColumn + Columns * (3 + nextRandom(rng) % 2);
      terrain[Lander] = Dust;
      for (int i = 0; i < SampleCount; ++i) terrain[sites[i]] = Dust;
      oxygenNeeded = routeCost();
      if (oxygenNeeded <= 30) break;
    }
    if (oxygenNeeded > 30) {
      static const Terrain fallback[] = {
        Dust, Ridge, Dust, Dust, Crater, Ridge,
        Dust, Crater, Ridge, Dust, Ridge, Dust,
        Dust, Dust, Dust, Crater, Dust, Dust,
        Ridge, Crater, Dust, Dust, Dust, Ridge,
        Dust, Dust, Dust, Ridge, Crater, Dust
      };
      for (int i = 0; i < Tiles; ++i) terrain[i] = fallback[i];
      sites[0] = 3;
      sites[1] = 17;
      sites[2] = 26;
      oxygenNeeded = routeCost();
    }

    distances(Lander, homeCost);
    for (int tile = 0; tile < Tiles; ++tile) {
      if (tile != Lander && homeCost[tile] != Unreachable) {
        // Reversing a path subtracts the entry cost of this tile and adds the lander.
        homeCost[tile] = static_cast<uint8_t>(homeCost[tile] - moveCost(tile) + 1);
      }
    }
    cache = Tiles;
    const int cacheStart = nextRandom(rng) % Tiles;
    for (int i = 0; i < Tiles; ++i) {
      const int tile = (cacheStart + i) % Tiles;
      if (homeCost[tile] >= 3 && homeCost[tile] <= 7 &&
          terrain[tile] == Dust && siteAt(tile) < 0) {
        cache = static_cast<uint8_t>(tile);
        break;
      }
    }
    const uint8_t firstRecord = nextRandom(rng) % 9;
    for (int i = 0; i < SampleCount; ++i) recordIds[i] = (firstRecord + 4 * i) % 9;
    static const uint8_t reserve[] = {10, 6, 3};
    capacity = oxygenNeeded + reserve[difficulty] + supply;
    oxygen = capacity;
    location = Lander;
    samples = 0;
    latest = -1;
    cacheUsed = false;
    state = Exploring;
    feedback = Briefing;
  }

  uint8_t sampleCount() const {
    uint8_t count = 0;
    for (int i = 0; i < SampleCount; ++i) {
      if (samples & (1u << i)) ++count;
    }
    return count;
  }

  bool scanReady() const {
    const int site = siteAt(location);
    return site >= 0 && !(samples & (1u << site));
  }

  bool actionAvailable() const {
    if (oxygen >= ScanCost && scanReady()) return true;
    static const int offsets[] = {-1, 1, -Columns, Columns};
    for (int offset : offsets) {
      const int tile = location + offset;
      if (tile >= 0 && tile < Tiles && adjacent(location, tile) &&
          terrain[tile] != Crater && oxygen >= moveCost(tile)) return true;
    }
    return false;
  }

  void checkOxygen() {
    if (location == Lander && sampleCount() == SampleCount) {
      state = Returned;
      feedback = Landed;
    } else if (!actionAvailable()) {
      state = Stranded;
      feedback = LowOxygen;
    }
  }

  void scan() {
    if (!scanReady()) {
      feedback = NoSignal;
      return;
    }
    if (oxygen < ScanCost) {
      feedback = LowOxygen;
      return;
    }
    latest = static_cast<int8_t>(siteAt(location));
    oxygen -= ScanCost;
    samples |= static_cast<uint8_t>(1u << latest);
    feedback = sampleCount() == SampleCount ? SamplesReady : Scanned;
    checkOxygen();
  }

  void move(int tile) {
    if (tile == location) return;
    if (!adjacent(location, tile)) {
      feedback = TooFar;
      return;
    }
    if (terrain[tile] == Crater) {
      feedback = Blocked;
      return;
    }
    const uint8_t cost = moveCost(tile);
    if (oxygen < cost) {
      feedback = LowOxygen;
      return;
    }
    oxygen -= cost;
    location = static_cast<uint8_t>(tile);
    if (tile == cache && !cacheUsed) {
      const int refill = oxygen + 7;
      oxygen = static_cast<uint8_t>(refill > capacity ? capacity : refill);
      cacheUsed = true;
      feedback = CacheUsed;
    } else {
      feedback = scanReady() ? Signal : Moving;
    }
    checkOxygen();
  }

  void tap(int x, int y) {
    if (x >= PanelX && x < 312 && y >= ScanY && y < ScanY + ScanH) {
      if (state == Stranded) begin(missionSeed, difficulty, supply);
      else if (state == Exploring) scan();
      return;
    }
    if (state != Exploring || x < BoardX || y < BoardY ||
        x >= BoardX + Columns * TileW || y >= BoardY + Rows * TileH) return;
    const int column = (x - BoardX) / TileW;
    const int row = (y - BoardY) / TileH;
    move(row * Columns + column);
  }

  bool completed() const { return state == Returned; }

  const char *status() const {
    if (state == Stranded) return "O2 too low. Retry the same map.";
    if (state == Returned) return "Lander secure. Samples saved!";
    switch (feedback) {
      case Briefing: return "Tap a neighboring tile to move.";
      case TooFar: return "Tap one tile up, down or across.";
      case Blocked: return "Crater walls block the rover.";
      case Signal: return "Signal found. Tap SCAN.";
      case Scanned: return "Sample sealed. Check field notes.";
      case CacheUsed: return "O2 reserve used. Check gauge.";
      case NoSignal: return "Scan on a tile marked ?.";
      case SamplesReady: return "All samples in. Return to base.";
      case LowOxygen: return "Oxygen too low for that action.";
      default: return sampleCount() == SampleCount ? "Return to the lander." :
                                                    "Drive to a ? tile and scan.";
    }
  }

  template<class C> void draw(C &canvas) const {
    canvas.fill(0, 0, 320, 207, Background);
    canvas.text(11, 9, "LUNAR SURVEY", White, 2);
    canvas.text(12, 30, "Scan 3 signals and make it back.", Muted);
    canvas.line(11, 42, 309, 42, Edge);

    for (int i = 0; i < Tiles; ++i) {
      const int x = BoardX + (i % Columns) * TileW;
      const int y = BoardY + (i / Columns) * TileH;
      const int site = siteAt(i);
      const bool found = site >= 0 && (samples & (1u << site));
      uint16_t ground = terrain[i] == Crater ? CraterColor :
                        terrain[i] == Ridge ? RidgeColor : DustColor;
      if (i == Lander) ground = BaseColor;
      canvas.round(x, y, 29, 26, 4, ground);
      if (terrain[i] == Crater) {
        canvas.circle(x + 14, y + 13, 7, Edge);
        canvas.line(x + 9, y + 17, x + 19, y + 9, Edge);
      } else if (terrain[i] == Ridge) {
        canvas.line(x + 6, y + 17, x + 12, y + 8, Purple);
        canvas.line(x + 12, y + 8, x + 18, y + 17, Purple);
        canvas.line(x + 17, y + 14, x + 21, y + 9, Muted);
      } else if (i == Lander) {
        canvas.text(x + 3, y + 9, "BASE", Aqua);
      } else if (i == cache) {
        canvas.text(x + 8, y + 9, cacheUsed ? "--" : "O2", cacheUsed ? Muted : Aqua);
      } else if (site >= 0) {
        canvas.text(x + (found ? 11 : 9), y + (found ? 9 : 5),
                    found ? "+" : "?", found ? Aqua : Yellow, found ? 1 : 2);
      } else {
        canvas.fill(x + 7, y + 16, 2, 2, Muted);
        canvas.fill(x + 19, y + 8, 2, 2, Edge);
      }
      if (i == location) {
        canvas.rect(x, y, 29, 26, White);
        canvas.rect(x + 1, y + 1, 27, 24, White);
        canvas.fill(x + 10, y + 21, 9, 2, Aqua);
      }
    }

    canvas.round(PanelX, BoardY, 101, 68, 5, Panel);
    char label[24];
    snprintf(label, sizeof(label), "OXYGEN %u/%u", static_cast<unsigned>(oxygen),
             static_cast<unsigned>(capacity));
    canvas.text(217, 53, label, White);
    canvas.round(217, 65, 89, 7, 2, Dark);
    const uint16_t gauge = oxygen < homeCost[location] ? Red :
                           oxygen <= homeCost[location] + 3 ? Yellow : Aqua;
    const int bar = capacity ? 89 * oxygen / capacity : 0;
    if (bar) canvas.fill(217, 65, bar, 7, gauge);
    snprintf(label, sizeof(label), "TO BASE  %u O2", static_cast<unsigned>(homeCost[location]));
    canvas.text(217, 79, label, gauge);
    snprintf(label, sizeof(label), "SAMPLES   %u/%u", static_cast<unsigned>(sampleCount()),
             static_cast<unsigned>(SampleCount));
    canvas.text(217, 96, label, White);

    const bool active = scanReady() || state == Stranded;
    canvas.round(PanelX, ScanY, 101, ScanH, 5,
                 state == Returned ? BaseColor : active ? Yellow : Edge);
    const char *button = state == Returned ? "SAFE" : state == Stranded ? "RETRY" : "SCAN";
    canvas.text(state == Stranded ? 231 : 237, ScanY + 7, button,
                active ? Dark : White, 2);

    canvas.round(PanelX, 150, 101, 43, 5, Panel);
    if (latest >= 0) {
      const Record &entry = record(recordIds[latest]);
      canvas.text(216, 151, entry.name, Yellow);
      for (int i = 0; i < 4; ++i) canvas.text(216, 159 + 8 * i, entry.lines[i], White);
    } else {
      canvas.text(216, 152, "TILE COSTS", Yellow);
      canvas.text(216, 162, "Dust 1 / Ridge 2", White);
      canvas.text(216, 172, "Scan 2 / O2 +7", White);
      canvas.text(216, 182, "Craters blocked", Muted);
    }

    canvas.text(11, 197, status(), state == Stranded ? Red : Muted);
  }
};

}  // namespace moon
