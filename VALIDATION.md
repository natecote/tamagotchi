# Forest Friends V6 validation

The V6 prototype was built and installed December 5, 2026. The Forest Friends public build has a new title, dialogue, microSD folder and touch settings key. The updated firmware built successfully, all nine host-side suites passed, and the microSD assets and flash files passed integrity checks. The updated build still needs a physical screen test.

- The ESP32 build passed with 511,001 bytes of program use and 100,548 bytes of static RAM. The game uses the existing display stripe and background cache.
- AddressSanitizer and UndefinedBehaviorSanitizer suites passed for the original game, growth milestones, needs, visitors, season rotation, and all five new games. The new game suites exercised 64 seeded runs each for Owl Post and News Desk, 768 seeded River Works puzzle configurations, and 96 runs each for Moonlight Rescue and Wind Rider.
- The Forest Club integration test replayed menu navigation, pause and exit, care freeze, all three story checkpoint writes, saved chapter restoration, V5 migration, a new owl generation, corruption of each save-record byte, and protection against duplicate chapter credit. Each module's separate test solved its game through touch inputs.
- Reviewed a 320 by 240 screen proof generated from the game drawing commands and indexed art. It approximates the hardware font. The geometry tests checked button, text and sprite bounds.
- All 25 indexed assets pass format, length, CRC and checksum checks.
- Backed up the complete card game folder and 4 MB of flash. Existing card saves were both CRC-valid. Card artwork and its manifest were read back after installation. Both save files and the personalized phrases matched their backed-up copies.
- The V6 application was installed at 0x10000. The flashing tool verified the write. Only the application partition was updated, leaving touch calibration in place.
- The updated card was safely ejected and put back in the screen. The ESP32 could not mount it at 20, 10 or 4 MHz. The exact V5 firmware from the verified backup also failed to mount the card. V6 was then restored and verified. The Mac had read the card and verified its contents. A diagnostic build logged no reply to CMD0 (the first card initialization command), before filesystem access. The release build was restored and verified afterward. A successful card mount on the ESP32 is still required to check full startup and physical touch play.

The 15–20 minute session is a design target. The story is untimed, so reading, route choices and puzzle solving determine the length. Simulator completion verifies gameplay and checkpoints. First-time play duration still needs a real playthrough.

Build the firmware with the existing PlatformIO environment. Host tests live in tests/ and the icon packer is tools/pack_club.py.
