# The Torture Game 2X – Nintendo 3DS and Nintendo DS / DSi

Unofficial ports of *The Torture Game 2X* (PC game) to Nintendo handhelds, running at 60 fps.

> **Mature content:** cartoon-style violence and blood.

| Folder | Consoles | File to install |
|---|---|---|
| [`3DS/`](3DS) | 3DS, 2DS, New 3DS, New 2DS XL | `TortureGame2X_3DS.cia` |
| [`DS/`](DS) | DS, DS Lite, DSi, DSi XL | `TortureGame2X_DS.nds` |

Each folder also has a `source-code/` folder with the code.

## Installation

**3DS:** you need a console with custom firmware. Copy the `.cia` file to the SD card and install it with FBI.

**DS / DSi:** copy the `.nds` file to the SD card and launch it with TWiLight Menu++ (DSi) or a flashcard (DS). The same file works on every model.

## How to play

The bottom screen shows the room: touch it with the stylus to use the current tool. The top screen shows a close-up with the health bar. There are 19 tools: hand, rope, guns, blades, chainsaw, spikes, staple gun, syringes, paints and sponge.

| Control | Action |
|---|---|
| Stylus | Use the tool |
| X, or bottom-left icon | All tools |
| B, or bottom-right icon | Hand / last tool |
| L / R, D-pad left / right | Change tool |
| A or R while dragging with the hand | Hammer a nail |
| D-pad up / down | Rope length or paint colour |
| Y | Top screen zoom |
| START | Pause, new victim, sound, language |
| SELECT | Show fps |

Languages: English and Italian. The game follows the console language, and you can change it in the pause menu.

## Screenshots

**3DS**

![3DS version](screenshots/3DS.png)

**DS**

![DS version](screenshots/DS.png)

## Notes

- Both versions were tested in emulators (Azahar for 3DS, melonDS for DS).
- The 3DS version can take a few seconds to start.
- The 3DS source code has the same interface as the `.cia`, but loads its data from RomFS to start faster, so building it gives a slightly different file.

## Building

- **3DS** (`3DS/source-code`): libctru, citro3d, Box2D 2.4.1, makerom. Run `make`, then `cia/build.sh`.
- **DS** (`DS/source-code`): [BlocksDS](https://blocksds.skylyrac.net/). Run `make`.

The toolchain paths in the `Makefile`s and in `cia/build.sh` must be adapted to your computer.

## Credits

The original game, its artwork, sounds and name belong to their respective authors. This is a non-profit fan project, not affiliated with them or with Nintendo.
