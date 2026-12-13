# Moonbase Signals

An offline virtual pet and lunar mystery game for the 2.8-inch ESP32-2432S028R Cheap Yellow Display (CYD). Raise Sprout, meet Pip and Moonbot, and decide which signals to follow.

![Moonbase Signals habitat, care scenes, crew conversation and Crystal Ridge on a 320 × 240 screen](artwork/realistic-preview.png)

- [Download the Moonbase Signals installer](https://github.com/natecote/tamagotchi/raw/main/downloads/Moonbase-Signals-Realistic-Install.zip) · [SHA-256 checksum](../downloads/Moonbase-Signals-Realistic-Install.zip.sha256)
- [Install and play](START-HERE.md)
- [Browse firmware source](firmware/) · [Artwork](artwork/) · [Host tests](tests/)
- [Back to Forest Friends and the game list](../)

This build includes the sprite transparency fix verified on the ESP32 with all four character sprites and all five backgrounds. Use the firmware and `moon/` folder from this installer together. You can keep `/forest` and `/moon` on the same FAT32 card and switch games by flashing the corresponding firmware.

## Build from source

Arduino C++ and pinned PlatformIO dependencies are listed in [firmware/platformio.ini](firmware/platformio.ini). Run `pio run -d firmware` from this directory. See [START-HERE.md](START-HERE.md#build-and-verify) for rebuilding the artwork.

The binary uses [Arduino ESP32 2.0.17](https://github.com/espressif/arduino-esp32/tree/2.0.17) and [LovyanGFX](https://github.com/lovyan03/LovyanGFX/tree/5438181440c71cf30bbdc347b0b1597ae3ebf77d). See the [third-party license files](licenses/).
