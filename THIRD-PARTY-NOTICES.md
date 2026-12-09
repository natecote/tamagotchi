# Third-party notices

- The flash binaries include Espressif’s Arduino core for the ESP32, version 2.0.17, under the GNU Lesser General Public License v2.1. The source and license are available from Espressif. [Arduino ESP32 source for 2.0.17](https://github.com/espressif/arduino-esp32/tree/2.0.17) · [Included license](licenses/arduino-esp32-2.0.17.md)
- The flash binaries include LovyanGFX 1.2.7. The pinned upstream revision contains the source and licenses for individual fonts. [LovyanGFX source](https://github.com/lovyan03/LovyanGFX/tree/5438181440c71cf30bbdc347b0b1597ae3ebf77d) · [Included notices](licenses/lovyangfx-1.2.7.txt)

Build or relink the firmware from the [V6 game source](https://github.com/natecote/tamagotchi/tree/main) with `pio run -d firmware`. The PlatformIO configuration pins the Espressif32 platform and LovyanGFX revision. You can replace dependencies in that build and flash the resulting firmware to a compatible board.
