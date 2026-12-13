#include "../firmware/include/Exploration.h"

#include <algorithm>
#include <cassert>
#include <cstring>
#include <iostream>

using moon::Exploration;

void tapTile(Exploration &game, int tile) {
  game.tap(Exploration::BoardX + tile % Exploration::Columns * Exploration::TileW + 10,
           Exploration::BoardY + tile / Exploration::Columns * Exploration::TileH + 10);
}

void tapScan(Exploration &game) {
  game.tap(Exploration::PanelX + 20, Exploration::ScanY + 9);
}

struct RouteMap {
  int distance[Exploration::Tiles][Exploration::Tiles];
  int next[Exploration::Tiles][Exploration::Tiles];

  explicit RouteMap(const Exploration &game) {
    const int count = Exploration::Tiles;
    for (int from = 0; from < count; ++from) {
      for (int to = 0; to < count; ++to) {
        distance[from][to] = from == to ? 0 : Exploration::Unreachable;
        next[from][to] = -1;
        if (game.terrain[to] != Exploration::Crater &&
            game.terrain[from] != Exploration::Crater &&
            Exploration::adjacent(from, to)) {
          distance[from][to] = game.moveCost(to);
          next[from][to] = to;
        }
      }
    }
    for (int via = 0; via < count; ++via) {
      for (int from = 0; from < count; ++from) {
        for (int to = 0; to < count; ++to) {
          const int candidate = distance[from][via] + distance[via][to];
          if (candidate >= distance[from][to]) continue;
          distance[from][to] = candidate;
          next[from][to] = next[from][via];
        }
      }
    }
  }

  void driveTo(Exploration &game, int destination) const {
    int steps = 0;
    while (game.location != destination) {
      assert(steps++ < Exploration::Tiles);
      const int tile = next[game.location][destination];
      assert(tile >= 0);
      tapTile(game, tile);
      assert(game.location == tile);
    }
  }
};

void solveGeneratedMap(uint32_t seed, uint8_t difficulty) {
  Exploration game{};
  game.begin(seed, difficulty);
  const RouteMap map(game);
  const int base = Exploration::Lander;
  for (int tile = 0; tile < Exploration::Tiles; ++tile) {
    assert(game.homeCost[tile] == map.distance[tile][base]);
  }

  int order[] = {game.sites[0], game.sites[1], game.sites[2]};
  std::sort(order, order + 3);
  int closest[3] = {};
  int minOxygen = Exploration::Unreachable;
  do {
    const int cost = map.distance[base][order[0]] + map.distance[order[0]][order[1]] +
                     map.distance[order[1]][order[2]] + map.distance[order[2]][base] +
                     3 * Exploration::ScanCost;
    if (cost < minOxygen) {
      minOxygen = cost;
      std::copy(order, order + 3, closest);
    }
  } while (std::next_permutation(order, order + 3));
  assert(minOxygen < Exploration::Unreachable);
  assert(game.capacity >= minOxygen);

  for (int i = 0; i < 3; ++i) {
    map.driveTo(game, closest[i]);
    assert(game.scanReady());
    tapScan(game);
    assert(game.sampleCount() == i + 1);
    assert(!game.scanReady());
    assert(!game.completed());
    const uint8_t after = game.oxygen;
    tapScan(game);
    assert(game.oxygen == after);
  }
  map.driveTo(game, base);
  assert(game.completed());
  assert(game.state == Exploration::Returned);
}

void checkMovementAndRetry() {
  Exploration game{};
  game.begin(0, 2);
  const Exploration initial = game;
  const RouteMap map(game);
  const int base = Exploration::Lander;
  const int next = map.next[base][game.sites[0]];

  tapTile(game, 29);
  assert(game.location == base && game.oxygen == initial.oxygen);
  tapScan(game);
  assert(game.feedback == Exploration::NoSignal && game.oxygen == initial.oxygen);
  tapTile(game, next);
  assert(game.oxygen == initial.oxygen - game.moveCost(next));
  assert(game.location == next);

  // Spend the last unit on a valid move, then retry the generated map.
  game.oxygen = 1;
  tapTile(game, base);
  assert(game.state == Exploration::Stranded && !game.completed());
  tapTile(game, next);
  assert(game.location == base);
  tapScan(game);
  assert(game.state == Exploration::Exploring);
  assert(game.oxygen == initial.oxygen && game.sampleCount() == 0);
  assert(std::memcmp(game.terrain, initial.terrain, sizeof(game.terrain)) == 0);
  assert(std::memcmp(game.sites, initial.sites, sizeof(game.sites)) == 0);
  assert(std::memcmp(game.recordIds, initial.recordIds, sizeof(game.recordIds)) == 0);
}

void checkOxygenEdgeCases() {
  Exploration game{};
  const int base = Exploration::Lander;
  game.begin(71, 2);
  game.terrain[base + 1] = Exploration::Ridge;
  game.terrain[base - Exploration::Columns] = Exploration::Crater;
  game.terrain[base + Exploration::Columns] = Exploration::Crater;
  game.location = base + 1;
  game.oxygen = 2;
  tapTile(game, base);
  assert(game.oxygen == 1 && game.state == Exploration::Stranded);

  game.begin(71, 2);
  game.samples = 7;
  game.location = base + 1;
  game.oxygen = 1;
  tapTile(game, base);
  assert(game.oxygen == 0 && game.completed());
}

void checkCache() {
  Exploration game{};
  game.begin(912, 1);
  assert(game.cache < Exploration::Tiles);
  const RouteMap map(game);
  const int start = map.next[game.cache][Exploration::Lander];
  map.driveTo(game, start);
  game.oxygen = game.capacity - 8;
  const int initial = game.oxygen;
  tapTile(game, game.cache);
  assert(game.cacheUsed && game.feedback == Exploration::CacheUsed);
  assert(game.oxygen == initial + 7 - game.moveCost(game.cache));
  tapTile(game, start);
  const int after = game.oxygen;
  tapTile(game, game.cache);
  assert(game.oxygen == after - game.moveCost(game.cache));
}

struct BoundsCanvas {
  static void box(int x, int y, int width, int height) {
    assert(x >= 0 && y >= 0 && x + width <= 320 && y + height <= 207);
  }
  void fill(int x, int y, int width, int height, uint16_t) {
    box(x, y, width, height);
  }
  void rect(int x, int y, int width, int height, uint16_t) {
    box(x, y, width, height);
  }
  void round(int x, int y, int width, int height, int, uint16_t) {
    box(x, y, width, height);
  }
  void text(int x, int y, const char *label, uint16_t, int size = 1) {
    box(x, y, static_cast<int>(std::strlen(label)) * 6 * size, 8 * size);
  }
  void line(int x, int y, int endX, int endY, uint16_t) {
    box(x, y, 1, 1);
    box(endX, endY, 1, 1);
  }
  void circle(int x, int y, int radius, uint16_t) {
    box(x - radius, y - radius, 2 * radius + 1, 2 * radius + 1);
  }
};

void checkDrawing() {
  Exploration game{};
  BoundsCanvas canvas;
  game.begin(190, 0);
  game.draw(canvas);
  game.latest = 0;
  for (uint8_t id = 0; id < 9; ++id) {
    game.recordIds[0] = id;
    game.draw(canvas);
  }
  game.state = Exploration::Stranded;
  game.draw(canvas);
  game.state = Exploration::Returned;
  game.draw(canvas);
}

int main() {
  for (uint32_t seed = 0; seed < 300; ++seed) {
    for (uint8_t difficulty = 0; difficulty < 3; ++difficulty) {
      solveGeneratedMap(seed * 2654435761u, difficulty);
    }
  }
  checkMovementAndRetry();
  checkOxygenEdgeCases();
  checkCache();
  checkDrawing();
  std::cout << "Lunar Survey: 900 generated missions solved; controls and bounds passed\n";
}
