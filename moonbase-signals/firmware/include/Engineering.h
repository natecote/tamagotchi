#pragma once

#include <stdint.h>
#include <stdio.h>

namespace moon {

struct Engineering {
    enum {
        MaxTiles = 24,
        North = 1, East = 2, South = 4, West = 8,
        BoardX = 12, BoardY = 57, TileStep = 32, TileSize = 29,
        HintX = 218, HintY = 159, HintW = 90, HintH = 35
    };
    enum Color : uint16_t {
        Background = 0x1109, Panel = 0x196B, Socket = 0x224D, Dark = 0x0947,
        White = 0xF7BF, Muted = 0xAD56, Cable = 0x73CF, Powered = 0x5FDD,
        Green = 0x8F7B, Gold = 0xFCEB
    };

    struct Mission {
        const char* title;
        const char* brief;
        const char* device[3];
        const char* debrief[2];
        const char* route[3];
        const char* loads;
        uint8_t columns;
        uint8_t rows;
    };

    struct Tile {
        uint8_t ports;
        uint8_t solution;
        int8_t station;  // -1 for a turnable cable, 0 for solar, 1-3 for loads.
        bool powered;
    };

    Tile tiles[MaxTiles];
    uint8_t level;
    uint8_t columns;
    uint8_t rows;
    uint8_t source;
    uint8_t loads[3];
    uint8_t online;
    int8_t hint;
    uint32_t turns;
    bool restored;

    static const Mission& mission(uint8_t index) {
        static const Mission missions[] = {
            {
                "Habitat blackout",
                "Mira: The lights went out. Start at solar.",
                {"Lights", "Air fan", "Radio"},
                {"The lights come on and the air fan hums.",
                 "Mira radios base: Our habitat is back!"},
                {"AEFBCGKLH", "CD", "FJI"},
                "HDI", 4, 3
            },
            {
                "Cold greenhouse",
                "Mira: Save the seedlings before they freeze.",
                {"Heater", "Water pump", "Grow lamp"},
                {"Warm water flows through the garden.",
                 "Mira spots a new leaf under the grow lamp."},
                {"AFKLGBCHMNSRQP", "CDEJOT", "NI"},
                "PTI", 5, 4
            },
            {
                "Rover rescue",
                "Mira: Route power to the stranded crew.",
                {"Beacon", "Dock winch", "Charger"},
                {"The beacon guides the rover to the dock.",
                 "Mira winches it in. The crew made it home."},
                {"AGMNOICDJPVWQKEFLRX", "NHB", "OUTS"},
                "BSX", 6, 4
            }
        };
        return missions[index];
    }

    static uint8_t rotate(uint8_t ports) {
        return static_cast<uint8_t>(((ports << 1) | (ports >> 3)) & 15);
    }

    void begin(uint32_t seed, uint8_t difficulty) {
        level = difficulty <= 1 ? 0 : (difficulty >= 3 ? 2 : 1);
        const Mission& spec = mission(level);
        columns = spec.columns;
        rows = spec.rows;
        turns = 0;
        hint = -1;
        for (int i = 0; i < MaxTiles; ++i) {
            tiles[i] = Tile{0, 0, -1, false};
        }

        // Reflections change where the fixed landmarks and cable paths appear.
        const uint32_t mirror = random(seed) >> 30;
        source = place('A', mirror);
        tiles[source].station = 0;
        for (int i = 0; i < 3; ++i) {
            loads[i] = place(spec.loads[i], mirror);
            tiles[loads[i]].station = i + 1;
            const char* route = spec.route[i];
            for (int step = 0; route[step + 1]; ++step) {
                const int a = place(route[step], mirror);
                const int b = place(route[step + 1], mirror);
                const uint8_t port = direction(a, b);
                tiles[a].solution |= port;
                tiles[b].solution |= rotate(rotate(port));
            }
        }

        for (int i = 0; i < columns * rows; ++i) {
            Tile& tile = tiles[i];
            tile.ports = tile.solution;
            if (tile.station < 0) {
                uint8_t turnsToMix = random(seed) >> 30;
                // Advanced boards start with every turnable cable out of place.
                if (level == 2 && (turnsToMix == 0 || rotate(rotate(tile.ports)) == tile.ports)) {
                    turnsToMix = (turnsToMix & 2) ? 3 : 1;
                }
                for (int turn = 0; turn < turnsToMix; ++turn) {
                    tile.ports = rotate(tile.ports);
                }
            }
        }

        refresh();
        if (restored) {
            for (int i = 0; i < columns * rows; ++i) {
                if (tiles[i].station < 0 && tiles[i].ports != rotate(tiles[i].ports)) {
                    tiles[i].ports = rotate(tiles[i].ports);
                    break;
                }
            }
            refresh();
        }
    }

    bool completed() const { return restored; }

    void tap(int x, int y) {
        if (restored) return;
        if (x >= HintX && x < HintX + HintW && y >= HintY && y < HintY + HintH) {
            hint = nextHint();
            return;
        }
        if (x < BoardX || x >= BoardX + columns * TileStep ||
            y < BoardY || y >= BoardY + rows * TileStep) return;
        const int localX = x - BoardX;
        const int localY = y - BoardY;
        if (localX % TileStep >= TileSize || localY % TileStep >= TileSize) return;
        const int index = (localY / TileStep) * columns + localX / TileStep;
        if (tiles[index].station >= 0) return;

        tiles[index].ports = rotate(tiles[index].ports);
        ++turns;
        if (hint != index || tiles[index].ports == tiles[index].solution) hint = -1;
        refresh();
    }

    template<class C>
    void draw(C& c) const {
        c.fill(0, 0, 320, 207, Background);
        if (restored) {
            drawDebrief(c);
            return;
        }

        const Mission& spec = mission(level);
        c.text(12, 9, spec.title, White, 2);
        c.text(12, 30, spec.brief, Muted);
        c.text(12, 43, "Tap cables to turn them. Join every plug.", Powered);

        for (int i = 0; i < columns * rows; ++i) {
            drawTile(c, i);
            drawConnections(c, i);
        }

        c.text(218, 58, "STATIONS", White);
        c.round(218, 72, 90, 76, 6, Panel);
        c.text(224, 80, "S", Powered);
        c.text(239, 80, "Solar", White);
        for (int i = 0; i < 3; ++i) {
            const int y = 96 + i * 16;
            const uint16_t boardColor = tiles[loads[i]].powered ? Powered : Muted;
            const char number[] = {static_cast<char>('1' + i), '\0'};
            c.text(224, y, number, boardColor);
            c.text(239, y, spec.device[i], boardColor);
        }

        c.round(HintX, HintY, HintW, HintH, 7, hint >= 0 ? Gold : Panel);
        c.text(HintX + 11, HintY + 8, "Show a hint", hint >= 0 ? Dark : White);
        c.text(HintX + 10, HintY + 21, hint >= 0 ? "Match dots" : "Need a clue?",
               hint >= 0 ? Dark : Muted);

        char status[36];
        snprintf(status, sizeof(status), "%u/3 online   %lu turns",
                 static_cast<unsigned>(online), static_cast<unsigned long>(turns));
        c.text(12, 194, online == 3 ? "Join the remaining plugs." : status, Muted);
    }

private:
    template<class C>
    void drawConnections(C& c, int index) const {
        const Tile& tile = tiles[index];
        const int x = BoardX + (index % columns) * TileStep;
        const int y = BoardY + (index / columns) * TileStep;
        const int gap = TileStep - TileSize;
        const int mid = TileSize / 2;
        const uint16_t color = tile.powered ? Powered : Cable;
        if ((tile.ports & East) && index % columns < columns - 1 &&
            (tiles[index + 1].ports & West)) {
            c.fill(x + TileSize, y + mid - 1, gap, 3, color);
        }
        if ((tile.ports & South) && index < columns * (rows - 1) &&
            (tiles[index + columns].ports & North)) {
            c.fill(x + mid - 1, y + TileSize, 3, gap, color);
        }
    }

    static uint32_t random(uint32_t& state) {
        state += 0x9E3779B9u;
        uint32_t mixed = (state ^ (state >> 16)) * 0x21F0AAADu;
        mixed = (mixed ^ (mixed >> 15)) * 0x735A2D97u;
        return mixed ^ (mixed >> 15);
    }

    uint8_t place(char letter, uint32_t mirror) const {
        int x = (letter - 'A') % columns;
        int y = (letter - 'A') / columns;
        if (mirror & 1) x = columns - 1 - x;
        if (mirror & 2) y = rows - 1 - y;
        return y * columns + x;
    }

    uint8_t direction(int from, int to) const {
        if (to == from - columns) return North;
        if (to == from + columns) return South;
        return to > from ? East : West;
    }

    int neighbor(int index, uint8_t port) const {
        switch (port) {
            case North: return index >= columns ? index - columns : -1;
            case East: return index % columns < columns - 1 ? index + 1 : -1;
            case South: return index < columns * (rows - 1) ? index + columns : -1;
            default: return index % columns > 0 ? index - 1 : -1;
        }
    }

    void refresh() {
        int queue[MaxTiles] = {source};
        int tail = 1;
        bool openPlug = false;
        for (int i = 0; i < columns * rows; ++i) {
            tiles[i].powered = false;
        }
        tiles[source].powered = true;
        for (int head = 0; head < tail; ++head) {
            const int index = queue[head];
            for (uint8_t port = North; port <= West; port <<= 1) {
                if (!(tiles[index].ports & port)) continue;
                const int other = neighbor(index, port);
                if (other < 0 || !(tiles[other].ports & rotate(rotate(port)))) {
                    openPlug = true;
                    continue;
                }
                if (!tiles[other].powered) {
                    tiles[other].powered = true;
                    queue[tail++] = other;
                }
            }
        }
        online = 0;
        for (int i = 0; i < 3; ++i) {
            if (tiles[loads[i]].powered) ++online;
        }
        restored = online == 3 && tail == columns * rows && !openPlug;
    }

    int8_t nextHint() const {
        int queue[MaxTiles] = {source};
        int tail = 1;
        uint32_t seen = 1u << source;
        // Walk the intended routes from solar, so the clue starts at a known plug.
        for (int head = 0; head < tail; ++head) {
            const int index = queue[head];
            if (tiles[index].ports != tiles[index].solution) return index;
            for (uint8_t port = North; port <= West; port <<= 1) {
                if (!(tiles[index].solution & port)) continue;
                const int other = neighbor(index, port);
                if (other < 0 || (seen & (1u << other))) continue;
                seen |= 1u << other;
                queue[tail++] = other;
            }
        }
        return -1;
    }

    template<class C>
    void drawTile(C& c, int index) const {
        const Tile& tile = tiles[index];
        const int x = BoardX + (index % columns) * TileStep;
        const int y = BoardY + (index / columns) * TileStep;
        const int mid = TileSize / 2;
        const int end = TileSize - 1;
        c.round(x, y, TileSize, TileSize, 4, index == hint ? Gold : Socket);
        if (index == hint) c.round(x + 2, y + 2, TileSize - 4, TileSize - 4, 3, Socket);
        const uint16_t wire = tile.powered ? Powered : Cable;
        if (tile.ports & North) c.fill(x + mid - 1, y, 3, mid, wire);
        if (tile.ports & East) c.fill(x + mid, y + mid - 1, mid + 1, 3, wire);
        if (tile.ports & South) c.fill(x + mid - 1, y + mid, 3, mid + 1, wire);
        if (tile.ports & West) c.fill(x, y + mid - 1, mid, 3, wire);
        c.round(x + mid - 3, y + mid - 3, 7, 7, 2, wire);

        if (tile.station >= 0) {
            const char label[] = {tile.station == 0 ? 'S' : static_cast<char>('0' + tile.station), '\0'};
            c.round(x + mid - 7, y + mid - 7, 15, 15, 4, wire);
            c.text(x + mid - 2, y + mid - 4, label, Dark);
        }
        if (index == hint) {
            if (tile.solution & North) c.fill(x + mid - 2, y + 2, 5, 4, Gold);
            if (tile.solution & East) c.fill(x + end - 5, y + mid - 2, 4, 5, Gold);
            if (tile.solution & South) c.fill(x + mid - 2, y + end - 5, 5, 4, Gold);
            if (tile.solution & West) c.fill(x + 2, y + mid - 2, 4, 5, Gold);
        }
    }

    template<class C>
    void drawDebrief(C& c) const {
        const Mission& spec = mission(level);
        c.text(12, 12, "Power restored", Powered, 2);
        c.text(12, 38, spec.title, Muted);
        c.round(12, 60, 296, 61, 8, Panel);
        c.text(22, 75, spec.debrief[0], White);
        c.text(22, 95, spec.debrief[1], White);
        for (int i = 0; i < 3; ++i) {
            const int x = 12 + i * 100;
            c.round(x, 133, 96, 43, 6, Socket);
            c.text(x + 9, 142, spec.device[i], White);
            c.text(x + 9, 158, "ONLINE", Green);
        }
        char status[32];
        snprintf(status, sizeof(status), "Circuit closed in %lu turns", static_cast<unsigned long>(turns));
        c.text(12, 192, status, Muted);
    }
};

}  // namespace moon
