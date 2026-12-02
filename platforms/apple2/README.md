# 8-bit Paintball on the Apple II

The Apple II+ and IIe (48 KB, 6502 at 1 MHz) with a Disk II drive. The game comes as a bootable disk image with its own boot loader; no DOS is needed. On screen this edition is called **APPLE2-PAINTBALL**.

Tested in the [Apple2TS](https://apple2ts.com/) emulator as an Apple IIe and an Apple II+. Not yet tested on a real Apple II.

## Build

From the repo root, with cc65 (2.18 or newer), Python 3 and GNU make:

```sh
make PLATFORM=apple2    # build/apple2/game.dsk
```

The build:

1. `tools/font2inc.py`, `tools/gen_tiles.py`, `tools/map2inc.py` and `tools/img2inc.py` turn the font, the tile and figure images, the map and the title picture into assembler includes in `build/apple2/`.
2. cc65 compiles the game (`src/game/*.c`); ca65 assembles it, the asm shared by all platforms (`src/asm/*.s`) and the Apple II's own (`platforms/apple2/*.s`).
3. ld65 links everything with `apple2.cfg` into one binary for `$6000`, and the boot sector (`boot.s`) with `boot.cfg`.
4. `tools/mkdsk.py` writes the disk image: the boot sector on track 0, the game on tracks 1–6.

## Play

**In an emulator:** load the `.dsk` into drive 1 and boot (in Apple2TS: open the disk, it boots by itself). For the black-and-white look choose a monochrome display (Apple2TS: "Black and White").

**On a real Apple II:** the disk needs a standard 16-sector Disk II controller. Either write the image onto a 5¼" floppy (for example with ADTPro over a serial or cassette-port connection), or use a drive emulator that reads `.dsk` files from an SD card.

While loading (about 4 s) the text screen shows `PAINTBALL` and a grid with one cell per sector; then the start screen appears. To leave, switch off or reboot.

## Keys

| Key | Does |
|---|---|
| ← → ↑ ↓ or J L I K | move (the II+ has only ← and →: use I and K for up and down) |
| `,` / `.` (also `<` `>`) | turn left / right (on the MPF-II: SHIFT + ← / →) |
| F | fire |
| SPACE | next player |
| RETURN | end the turn |

Upper and lower case both work. Start screen: ← → or 1–4 choose the difficulty, RETURN starts. Results screen: Y (or RETURN) starts again, N stops.

The Apple II remembers the last key pressed, so a key pressed while the game is busy (for example during the computer team's turn) is acted on afterwards.

## Memory map

| Address | Use |
|---|---|
| `$0060–$0098` | zero page: the game's variables and cc65's |
| `$0300–$07FF` | while loading: the Disk II ROM's buffer and the text screen |
| `$0800–$0C72` | while loading: the boot sector; then the game's variables (BSS) |
| `$1800–$1FFF` | C stack |
| `$2000–$3FFF` | hi-res page 1 |
| `$4000–$5FFF` | hi-res page 2 |
| `$6000–$B7C4` | the game, 22,469 bytes, loaded from the disk; it must end below `$C000` |
| `$C000–$C0FF` | I/O |

## The boot loader

The Disk II controller's ROM reads track 0, sector 0 to `$0800` and jumps to `$0801`. `boot.s` then:

1. puts an RTS at `$0801`, so that every later call of the ROM's sector read routine (`$Cn5C`, which ends with `JMP $0801`) returns to the loader;
2. clears the text screen and shows `PAINTBALL` and a grid of one row per track and one cell per sector;
3. steps the head one track in (two half-track steps), then reads the track's sectors in the order 0, 2, 4, … 14, 1, 3, … 15: the ROM needs about 10 ms to decode a sector, so the next one has already passed, and every other sector gets a whole track in about two turns of the disk;
4. stops after the last page, turns the motor off and jumps to the start address.

The last 6 bytes of the boot sector (`PB`, load page, number of pages, start address) are filled in by `tools/mkdsk.py`.

## Disk layout

| Where | What |
|---|---|
| track 0, sector 0 | the boot sector |
| track 1 + n / 16, physical sector n mod 16 | page n of the game |

A `.dsk` file keeps the sectors of each track in DOS 3.3 order (physical sector p is the file's sector 7p mod 15, sector 15 stays 15), as emulators expect. The disk has no DOS and no catalog.

## Hardware the game uses

Tested in Apple2TS (IIe and II+):

| Address | Use |
|---|---|
| `$2000` / `$4000` | hi-res page 1 / page 2 |
| `$C050`, `$C052`, `$C057` | graphics, full screen, hi-res |
| `$C054` / `$C055` | show page 1 / page 2 |
| `$C000` / `$C010` | keyboard: ASCII code with bit 7 set for a new key / clear it |
| `$C030` | speaker: each access toggles it |
| `$C080 + slot × 16 …` | Disk II: head phases, motor (boot loader only) |
| `$Cn5C`, `$FCA8`, `$FC58`, `$FBC1` | Disk II ROM sector read, Monitor WAIT, HOME, BASCALC (boot loader only) |

`$C051` is text mode on the Apple II (on the MPF-II it is black-and-white hi-res), so the game does not use it.

## Files

| File | What |
|---|---|
| `Makefile` | the Apple II build, run from the repo root: game, boot sector, disk image |
| `apple2.cfg` | ld65 memory layout of the game |
| `boot.s`, `boot.cfg` | the boot sector and its layout |
| `crt0.s` | C startup |
| `hires.s` | pages, row addresses, clearing, copying |
| `keyboard.s`, `keyboard.inc` | the keyboard: ASCII codes → the game's key codes (I J K L, `,` `.`) |
| `hw.inc` | Apple II addresses; `PAGE_EOR` / `PAGE_HI` for the shared code |
| `platform.h` | what the C game shows differently here: the name `APPLE2-PAINTBALL` (version on the row below), the key help |

The rest of the asm is shared with the MPF-II (`src/asm/`).
