# 8-bit Paintball

A turn-based **paintball** tactics game for 8-bit computers. Two teams of four meet on a field of pillars; nobody gets hurt: a player hit by paint is simply out. You command your team with action points, a computer team plays by the same rules and knows only what it has seen.

The first version runs on the [**Multitech Micro-Professor II (MPF-II)**](https://github.com/vitasam/mpf-ii_retro_6502), a 1982 Apple II clone, loaded from cassette. It also runs on the **Apple II+ and IIe**, from a bootable disk image.

![A short match: the title screen, moving and firing, the computer team's turn, the results](docs/img/gameplay.gif)

*A short match on EASY, recorded from a simulation of the MPF-II at real speed (long waits shortened), shown at 4:3 as on a TV.*

---

## Play it on the MPF-II

The ready-made files are in [`dist/`](dist/):

| File | What |
|---|---|
| `8bit_paintball_mpf2_v1.1.wav` | Cassette image (133 s). Play it into the MPF-II's tape input. |
| `8bit_paintball_mpf2_v1.1.bin` | The program itself: 22,693 bytes for `$4000–$98A4`. |

**From BASIC:** type `LOADT`, start the tape and wait until the MPF-II shows `PBALL 02 59 OK`, then type `CALL 16384`.

**From the Monitor:** type `4000.98A4R`, start the tape, then `4000G`.

## Play it on the Apple II

The ready-made disk image is [`dist/8bit_paintball_apple2_v1.1.dsk`](dist/): the same game (version 1.1), called **APPLE2-PAINTBALL** on screen. It boots by itself, with its own loader and no DOS, on an Apple II+ or IIe with 48 KB and a Disk II drive.

- **In an emulator** (tested in [Apple2TS](https://apple2ts.com/)): load the `.dsk` into drive 1 and boot. Choose a monochrome display ("Black and White" in Apple2TS) for the look of the MPF-II; in colour, single dots show colour fringes.
- **On a real Apple II:** write the image onto a 5¼" floppy (for example with ADTPro), or use a drive emulator that reads `.dsk` files.

The keys are the same as below, except: move with the arrows **or I J K L** (the II+ has no ↑ ↓ keys), and **turn with `,` and `.`** instead of SHIFT + ← / →. More in [platforms/apple2/README.md](platforms/apple2/README.md).

## How to play

On the **start screen** choose the difficulty with ←/→ (or the keys 1–4) and press RETURN.

Each turn every player of yours has **8 action points (AP)**:

| Key | Action | AP |
|---|---|---|
| Arrows | Step one tile (the player then faces that way) | 1 |
| SHIFT+← / SHIFT+→ | Turn 45° | 1 |
| F | Fire paint at the nearest player in the direction you face | 2 |
| SPACE | Select your next player | — |
| RETURN | End your turn: the computer team (A–D) plays, then you have 8 AP again | — |

**Aiming.** A player always faces one of 8 directions, and his gun shows which; his paint goes only that way, to the nearest player within 45° of it. There are two ways to turn him:

- **Walk:** every step turns him to face the way he walked, at no extra cost. Steps go along the tile edges, so walking leaves him facing up-right, down-right, down-left or up-left on screen.
- **Turn on the spot:** SHIFT+← / SHIFT+→ turns him 45° for 1 AP. That's the only way to face straight up, down, left or right on screen, or to aim without leaving cover.

So if you have to move anyway, end your walk with a step towards the target and save the AP for shooting.

- **Firing:** a shot needs a clear line; pillars and other players block it. The chance to hit falls with distance (shown in the panel). **One hit and the player is out.** Watch out for your own team: paint hits whoever stands in the way.
- **The computer team** knows only what it has seen. It remembers where it last saw your players, hunts for them there, and otherwise patrols. When a rival spots or shoots one of your players out of view, the screen jumps to show it.

### The screen

![The game screen with explanations](docs/img/panel.png)

**On the map** your players have hollow bodies and the rivals filled ones. The little gun at a player's side shows which way he faces; that is where his paint goes. The triangle above a head marks the selected player. Pillars and walls block both walking and paint. The view follows the selected player; press SPACE to jump to your next one.

**The panel** on the right, from top to bottom:

| Panel | Meaning |
|---|---|
| `TEAM` | One line per player of yours: `>2 AP3` = player 2, selected (`>`), 3 action points left this turn. `OUT` = hit, out of the match. A `*` at the end (`4 AP8*`) means the rivals know where this player is **right now**: they saw him on the tile where he stands. Move him somewhere they cannot see and the `*` goes; they will look for him where they saw him last. |
| `TURN 03` | The turn number. |
| `(08,11)` | **The map tile of the marked player:** column i and line j of the 16×16 field, as in [`data/map1.txt`](data/map1.txt) (the playing area is 1–14). On screen i grows towards the lower right (the → key) and j towards the lower left (the ↓ key). Your team starts around (13,13) at the bottom, the rivals around (2,2) at the top, the centre is about (8,8). The line is empty while the marker is not on screen. |
| `RIVALS` `A-CD` | The rivals still in; `-` = out (here B). |
| `HIT` `80%` | The last shot, yours or a rival's: `HIT`, `MISS` (it flew past) or `WALL` (no one in that direction; the paint hit a pillar or wall), and the chance it had. Cleared when your next turn starts. |
| `>A AP6` | Only during the computer team's turn: the rival acting and his action points left. At the end of a match: `YOU WIN` or `YOU LOSE`. |
| Bottom | The keys, as a reminder. |

**The chance to hit** depends only on the distance: 100% next to the target, about 7% less per tile, nothing beyond 15 tiles. The distance counts the longer side of the way plus half the shorter one, so 4 tiles straight and 2 to the side is 5.

**Difficulty** = how far the rivals can see (always a clear line, in any direction):

| Level | The rivals see you |
|---|---|
| 1 EASY | only as far as your screen shows |
| 2 NORMAL | up to 5 tiles away |
| 3 HARD | up to 7 tiles away |
| 4 EXPERT | up to 12 tiles away |

**After the match** a results screen shows the turns, players left, your shots, hits, shots per hit, own-team hits, steps and the **score**. Press Y to play again, N to stop.

The score is 100 per rival you hit, plus 100 per player of yours still in, minus 100 per teammate you hit yourself. A win adds 300 + 20 for each turn under 20. Everything is multiplied by the level (EASY ×1 … EXPERT ×4).

## Build from source

You need [cc65](https://cc65.github.io/) (ca65, ld65, cc65; version 2.18 or newer), Python 3 and GNU make.

```sh
make                  # build/mpf2/game.bin
make wav              # build/mpf2/game.wav, the cassette image
```

The WAV is made with `mpf2wav.py` from [vitasam/mpf-ii_retro_6502](https://github.com/vitasam/mpf-ii_retro_6502) (`Misc/MPF2Tools`). The Makefile expects that repo next to this one; otherwise:

```sh
make wav MPF2TOOLS=/path/to/mpf-ii_retro_6502/Misc/MPF2Tools
```

More about the MPF-II build, memory map and hardware: [platforms/mpf2/README.md](platforms/mpf2/README.md).

The Apple II disk image:

```sh
make PLATFORM=apple2  # build/apple2/game.dsk
```

More about the Apple II build, the boot loader and the memory map: [platforms/apple2/README.md](platforms/apple2/README.md).

## Repository layout

```
src/game/          the game in portable C: rules, computer team, screens (shared by all platforms)
src/include/       the platform interface the game calls: graphics, text, keys, sound
src/asm/           6502 assembly shared by the platforms: map view, lines, text, title, sound
platforms/mpf2/    the MPF-II platform: pages, keyboard, startup, linker config, Makefile
platforms/apple2/  the Apple II platform: the same, plus the boot loader and the disk image
data/              field map, font, title picture (text files, edit by hand)
tools/             Python scripts that turn data/ into assembler includes
docs/              game design and porting notes, pictures
dist/              ready-made files for the MPF-II and the Apple II
```

- [docs/design.md](docs/design.md): the game's rules and behaviour in detail.
- [docs/porting.md](docs/porting.md): what a new platform has to provide, and how the Apple II port differs.

## Ports

| Platform | State |
|---|---|
| Multitech MPF-II | ✅ Version 1.0 |
| Apple II (II+, IIe) | ✅ Version 1.1, tested in the Apple2TS emulator |

## Versions

| Version | Date | What |
|---|---|---|
| 1.1 | 2026-11-29 | The panel keeps the hit chance of the last shot. In 1.0 it could change during the computer team's turn to an unrelated number, often 0%. |
| 1.0 | 2026-11-29 | First release, tested on a real MPF-II. |

## License

[MIT](LICENSE) © 2026 The Random DIY. The title picture is an original drawing made for this game and is under the same license.

The MPF-II ROM is not part of this project.
