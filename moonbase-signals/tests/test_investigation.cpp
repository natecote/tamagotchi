#include "Investigation.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string>
#include <vector>

namespace {

struct Label {
  int x;
  int y;
  std::string value;
};

struct CheckedCanvas {
  std::vector<Label> labels;

  void fill(int x, int y, int w, int h, uint16_t) {
    assert(x >= 0 && y >= 0 && w > 0 && h > 0);
    assert(x + w <= 320 && y + h <= 207);
  }

  void rect(int x, int y, int w, int h, uint16_t color) {
    fill(x, y, w, h, color);
  }

  void round(int x, int y, int w, int h, int r, uint16_t color) {
    assert(r > 0 && 2 * r <= w && 2 * r <= h);
    fill(x, y, w, h, color);
  }

  void circle(int x, int y, int r, uint16_t color) {
    fill(x - r, y - r, 2 * r + 1, 2 * r + 1, color);
  }

  void line(int x, int y, int toX, int toY, uint16_t color) {
    fill(x, y, 1, 1, color);
    fill(toX, toY, 1, 1, color);
  }

  void text(int x, int y, const char* value, uint16_t color, int size = 1) {
    const std::string rendered(value);
    fill(x, y, int(rendered.size()) * 6 * size, 8 * size, color);
    labels.push_back({x, y, rendered});
  }

  const std::string& at(int x, int y) const {
    for (const Label& label : labels) {
      if (label.x == x && label.y == y) return label.value;
    }
    assert(false && "Expected text to render at these coordinates");
    return labels.front().value;
  }

  bool contains(const std::string& fragment) const {
    for (const Label& label : labels) {
      if (label.value.find(fragment) != std::string::npos) return true;
    }
    return false;
  }
};

CheckedCanvas render(const moon::Investigation& game) {
  CheckedCanvas canvas;
  game.draw(canvas);
  return canvas;
}

int reportRow(const CheckedCanvas& canvas, const std::string& wanted) {
  for (int i = 0; i < 3; ++i) {
    if (canvas.at(16, 111 + 28 * i) == wanted) return 111 + 28 * i;
  }
  assert(false && "Expected to find the answer in a report choice");
  return 0;
}

void play(uint32_t seed, uint8_t level) {
  moon::Investigation game;
  game.begin(seed, level);
  assert(!game.completed());
  const CheckedCanvas witness = render(game);
  const std::string marker = witness.contains("STEADY") ? "STEADY" : "BLINK";
  assert(witness.contains(marker));

  game.tap(300, 222);
  assert(render(game).contains("Witness"));
  game.tap(268, 57);  // Report cannot accept a choice before the clues are read.
  game.tap(100, 111);
  assert(render(game).contains("BUILD YOUR CASE"));

  game.tap(120, 57);
  const CheckedCanvas scanner = render(game);
  const std::string trace = scanner.contains("WARM") ? "WARM" : "COLD";
  assert(scanner.contains(trace));

  game.tap(205, 57);
  const CheckedCanvas relays = render(game);
  std::string signal;
  std::string station;
  int matchingMarker = 0;
  int matchingTrace = 0;
  for (int row = 0; row < 3; ++row) {
    const int y = 106 + row * 29;
    const bool markerFound = relays.at(82, y) == marker;
    const bool traceFound = relays.at(141, y) == trace;
    matchingMarker += markerFound;
    matchingTrace += traceFound;
    if (markerFound && traceFound) {
      assert(signal.empty());
      signal = relays.at(14, y);
      station = relays.at(196, y);
    }
  }
  assert(matchingMarker == 2 && matchingTrace == 2 && !station.empty());

  game.tap(268, 57);
  const CheckedCanvas firstReport = render(game);
  assert(firstReport.contains("Which signal"));
  const int signalRow = reportRow(firstReport, signal);
  const int wrong = signalRow == 111 ? 139 : 111;
  game.tap(100, wrong);
  assert(render(game).contains("Which signal"));
  assert(!game.completed());
  if (level == 0) assert(render(game).contains("Combine the marker"));
  else assert(render(game).contains("Recheck the evidence"));

  if (level == 0) game.tap(280, 89);  // Toggle the suggested hint off first.
  game.tap(280, 89);
  assert(render(game).contains("Combine the marker"));
  game.tap(100, signalRow);
  assert(render(game).contains("Which station"));
  game.tap(35, 57);
  assert(render(game).contains(marker));
  game.tap(268, 57);
  const int stationRow = reportRow(render(game), station);
  game.tap(100, stationRow);

  const CheckedCanvas finalReport = render(game);
  assert(finalReport.contains("What caused"));
  const char* causes[] = {
    "Pressure starts a recorder", "A magnet pulls the clips", "A belt stamped the prints",
    "The panel reflects the tram", "A cooling pipe hits the bell", "The fan pulls in the seeds",
    "Two lamps light the statue", "Shaking frees it to slide", "The timer light opens them",
    "Loose catches tap the lid", "Droplets focus the light", "The panel reflects the sign",
  };
  const int causeRow = reportRow(finalReport, causes[seed % moon::Investigation::CaseCount]);
  game.tap(160, causeRow);
  assert(game.completed());
  const CheckedCanvas resolution = render(game);
  assert(resolution.contains("CASE CLOSED"));
  assert(resolution.contains(station) && resolution.contains(signal));
  game.tap(100, 111);
  assert(game.completed());

  game.begin(seed + 1, level);
  assert(!game.completed());
  assert(!render(game).contains("CASE CLOSED"));
}

}  // namespace

int main() {
  for (unsigned cycle = 0; cycle < 10; ++cycle) {
    for (unsigned file = 0; file < moon::Investigation::CaseCount; ++file) {
      for (uint8_t level = 0; level < 3; ++level) {
        play(cycle * moon::Investigation::CaseCount + file, level);
      }
    }
  }
  for (uint8_t level = 0; level < 3; ++level) play(UINT32_MAX, level);
  puts("Investigation passed 363 case playthroughs.");
}
