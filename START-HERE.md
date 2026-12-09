# Forest Friends

A touch-only great horned owl game for the **ESP32-2432S028R, 2.8-inch ILI9341 resistive-touch board**. Use the screen horizontally at 320 × 240.

**Forest Friends V6 — December 5, 2026.** Play opens Forest Club, with five new Trail Games, a three-part story adventure, and the original Quick Games. The seasons and owl milestones still run at camp. See [Forest Club](FOREST-CLUB.md) for controls and adventure saves.

**Updating an existing game? Start with [UPDATE-GUIDE.md](UPDATE-GUIDE.md)** to move your saves to the current card folder. See [FAMILY-STORY.md](FAMILY-STORY.md) for all milestones and ten capybara conversations.

## Install

There are two parts: copy the artwork to the microSD, then flash the program to the ESP32 over USB. Copying a program file onto the card alone will not install the game.

1. Prepare a **FAT32 microSD**, preferably 8–32 GB. If formatting a used card, save anything you need from it first.
2. Copy the **`forest` folder inside `sd-card`** to the root of the card. The resulting path must be `/forest/forest-day.vbg`, not `/sd-card/forest/forest-day.vbg`.
3. Safely eject the card. Insert it into the screen's microSD slot with the screen powered off.
4. Connect the screen to your computer with a **USB data cable**.
5. On a Mac, open **`flash-mac.command`**. On Windows, open **`flash-windows.bat`**. Select the USB port belonging to the ESP32 screen. These launchers require Python 3 and internet access on their first run to install the official esptool utility into a local folder. No Arduino IDE is required to use the compiled firmware.
6. Wait for the successful write/verification message. The board should restart automatically. On first boot, press and hold each of the four calibration crosses, then release.
7. Tap **“Tap to begin.”**

If macOS does not run the launcher directly, open Terminal in this package folder and run `zsh flash-mac.command`. If Python is absent, install Python 3 from [python.org](https://www.python.org/downloads/) first. If no serial port appears, try a known data cable and another USB port before changing software. Some board revisions require their USB-serial manufacturer's driver.

The launcher replaces firmware on the selected ESP32. It does not format the SD card and does not erase its save files. No hardware buttons are needed during play. A board whose USB auto-reset circuit does not enter programming mode may still require its onboard BOOT/RESET controls during installation; USB auto-reset worked on the connected AOICRIE unit.

## Play

- **Tap the owl:** it waves. Tap a sleeping owl to wake it.
- **Tap elsewhere in the clearing:** it flies there. The camera follows it horizontally.
- **Tap the tree branch, a stump, rock or hollow log:** it flies up and lands there. Tap near the scene edge to travel farther through the scrolling 1,280-pixel forest.
- **Feed:** a feeding animation restores Food.
- **Play** opens Forest Club. Choose the story, Trail Games or Quick Games.
- **Care:** Water, Clean, and Hug actions.
- **Rest:** the owl flies to its branch for a 20-second nap, then wakes automatically.
- **Tap the gear / top status strip:** open settings. Choose Day or Night, save, recalibrate touch, see milestone progress, and shut down.

The owl starts as a tiny puffy baby. One completed nap, three finished games and one feeding unlock the medium owlet. Longer care milestones lead to adulthood, a female companion, an egg and a new generation. The Grow/Owlet/Adult buttons have been removed. See the complete progression in **FAMILY-STORY.md**.

Needs and growth pause when powered off, on the title screen, or in a menu. There is no permanent death. Progress saves after care/settings actions and about once a minute during play. Choose **Save** before unplugging to retain the latest idle progress. A red `!` in the top-right means saving failed; check the card.

Touch calibration is stored on the ESP32. To redo it if touches are badly misaligned, hold a finger on the screen during the first second of power-on, or choose **Calibrate** in settings.

## Seasonal forest

Spring → Summer → Fall → Winter advances automatically at each development milestone, including the family stages. Night and nap scenes use the current season. The settings screen shows its name. The cycle continues across new generations; see [SEASONS.md](SEASONS.md).

## Needs and shutdown

Each need is shown as points out of 100. Food loses **1 every 5 seconds** of active play. Joy loses **1 every 7 awake seconds** and Rest **1 every 10 awake seconds**. At 35 or below, bars turn gold and the owl looks hungry, bored or sleepy; at 15 or below the bar is red. If several needs are low, the lowest determines the expression. The owl also asks you for help periodically.

Feed adds 30 Food; a finished game adds 35 Joy; Care adds 10 Joy. A full 20-second nap adds 50 Rest. Waking early does not earn that nap reward. Joy and Rest depletion pause during the nap; Food continues declining. Values stay between 0 and 100. Menus, title screen and power-off time pause everything. There is no death or lost pet.

**Gear → Shut down → Shut down** verifies a saved game before putting the screen and ESP32 to sleep. A failed save keeps the game awake and shows an error. Touch the screen to wake it; if touch wake does not work on your revision, disconnect/reconnect power. This is software sleep, not a physical battery disconnect; some board circuitry still uses power. Touch wake and sleep current are not hardware-tested in this release.

## What's included

- `sd-card/forest/` — the complete card-ready art and phrases; less than 3 MB.
- `flash/` — compiled firmware, bootloader, partition table, combined image, and checksums.
- `artwork/v5-seasons-board.png` — all eight day/night seasonal panoramas.
- `artwork/v5-seasons-preview.gif` — native-size seasonal scene preview.
- `artwork/v5-prompts.json` — the built-in image-generation prompts.
- `artwork/v4-design-board.png` — the expanded landscape, needs, gossip and shutdown screens.
- `artwork/v4-forest-preview.gif` — a desktop map tour and expression preview.
- `BLUE-JAY-GOSSIP.md` — all twenty conversations.
- `artwork/v3-design-board.png` — the new buttons, flying lesson, snuggle and heart scenes.
- `artwork/v3-flight-and-snuggle.gif` — motion preview from actual SD artwork.
- `artwork/forest-friends-board.png` — the new games, friends and family cycle.
- `artwork/new-character-poses.png` — new character poses.
- `artwork/forest-friends-preview.gif` — a desktop art/motion preview.
- `artwork/artwork-board.png` — the original two-stage scenery and motion reference.
- `artwork/flight-preview.gif` — both ages waving, flying left/right, and landing in the tree, rendered from the game logic and actual SD assets. This is a desktop preview, not a video of the physical screen; font appearance and timing on the board may differ.
- `artwork/masters/` — original and new generated art masters; prompts in `artwork/expansion-prompts.json`.
- `artwork/native/` — three owl stages, bird/friend/family sprites, game props and scenery.
- `firmware/` — PlatformIO source with the display library pinned.
- `tools/` and `tests/` — artwork exporter, preview renderer, USB flasher, and game checks.

The included phrases work offline. To personalize them, edit `forest/phrases.txt` on the card with plain English text, one phrase per line. Use ASCII characters, at most 39 characters per phrase, and at most 16 phrases. The firmware also has short action-specific greetings. It does not require Wi-Fi or an AI service.

## Save recovery

Progress is kept in alternating `save-a.dat` and `save-b.dat` files in `/forest/`, each with an integrity check. If one is damaged, the other is used. If both are unreadable, the game stops and keeps both files instead of silently replacing your owl. Copy that folder to your computer before attempting recovery. To deliberately start over, move both save files out of the card's `forest` folder; keep them in a backup folder on your computer.

## Optional manual flash / rebuild

The launcher uses the four files at these offsets, preserving the touch-calibration area:

| File | Flash offset |
|---|---|
| `bootloader.bin` | `0x1000` |
| `partitions.bin` | `0x8000` |
| `boot_app0.bin` | `0xE000` |
| `firmware.bin` | `0x10000` |

`flash/forest-friends-merged.bin` is an alternative complete image for a compatible ESP32 flasher. Flash that single combined image at **`0x0`**; it may reset touch calibration. Do not place it on the SD card. Use ESP32, 4 MB flash, DIO, 40 MHz. See [Espressif's flashing documentation](https://docs.espressif.com/projects/esptool/en/latest/esp32/esptool/basic-commands.html).

To rebuild with PlatformIO, run `pio run -d firmware`. The environment pins Espressif32 6.12.0 / Arduino ESP32 2.0.17 and LovyanGFX 1.2.7. Rebuilding downloads the compiler/platform if not already installed. Hardware mapping and validation details are in `SOURCE-NOTES.md` and `VALIDATION.md`.
