# 8-bit Paintball

A turn-based **paintball** tactics game for 8-bit computers. Two teams of four meet on a field of pillars; nobody gets hurt: a player hit by paint is simply out. You command your team with action points, a computer team plays by the same rules and knows only what it has seen.

The first version runs on the **Multitech Micro-Professor II (MPF-II)**, a 1982 Apple II clone, loaded from cassette. A port to the **Apple II** is planned.

![A short match: the title screen, moving and firing, the computer team's turn, the results](docs/img/gameplay.gif)

*A short match on EASY, recorded from a simulation of the MPF-II at real speed (long waits shortened), shown at 4:3 as on a TV.*

| Title screen | A match | After the match |
|---|---|---|
| ![Title screen](docs/img/title.png) | ![A rival in view](docs/img/play.png) | ![Results screen](docs/img/results.png) |

**Version 1.0** (2026-11-29) — tested on a real MPF-II.

---

## Play it on the MPF-II

The ready-made files are in [`dist/`](dist/):

| File | What |
|---|---|
| `8-bit_paintball_mpf2_v1.0.wav` | Cassette image (133 s). Play it into the MPF-II's tape input. |
| `8-bit_paintball_mpf2_v1.0.bin` | The program itself: 22,687 bytes for `$4000–$989E`. |

**From BASIC:** type `LOADT`, start the tape and wait until the MPF-II shows `PBALL 02 59 OK`, then type `CALL 16384`.

**From the Monitor:** type `4000.989ER`, start the tape, then `4000G`.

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

- **Firing:** a shot needs a clear line; pillars and other players block it. The chance to hit falls with distance (shown in the panel). **One hit and the player is out.** Watch out for your own team: paint hits whoever stands in the way.
- **The panel** shows your players' AP (`>` = selected, `*` = the computer team knows where he is right now), the turn, the tile of the marked player `(13,12)`, which rivals are still in, and the last shot.
- **The computer team** knows only what it has seen. It remembers where it last saw your players, hunts for them there, and otherwise patrols. When a rival spots or shoots one of your players out of view, the screen jumps to show it.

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

## Repository layout

```
src/game/          the game in portable C: rules, computer team, screens (shared by all platforms)
src/include/       the platform interface the game calls: graphics, text, keys, sound
platforms/mpf2/    the MPF-II platform: 6502 assembly, startup, linker config, Makefile
data/              field map, font, title picture (text files, edit by hand)
tools/             Python scripts that turn data/ into assembler includes
docs/              game design and porting notes, pictures
dist/              ready-made files for the MPF-II
```

- [docs/design.md](docs/design.md): the game's rules and behaviour in detail.
- [docs/porting.md](docs/porting.md): what a new platform has to provide, and notes for the Apple II port.

## Ports

| Platform | State |
|---|---|
| Multitech MPF-II | ✅ Version 1.0 |
| Apple II | Planned |

## License

[MIT](LICENSE) © 2026 The Random DIY. The title picture is an original drawing made for this game and is under the same license.

The MPF-II ROM is not part of this project.
