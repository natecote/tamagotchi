# Moonbase Signals

Raise Sprout, a moon-dwelling alien with glow-tipped antennae. Pip and Moonbot help track a trail of strange radio signals from the greenhouse to the North Beacon. Your route changes which missions advance the story, and your decisions decide what the crew discovers.

![Habitat, care scenes, crew conversation and Crystal Ridge at 320 × 240](artwork/realistic-preview.png)

The realistic artwork update includes new habitats, Sprout and both crewmates, close-ups for Feed and Nap, and a Crystal Ridge discovery scene. Install the firmware and the complete artwork folder together.

## Install on the touch screen

This package targets the same 320 × 240 ESP32-2432S028R resistive-touch display profile as Forest Friends. Have a USB data cable and a readable FAT32 microSD card handy.

1. Extract the install ZIP. Power off the screen before taking out the card. Copy the entire **moon** folder from **sd-card** to the root of the card. If you already have a **moon** folder, replace it with this one. Check that **/moon/moon-home.m565** and **/moon/sleeping-pod.m565** exist. You can keep the Forest Friends folder on the same card.
2. Connect the screen over USB. On Mac, run **flash-mac.command**. If Finder blocks it, open Terminal in the extracted folder and run `zsh flash-mac.command`. On Windows, run **flash-windows.bat**. Both launchers use Python 3 and download esptool on their first run.
3. Pick the serial port and wait for the verified write. Power down, reinsert the card, and turn the screen back on. Tap the four calibration crosses if prompted. If taps seem offset later, hold a finger down while powering on until the crosses appear.

The active firmware on the ESP32 determines which game starts. Keep a copy of the Forest Friends installer to switch games again. Moonbase Signals stores its saved progress in its own area of ESP32 flash. Flashing the included component images leaves the settings partition in place. An explicit full-chip erase clears that partition. Removing the microSD does not remove progress.

## Play

- **Habitat** gives you Feed, Play, and Nap. Tap the ground to send Sprout hopping. Feed and Nap show short scenes that return to the habitat automatically. Care only declines while you’re at the habitat.
- **Talk** with Pip or Moonbot when they stop by, or tap **Call crew** to start a visit. Sprout joins the conversation, and you pick the reply. Visitors react to care, growth, the expeditions you took, and how you handled a discovery. Crew visits are optional, and you can come back to a waiting guest if you leave to play a mission.
- **Crew Log** tracks up to 24 conversation memories. Each guest remembers the last reply you chose and can mention it on a later visit. More scenes open as you get to know each visitor. Replies save when you pick them. The game also keeps its rotating ambient lines during time alone at the habitat.
- **Investigate** gives you a witness account, a scanner reading, and a relay list. Compare the evidence to identify the signal, trace it to a station, and file your explanation. Twelve cases rotate before repeating.
- **Lunar Survey** asks you to scan three sites and return to the lander. Ridge tiles cost more to cross. Check the oxygen needed to get home before taking a detour.
- **Repair Circuit** asks you to turn cables until all stations have power. Watch where the power stops, and tap **Show a hint** if you’re stuck. Grids get larger as Sprout grows.
- **Signal Relay** is the memory game behind Play. Watch each flash and repeat the sequence. Use **Replay signal** as often as you need.
- Start each expedition with **Choose your lead**. The field route calls for Investigate and Lunar Survey. The station route calls for Investigate and Repair Circuit. The third mission is optional, and the route changes the case and puzzle layout.
- After the two story missions, choose what to do with what you found. One option earns an opening hint for the next case. The other adds four oxygen to the next expedition’s survey, even after a survey retry. Each combination of route and decision unlocks a different entry in the **Archive**. There are 56 entries across 14 sites, including four North Beacon endings.
- Finish six assignments to grow Sprout. The highest difficulty starts after fifteen. Completed missions can be replayed. After North Beacon, the sites cycle again so you can collect different outcomes.
- An expedition is called a **Sol**. A new briefing becomes ready after 24 powered-on hours or when you log the current outcome. Choose **Next Sol** whenever you want a fresh board. The game runs offline, and the clock pauses while the device is off.
- Mission clears, choices, care actions and changing Sols save immediately. The active-time clock also saves once a minute. You can leave a puzzle and resume it while the game is powered. Any unfinished puzzle starts over after powering off. The update reads both previous save formats and keeps existing archive records, pet progress, and mission clears.

## Build and verify

Run `pio run -d firmware` to build the Arduino C++ firmware. LovyanGFX is pinned in the PlatformIO configuration. The high-resolution originals are in `artwork/masters`. To resize and repack the assets, install Pillow and run `python3 tools/prepare_realistic_art.py` followed by `python3 tools/pack_art.py`.

The supplied preview uses the game layout, built-in bitmap font, and RGB565 artwork.
