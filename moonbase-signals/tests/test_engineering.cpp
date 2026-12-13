#include "../firmware/include/Engineering.h"

#include <assert.h>
#include <string.h>

using moon::Engineering;

namespace {

struct Canvas {
    void fill(int x, int y, int w, int h, uint16_t) {
        assert(x >= 0 && y >= 0 && w > 0 && h > 0);
        assert(x + w <= 320 && y + h <= 207);
    }

    void round(int x, int y, int w, int h, int r, uint16_t color) {
        assert(r > 0 && r * 2 <= w && r * 2 <= h);
        fill(x, y, w, h, color);
    }

    void text(int x, int y, const char* label, uint16_t color, int size = 1) {
        fill(x, y, static_cast<int>(strlen(label)) * 6 * size, 8 * size, color);
    }
};

void turnTile(Engineering& puzzle, int index) {
    puzzle.tap(Engineering::BoardX + index % puzzle.columns * Engineering::TileStep + 12,
               Engineering::BoardY + index / puzzle.columns * Engineering::TileStep + 12);
}

void askForHint(Engineering& puzzle) {
    puzzle.tap(Engineering::HintX + 12, Engineering::HintY + 12);
}

void solveMission(uint8_t difficulty, uint32_t seed, uint32_t& sources) {
    Engineering puzzle;
    puzzle.begin(seed, difficulty);
    assert(!puzzle.completed());
    assert(puzzle.turns == 0);
    assert(puzzle.columns == 3 + difficulty);
    assert(puzzle.rows == (difficulty == 1 ? 3 : 4));
    assert(puzzle.tiles[puzzle.source].powered);
    sources |= 1u << puzzle.source;

    Engineering sameSeed;
    sameSeed.begin(seed, difficulty);
    assert(puzzle.source == sameSeed.source);
    for (int i = 0; i < puzzle.columns * puzzle.rows; ++i) {
        const Engineering::Tile& tile = puzzle.tiles[i];
        assert(tile.solution > 0);
        assert(tile.ports == sameSeed.tiles[i].ports);
        assert(tile.solution == sameSeed.tiles[i].solution);
        if (difficulty == 3 && tile.station < 0) assert(tile.ports != tile.solution);
    }

    Canvas canvas;
    puzzle.draw(canvas);
    turnTile(puzzle, puzzle.source);
    for (int i = 0; i < 3; ++i) turnTile(puzzle, puzzle.loads[i]);
    puzzle.tap(Engineering::BoardX + Engineering::TileSize, Engineering::BoardY);
    puzzle.tap(0, 0);
    puzzle.tap(319, 239);
    assert(puzzle.turns == 0);

    int hints = 0;
    while (!puzzle.completed()) {
        const uint32_t before = puzzle.turns;
        askForHint(puzzle);
        assert(puzzle.turns == before);
        assert(puzzle.hint >= 0);
        const int target = puzzle.hint;
        assert(puzzle.tiles[target].station < 0);
        assert(puzzle.tiles[target].ports != puzzle.tiles[target].solution);
        puzzle.draw(canvas);
        for (int attempts = 0; puzzle.hint == target; ++attempts) {
            assert(attempts < 3);
            const uint8_t previous = puzzle.tiles[target].ports;
            turnTile(puzzle, target);
            assert(Engineering::rotate(previous) == puzzle.tiles[target].ports);
        }
        assert(puzzle.tiles[target].ports == puzzle.tiles[target].solution);
        assert(++hints <= puzzle.columns * puzzle.rows - 4);
    }

    assert(puzzle.online == 3);
    for (int i = 0; i < puzzle.columns * puzzle.rows; ++i) assert(puzzle.tiles[i].powered);
    const uint32_t finalTurns = puzzle.turns;
    turnTile(puzzle, 1);
    askForHint(puzzle);
    assert(puzzle.completed() && puzzle.turns == finalTurns && puzzle.hint == -1);
    puzzle.draw(canvas);

    puzzle.begin(seed, difficulty);
    assert(!puzzle.completed() && puzzle.turns == 0 && puzzle.hint == -1);
}

}  // namespace

int main() {
    for (uint8_t difficulty = 1; difficulty <= 3; ++difficulty) {
        uint32_t sources = 0;
        for (uint32_t seed = 0; seed < 512; ++seed) solveMission(difficulty, seed, sources);
        solveMission(difficulty, UINT32_MAX, sources);

        int uniqueSources = 0;
        for (uint32_t mask = sources; mask != 0; mask >>= 1) uniqueSources += mask & 1u;
        assert(uniqueSources == 4);
    }
}
