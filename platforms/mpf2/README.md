# 8-bit Paintball on the Multitech MPF-II

The Micro-Professor II (MPF-II, 1982) is an Apple II clone with a 6502 at 1 MHz, 64 KB RAM, a 16 KB ROM with BASIC and a Monitor, and a cassette interface. It has **no hardware text mode**: all text is drawn on the hi-res screen. On screen this edition is called **MPF2-PAINTBALL**.

## Build

From the repo root, with cc65 (2.18 or newer), Python 3 and GNU make:

```sh
make            # build/mpf2/game.bin
make wav        # build/mpf2/game.wav (needs mpf2wav.py, see below)
```

`make wav` uses `mpf2wav.py` from [vitasam/mpf-ii_retro_6502](https://github.com/vitasam/mpf-ii_retro_6502) (`Misc/MPF2Tools`). By default the Makefile looks for that repo next to this one; otherwise pass `MPF2TOOLS=/path/to/Misc/MPF2Tools`.

The build:

1. `tools/font2inc.py`, `tools/gen_tiles.py`, `tools/map2inc.py` and `tools/img2inc.py` turn the font, the tile and figure images, the map and the title picture into assembler includes in `build/mpf2/`.
2. cc65 compiles the game (`src/game/*.c`); ca65 assembles it, the asm shared by all platforms (`src/asm/*.s`) and the MPF-II's own (`platforms/mpf2/*.s`).
3. ld65 links everything with `mpf2.cfg` into one binary for `$4000`.
4. `mpf2wav.py` writes the cassette image: file name `PBALL`, type `$02`, load address `$4000`.

## Load

**From BASIC:** `LOADT`, start the tape, wait for `PBALL 02 59 OK` (the last number is the block count in hex), then `CALL 16384`.

**From the Monitor:** `4000.98A4R` (start.end, then R to read the tape), then `4000G`.

The end address is `$4000` + size − 1; for Version 1.1 (22,693 bytes) that is `$98A4`. Loading takes about 133 s. To leave the game press RESET; `CALL 16384` (or `4000G`) starts it again from the start screen.

## Memory map

| Address | Use |
|---|---|
| `$0060–$0098` | zero page: the game's variables and cc65's |
| `$0800–$0C8C` | variables (BSS), not on tape |
| `$1800–$1FFF` | C stack |
| `$2000–$3FFF` | hi-res page 1 |
| `$4000–$98A4` | the game, loaded from tape; it must end below `$A000` (about 1.8 KB left) |
| `$A000–$BFFF` | hi-res page 2 |
| `$C000–$C0FF` | I/O |
| `$C100–$FFFF` | ROM |

## Hardware the game uses

Confirmed on a real MPF-II:

| Address | Use |
|---|---|
| `$2000` / `$A000` | hi-res page 1 / page 2 (Apple II byte layout: 40 bytes per row, 7 dots per byte, interleaved rows) |
| `$C054` / `$C055` | show page 1 / page 2 (read to switch) |
| `$C051` | hi-res in black and white |
| `$C000` (write) / `$C010` (read) | keyboard matrix: write a one-hot row mask, read the row's keys in bits 0–5 (1 = pressed). SHIFT is a key in the matrix, so SHIFT + arrow can be read |
| `$C030` | speaker: each access toggles it. Pulses of 22 µs give quiet sounds |

Assumption: zero page `$60–$FF` is free while the game runs (the game uses `$60–$98`); nothing has gone wrong so far.

The tape format (from `mpf2wav.py`): a pilot tone, then a header block (`name[6] type 00 start end checksum`) and data blocks of up to 256 bytes, each with a checksum.

## Files

| File | What |
|---|---|
| `Makefile` | the MPF-II build, run from the repo root |
| `mpf2.cfg` | ld65 memory layout |
| `crt0.s` | C startup |
| `hires.s` | pages, row addresses, clearing, copying |
| `keyboard.s`, `keyboard.inc` | keyboard matrix scan, key codes |
| `hw.inc` | MPF-II addresses; `PAGE_EOR` / `PAGE_HI` for the shared code |
| `platform.h` | what the C game shows differently here: name `MPF2-PAINTBALL`, key help |

Shared with the other platforms (`src/asm/`): `hwlib.s`, `isolib.s` (the C interface, `src/include/hwlib.h`, `isolib.h`), `line.s` (lines, OR or XOR), `text.s` (text from the font), `sound.s` (click, shot sweep, hit hiss), `iso.s`, `map.s` (the isometric view and the map), `title.s` (unpacks the title picture), `zp.s` and `*.inc` (zero page variables, shared constants).
