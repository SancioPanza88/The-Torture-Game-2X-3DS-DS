# The Torture Game 2X – Nintendo 3DS and Nintendo DS / DSi

Unofficial ports of *The Torture Game 2X* (PC game) to Nintendo handhelds, with many new tools, rooms and games.

> **Mature content:** graphic violence, blood and gore. Not for children. Every victim is a fictional adult.

| Folder | Consoles | File to install |
|---|---|---|
| [`3DS/`](3DS) | 3DS, 2DS, New 3DS, New 2DS XL | `TortureGame2X_3DS.cia` |
| [`DS/`](DS) | DS, DS Lite, DSi, DSi XL | `TortureGame2X_DS.nds` |

Each folder also has a `source-code/` folder with the code.

## Installation

**3DS:** you need a console with custom firmware. Copy the `.cia` file to the SD card and install it with FBI.

**DS / DSi:** copy the `.nds` file to the SD card and launch it with TWiLight Menu++ (DSi) or a flashcard (DS). The same file works on every model.

Scenes saved with an older version cannot be loaded. Options are kept.

## What is in the game

**67 tools**
- The 19 tools of the original: hand, rope, guns, blades, chainsaw, spikes, staple gun, syringes, paints and sponge.
- More hand tools: hammer, saw, fork, spoon, feather, crossbow, flamethrower, acid, grenades, rocket launcher, bear trap, defibrillator, bandages, sewing kit, skin peeler, drill, glue, liquid nitrogen and others.
- Machines: circular saw, closing walls, turret, cannon, grinder, guillotine, steam roller, pendulum, drone, giant fan, electric chair, hook with conveyor.
- Creatures: dogs, piranhas, crows and a parasite. There are also a voodoo doll, a magnet, a shovel, and spare parts to sew on.

**Victims:** eight bodies (man, woman, fat, thin, strong, robot, skeleton, jelly), hair, skin, clothes, head size, three poses (hanging, standing, running away), and your own face on the head, from the camera (3DS, DSi) or from a picture on the SD card.

**Rooms:** stone, hospital, bricks, butcher's shop, laboratory, cemetery, and space without gravity.

**Games**
- *Challenges:* 16 goals to complete.
- *Chain reaction:* place the traps while time stands still, press GO and score points for 15 seconds.
- *Sports with the head:* football, volleyball and bowling, against the computer, with two players on one console, or between two DSi over local wireless.
- *Wheel of fortune:* picks a random tool.
- *Swap victims:* two DSi exchange their victims, wounds included.

**Also:** undo, replay of the death, slow motion, favourite tools, album of the victims, saved scene, photos, speech bubbles, Christmas mode, three levels of gore, living pieces that crawl back, and a microphone option to scare the victim. Crows, bubbles, bleeding and living pieces can be turned off in the options.

## How to play

The bottom screen shows the room: touch it with the stylus to use the current tool. The top screen shows a close-up with the health and blood bars.

| Control | Action |
|---|---|
| Stylus | Use the tool |
| X, or bottom-left icon | All tools and functions |
| Hold a tool in the list, or Y | Add it to the favourites |
| B, or bottom-right icon | Hand / last tool |
| L / R | Previous / next favourite |
| D-pad left / right | Change tool |
| A or R while dragging with the hand | Hammer a nail |
| D-pad up / down | Rope length, paint colour, letter or spare part |
| Y | Top screen zoom |
| SELECT | Slow motion |
| START | Pause, new victim, replay, options |

**Games** are in the title menu and on the last page of the tool list. With two players on one console, player 1 uses the stylus and player 2 the buttons or the pad.

**Two DSi:** on one console choose *create the match*, on the other *join the match*. To swap victims, one waits and the other looks for it. The 3DS version cannot play with the DS version.

Languages: English and Italian. The game follows the console language, and you can change it in the options.

## Screenshots

**3DS**

![3DS version](screenshots/3DS.png)

**DS**

![DS version](screenshots/DS.png)

## Notes

- Both versions were tested only in emulators: Azahar for 3DS, melonDS for DS. Wireless play was tested between two emulated DS consoles, not yet on real hardware.
- The game is made to run at 60 fps. On a DS or DS Lite, many machines working together can drop a frame now and then.

## Building

- **3DS** (`3DS/source-code`): libctru, citro3d, Box2D 2.4.1, makerom. Run `make`, then `cia/build.sh`.
- **DS** (`DS/source-code`): [BlocksDS](https://blocksds.skylyrac.net/) with its DSWiFi library. Apply `dswifi-lock-fix.patch` to DSWiFi first (it releases a lock that the library kept in two error paths), then run `make`.

The toolchain paths in the `Makefile`s and in `cia/build.sh` must be adapted to your computer. For the 3DS, `env.mk.example` shows the compiler settings that the `Makefile` includes.

## Credits

The original game, its artwork, sounds and name belong to their respective authors. This is a non-profit fan project, not affiliated with them or with Nintendo.

Third-party code included in the sources: [PNGdec](https://github.com/bitbank2/PNGdec) and [JPEGDEC](https://github.com/bitbank2/JPEGDEC) (Apache 2.0, licences in `img/`), zlib, stb_image.
