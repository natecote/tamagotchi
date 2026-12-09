# Source and asset notes

This package implements the great horned owl game as a focused new game, using the JurassicLife project's verified 2432S028 hardware wiring as the starting point. It is not the original dinosaur game's full feature set with its sprites renamed. Dinosaur evolution, original menus, sound/music, and unrelated hardware profiles are not included.

Reference repository: https://github.com/Inter-Raptor/JurassicLife
Inspected revision: 4e88cdd56d059da07da8d3be19226a2cec4fb86f
Reference sketch: arduino/JurassicLifeFR/JurassicLifeFR.ino

The original source was inspected for ILI9341/SPI configuration, XPT2046 pin assignments, SD pin assignments, and the existing touch/save architecture. The new implementation supplies its own owl game logic, indexed SD asset format, renderer, touch UI, calibration flow, save record format, and host tests. Original dinosaur graphics and music are not shipped.

## Board wiring

| Function | Pins / configuration |
|---|---|
| ILI9341 display, VSPI | SCLK 14, MOSI 13, MISO 12, DC 2, CS 15, reset -1 |
| LCD backlight | GPIO 21, active high |
| XPT2046, software SPI | CLK 25, MOSI 32, MISO 39, CS 33, IRQ 36 |
| microSD, HSPI | SCLK 18, MISO 19, MOSI 23, CS 5 |
| RGB indicator, off | GPIO 4, 16, 17 driven high |
| Game controls | Touch only; no encoder/buttons |

This profile targets the original ESP32 / ILI9341 resistive CYD family specified by the user. It is not an ESP32-S3/ST7789 or capacitive-touch build. The connected unit was previously identified as an ESP32-D0WD-V3 with 4 MB flash. Its exact LCD controller/revision remains uncertain. Our last troubleshooting profile uses LovyanGFX Panel_ILI9341_2, rotation 7, invert=true and rgb_order=false. The user confirmed corrected framing before the final mirror/color adjustment; those last two visual properties still require confirmation.

## Dependencies

- LovyanGFX 1.2.7, pinned to revision 5438181440c71cf30bbdc347b0b1597ae3ebf77d. PlatformIO fetches it on the first build. [Upstream source](https://github.com/lovyan03/LovyanGFX/tree/5438181440c71cf30bbdc347b0b1597ae3ebf77d)
- PlatformIO Espressif32 6.12.0; Arduino ESP32 2.0.17.
- Flash launchers install Espressif esptool 4.9.0 into a local virtual environment; a Python 3 installation is required.
- Asset export and previews use Pillow and NumPy. These are only needed to rebuild artwork, not to play or flash the supplied binaries.

## Graphics format

All original and expansion masters were generated with the built-in image generation tool for this project. Prompts are in `artwork/generation-prompts.txt`, `artwork/expansion-prompts.json`, `artwork/game-props-prompt.txt`, `artwork/v3-prompts.json`, and `artwork/v3-flight-sky-prompt.txt`, and `artwork/v4-prompts.json`. PNG masters preserve the full generated output; native assets are extracted, aligned, downsampled, and exported without replacing the generated artwork with procedural stand-ins.

Each `.vbg` / `.vow` / `.vsp` starts with a 16-byte little-endian header:

- magic `VBG1` (background) , `VOW1` (owl), or `VSP1` (visitor/prop)
- width uint16, height uint16, frame count uint16, reserved uint16 = 0
- CRC32 uint32 of all payload bytes

Payload: 256 RGB565 palette entries (512 bytes, little endian), then row-major 8-bit pixel indices for each frame. Sprite index 0 is transparent. Visitor/prop atlases have four frames on 64 x 64 canvases. Their foot anchor is (32,56); flight poses are centered vertically. Game props are centered and clipped/scaled at draw time. V4 day/night backgrounds are 1280 × 172 pixels; Flying Lesson sky remains 640 × 172. Owl frames use an aligned 112 × 96 canvas with a virtual foot anchor at (56, 80). The actual upright owl artwork is approximately 36 pixels tall for the tiny owlet, 52 for the medium owlet and 64 for the adult. Flight eye anchors are aligned to avoid large jumps between wing strokes.

A background buffer takes 110,080 bytes, one owl frame 10,752 bytes, two palettes 1,024 bytes, and an 8-row display stripe 5,120 bytes: about 127 KB of explicit graphics storage. Five reusable visitor/prop frame caches add about 23 KB of static storage; full atlases remain on the SD card. No PSRAM is required. Framebuffer allocation is checked at boot. Static RAM use reported by the compiler does not include these allocations or SD/library runtime overhead.

The renderer targets a new frame every 70 ms. Physical transfer speed and achievable frame rate must be measured on the board. Horizontal flight uses the same source artwork mirrored for the return direction; the world scrolls from camera x 0 through 960. Speech and menus are drawn at runtime.

## Save format

A/B records now use **VSV2**, 80 bytes, with a sequence number, active seconds, bounded needs, lifecycle stage, day/night, family number, stage milliseconds, nap/game/feed/care counts, next game, conversation index, feed/care cooldowns, schema version and CRC32. All stages can be restored. Nest/hatching stages restore the camera near the tree; partial flights and mini games are not resumed.

The 40-byte VSV1 format is still readable for migration. Existing adult pets stay adults; younger old pets start the tiny-owlet progression. New milestone counters start at zero. The previous program cannot read VSV2 files: keep the user's V1 backup if reverting firmware.

The older slot is written and verified while the last valid slot remains intact. No wall-clock aging is applied. Invalid values and corrupt records are rejected. If both copies are unreadable, the game stops rather than replacing the pet.

## V3 renderer and assets

The same 16-byte header/palette layout supports `VUI1` buttons (80 x 48, six frames), `VCP1` couple poses (112 x 96, four frames), and `VTR1` evergreen canopy (320 x 64, one frame). Index zero is transparent. `flight-sky.vbg` replaces the existing background buffer during Flying Lesson, so a second full scene buffer is unnecessary. The three existing visitor caches also serve the approaching birds. The generated canopy silhouette supplies the collision profile in Canopy.h. Couple poses have per-frame foot anchors; ornaments below the branch are excluded during rendering.

Button art, canopy and a couple frame use about 37 KB of additional static storage. UiCache holds the visible layout and displayed status values. Toolbar artwork is painted only on layout changes or explicit forced refreshes, not every forest animation frame. Buttons and status strips are composed completely in the reusable eight-row stripe before display transfer.

V3 retains VSV2 saves and the existing touch calibration key. Affection animation timing is temporary; an interrupted or restarted pre-egg scene is replayed before advancing. No new persistent record fields are needed.

## V4 implementation

The wider forest uses a 640 x 172 sliding cache in the same 110,080-byte background allocation. Windows start at x=0, 320 or 640. Moving across a window boundary reads the next portion from the open SD asset. No whole 1280px background or extra full-size framebuffer is allocated. These boundary loads may briefly affect frame rate; their duration must be measured on the physical card.

Generated stumps, a boulder and a hollow log are composited into both background files during packing. Landings.h is generated from the same native object placements and alpha surfaces used by that packer. The existing nest/perch remains at x=505. New expression art is six 112 x 96 VOW1 frames, hungry/bored pairs for each age, read through the existing owl cache. The woodpecker uses a standard four-frame VSP1 atlas and the shared visitor cache. The gear is a small code-drawn UI icon composed in the status stripe.

Food/Joy/Rest use integer-point deductions with millisecond accumulators. Frame subdivision gives identical deductions; Joy and Rest timers pause during sleep, and one completed nap restores 50 Rest. Saved need values retain existing fractional legacy points. Partial intervals restart on program boot; needs never decay while powered off. VSV2 (80-byte) saves and V1 migration remain unchanged. Jay gossip order and visitor timers restart with each powered session.

Shutdown checks the saved record before arming GPIO36 (the external resistive controller's active-low interrupt) as an EXT0 wake source. It closes SD files, ends SD access, sleeps the display, holds the backlight low and touch chip-select high, then enters ESP32 deep sleep. Wake releases GPIO holds/RTC ownership, skips the hold-to-calibrate startup gesture, and loads the normal title screen. It does not cut battery power. This follows [Espressif's sleep/wake documentation](https://docs.espressif.com/projects/esp-idf/en/v4.4.8/esp32/api-reference/system/sleep_modes.html); wake behavior and current remain unverified on this board.

Build all v4 assets with tools/pack_v4_assets.py, which invokes the earlier packers first. Running an older packer alone restores the old background size and is not sufficient for v4 firmware.

## V5 seasons

Seasons.h derives the season from `(6 * (generation - 1) + stage) % 4` with 64-bit arithmetic, preserving the existing VSV2 save format. The summer paths remain forest-day/night.vbg. Spring, fall and winter each add a 1280 x 172 VBG1 day/night pair. Advancing a milestone reloads the appropriate scene; naps and settings choose the current season's light variant. Flying Lesson retains its separate sky asset.

The six new masters were generated by the built-in image tool; prompts are in artwork/v5-prompts.json. tools/pack_seasons.py extracts the panoramic strip from the tool's white letterbox padding and encodes native indexed art. It follows tools/pack_v4_assets.py for a complete rebuild. It does not allocate another background buffer or alter landing coordinates.

## V6 Forest Club

The five games share the existing 320 x 8 display stripe, existing owl and forest art, and an indexed VCI1 icon atlas with 12 32 x 32 frames. The menu shows at most three game rows at a time. The renderer composites each game and its shared title and pause controls without allocating a second display buffer.

The 96-byte save keeps the original 80-byte VSV2 record followed by a VLC1 extension (seed, cleared chapter count, full record CRC). The title screen reads the 40-byte and 80-byte legacy formats. When the user completes a story chapter, the saved chapter and its growth credit are written together in the same alternating save record with a checksum for the entire record. To roll back to V5, keep and restore the pre-update backups.

The icon atlas was generated with the built-in image tool. The master and prompt are in artwork/masters/v6-club-icons.png and artwork/v6-prompts.txt. Run tools/pack_club.py after packing the season assets to rebuild the icon atlas and card manifest.
