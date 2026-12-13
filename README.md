# ESP32 touchscreen virtual pets

Two offline Tamagotchi-style games for the 2.8-inch ESP32 Cheap Yellow Display (CYD), a 320 × 240 resistive touchscreen with microSD storage.

| Game | What you can play | Download |
| --- | --- | --- |
| **Forest Friends** | Raise a great horned owl, explore a changing forest, and play the Forest Club adventures. | [Forest Friends V6 install ZIP](https://github.com/natecote/tamagotchi/raw/main/downloads/Forest-Friends-v6-Install.zip) |
| **[Moonbase Signals](moonbase-signals/)** | Raise Sprout, investigate strange radio signals, and choose how each lunar expedition ends. | [Moonbase Signals install ZIP](https://github.com/natecote/tamagotchi/raw/main/downloads/Moonbase-Signals-Realistic-Install.zip) |

Both art folders can share one FAT32 microSD card. Put `forest/` and `moon/` at the root. The board runs the game you last flashed over USB. Use that game's installer to switch.

## Forest Friends

Raise a great horned owl on a **2.8-inch ESP32 Cheap Yellow Display (CYD)**. Forest Friends is an offline, Tamagotchi-style virtual pet for the **ESP32-2432S028 / ESP32-2432S028R** board family. It plays on the 320 × 240 resistive touchscreen and reads its forest scenes and sprites from a microSD card.

![Forest Club menus and minigames rendered from the game's artwork](artwork/v6-forest-club.png)

### What you can play

- Feed, care for and raise an owlet. Growth milestones change the season, and each season has day and night scenes. Explore a scrolling forest, land on branches and meet visitors like Capybara and Blue Jay.
- Open **Play → The Missing Lantern** for a three-chapter forest adventure. A first playthrough is designed for roughly 15–20 minutes, depending on the player. It saves at completed chapter boundaries.
- Explore five **Trail Games**: Owl Post, River Works, Blue Jay’s News Desk, Moonlight Rescue and Wind Rider.
- Open **Quick Games** for Hide and Seek, Follow the Firefly and Flying Lesson.

See the [Forest Club guide](FOREST-CLUB.md) for controls and the [season artwork](artwork/v5-seasons-board.png) for a look at the forest.

### Install on an ESP32 Cheap Yellow Display

Use a 2.8-inch resistive-touch CYD with a compatible ILI9341-family display profile, a FAT32 microSD card, and a USB data cable. CYD board revisions vary. The current firmware targets the project's display profile, and other LCD or touch variants may need adjustments. See the [hardware and source notes](SOURCE-NOTES.md#board-wiring).

1. Get the [V6 install ZIP](https://github.com/natecote/tamagotchi/raw/main/downloads/Forest-Friends-v6-Install.zip) and extract it. It includes the compiled firmware and microSD artwork. For the source and art masters, use **Code → Download ZIP**.
2. Copy `sd-card/forest/` to the root of the card. The resulting file path should be `/forest/forest-day.vbg`. For an existing game, follow the [save migration steps](UPDATE-GUIDE.md) before starting the new firmware.
3. Insert the card with the display powered off. Connect the display to your computer and run `flash-mac.command` on macOS or `flash-windows.bat` on Windows. The launchers need Python 3 and install esptool on their first run.
4. Restart the board and follow the touchscreen prompts. For manual flashing or troubleshooting, see [Start here](START-HERE.md) and the [update guide](UPDATE-GUIDE.md).

**V6 status.** Firmware compilation, artwork checks and simulated playthroughs passed. The original test board flashed successfully, but its microSD failed to initialize with both V5 and V6, so full play on that particular screen is still unverified. [Validation notes](VALIDATION.md)

### Build or adapt the game

The [firmware](firmware/) is Arduino C++ built with PlatformIO. PlatformIO fetches the pinned LovyanGFX and Arduino ESP32 dependencies used to build the flash files. [Third-party notices and source links](THIRD-PARTY-NOTICES.md)

```sh
pio run -d firmware
python3 tests/validate_assets.py
```

Game rules and rendering are in `firmware/include/` and `firmware/src/`. The indexed microSD assets are in `sd-card/forest/`. The `artwork/` folder has the source artwork and previews, `tools/` has packers and flash helpers, and `tests/` contains host-side game checks.

### Share your build

Building an ESP32 virtual pet, adapting the forest to another CYD revision, or designing an enclosure? Open a [GitHub issue](https://github.com/natecote/tamagotchi/issues) and share what you made. A screen photo, the exact board revision and what worked help the next builder. If you hit a problem, include the board label, SD card format and any serial startup message. Ideas for new games and artwork are welcome.

The owl game has its own art and mechanics. The display wiring used [JurassicLife](https://github.com/Inter-Raptor/JurassicLife) as a reference.
