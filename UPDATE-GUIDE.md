# Install Forest Friends v6

This guide is for manual installation or later reinstallation. The latest connected-device status is in VALIDATION.md. Both the new SD artwork and the new ESP32 program are required; copying firmware onto the card alone does not update the screen.

## 1. Back up your progress

Unplug the screen, remove the microSD, and put it in the computer's reader. Copy the entire game folder from the card to a safe place on the computer. It’s the folder containing **forest-day.vbg** and any **save-a.dat** or **save-b.dat** files. Keep the backup until the update works.

## 2. Copy the artwork

Extract **Forest-Friends-v6-Install.zip** or the repository ZIP. Copy **sd-card → forest** to the root of the card. If the card already has a **forest** folder, merge the supplied files into it. Then copy both existing save files, if present, from the backup into the card's **forest** folder. Keep those saves together.

The release comes with a fresh **phrases.txt**. If you want to carry over custom phrases, review and edit the old file before copying it into the new folder. The final path for the art is **/forest/forest-day.vbg**.

Copy all supplied artwork together, including the new club-icons.vci. The card also contains the day and night artwork for all seasons. A working game card can be reused without formatting.

## 3. Return the card and install the program

Safely eject the microSD. Insert it into the screen while power is disconnected, then connect the screen to the computer using its USB data cable.

On Mac, open **flash-mac.command** inside the extracted folder. If macOS will not open it directly, open Terminal in that folder and run `zsh flash-mac.command`. On Windows, run **flash-windows.bat**. Select the screen's USB serial port and follow the launcher's confirmation. Wait for the verified-write message and automatic restart. The launcher requires Python 3 and uses an internet connection to install the flashing utility on first use.

The launchers flash the component files from **flash** over USB. This release uses a new touch settings key, so the first boot on a board with the previous firmware may ask you to calibrate again. Existing V2-format saves remain compatible, including your pet's stage, family number, needs and milestone counts. The older original V1 save format is still migrated automatically.

## 4. Quick check

- Tap to begin, then tap Play. Forest Club shows The Missing Lantern, Trail Games and Quick Games.
- In the story, finish a chapter and tap Camp. Reopen the story to check that Continue selects the next chapter.
- Watch Food drop one point every five seconds. Feed should add 30 points, capped at 100.
- Finish a game for 35 Joy. Complete a nap for 50 Rest.
- Tap a stump, rock or log to land on it. Tap near the scene edge repeatedly to explore the wider forest.
- Watch a blue-jay gossip visit and a woodpecker visit. The blue jay and capybara take turns, never together. Twenty jay stories cycle during each powered session.
- Choose **Gear → Shut down → Shut down**. It should save and darken the screen. Touch to wake, then tap to begin. Confirm progress was retained. If touch does not wake it, disconnect and reconnect power and report that behavior.

The game cannot physically disconnect the battery; shutdown uses sleep mode. Save failure prevents shutdown. Needs pause while off, in menus or on the title screen. See VALIDATION.md for the completed device checks and any remaining physical tests.

If an artwork error appears, check the card folder paths and recopy the supplied files. Keep the saved-game backup; do not format the card as a first troubleshooting step.
