# Porting

The game is split in three:

- **`src/game/`** — the game in portable C (cc65): rules, the computer team, the panel, the screens. It is the same on every platform.
- **`src/asm/`** — 6502 assembly shared by the platforms: the C interface (`hwlib.s`, `isolib.s`), the isometric view, the map, lines, text, the title picture, sound. It reaches the hardware only through the platform's files below.
- **`platforms/<platform>/`** — everything that differs: startup (`crt0.s`), linker config, the hi-res pages (`hires.s`), the keyboard (`keyboard.s`), the addresses (`hw.inc`), what the screen says (`platform.h`), and the Makefile. The MPF-II is `platforms/mpf2/`, the Apple II `platforms/apple2/`.

The game talks to the platform only through the headers in **`src/include/`** (plus `title_draw` in `src/game/game.h`). A new platform provides these functions and variables, and the game compiles unchanged — as long as the screen is a 280×192 bitmap (see [What the game assumes](#what-the-game-assumes)).

## The platform interface

### `hwlib.h` — screen, text, keys, time

| Function | Does |
|---|---|
| `hw_init()` | Set up the machine: hi-res in black and white, draw on page 1, show page 2, keyboard ready (the game clears the pages itself) |
| `hw_clear()` | Clear the page being drawn on |
| `hw_flip()` | Show the page being drawn on; draw on the other one from now on |
| `hw_copy()` | Copy the shown page to the drawing page (so both are the same again) |
| `hw_swap()` | Draw on the shown page (used for the shot animation), or back |
| `hw_text(col, row, s)` | Text at a 40×24 grid of 7×8-dot cells, ASCII `$20–$5F` (`data/font.txt`) |
| `hw_hex(col, row, v)` | Two hex digits |
| `hw_line(x0, y0, x1, y1)` | A line; `hw_line_or()` / `hw_line_xor()` choose whether it sets or flips dots |
| `hw_key()` | Wait for a key; returns its code: ASCII for letters, digits and SPACE, and `KEY_LEFT`, `KEY_RIGHT`, `KEY_UP`, `KEY_DOWN`, `KEY_RETURN`. While waiting it counts `hw_ticks` (used to stir the dice) |
| `hw_shift()` | Was SHIFT held with the last key? (SHIFT + ←/→ turns a player; on the Apple II `,` and `.` stand for it) |
| `hw_wait(ms)` | Wait 1–255 ms |

### `isolib.h` — the isometric view

| Function / data | Does |
|---|---|
| `map_data[256]`, `map_start_i/j[8]` | The field and the start tiles (made from `data/map1.txt` by `tools/map2inc.py`) |
| `occupant[256]` | Who stands on each tile and which way he faces; kept up to date by the game |
| `iso_camera(i, j)` | Put the camera on a tile |
| `iso_scene()` | Draw the whole view (39 tiles, back to front, walls and players) on the drawing page |
| `iso_band(y0, y1)` | Redraw only rows y0–y1 of the view |
| `iso_copy_rows(y0, y1)` | Copy rows from the shown page to the drawing page |
| `iso_pos(i, j)` | Where tile (i, j) is on screen: sets `iso_x`, `iso_y`, `iso_a`, `iso_b`; returns 1 if it is in view |

### `sound.h`

`snd_click()`, `snd_shot()`, `snd_hit()`: a step click, the shot sweep, the hit hiss. They may stop the program while they play.

### `game.h`

`title_draw()`: draw the title picture (126×192 dots, `data/title.txt`) at the left of the drawing page.

## What the game assumes

- **A 280×192 bitmap** with the text grid above (40×24 cells of 7×8 dots). The view uses x 0–226, the panel columns 33–39, the start and results screens columns 19–39 next to the picture. Another resolution means changes in `src/game/view.c` and new tile images.
- **Two pages** for flicker-free drawing (`hw_flip`, `hw_copy`), or something that behaves like them.
- **Byte layout like the Apple II hi-res screen:** 7 dots per byte, bit 0 leftmost, bit 7 unused. The tile and figure images (`tools/gen_tiles.py`), the font (`tools/font2inc.py`) and the title picture (`tools/img2inc.py`) are made for it.
- **cc65 for the 6502:** the game is compiled with `-t none` and links with cc65's `none.lib`; the platform supplies the startup (`crt0.s`) and the memory layout (`.cfg`).
- **Memory:** the MPF-II build is 22.7 KB of code and data (the Apple II build 22.5 KB), plus 1.2 KB of variables, a 2 KB C stack and zero page `$60–$98`.
- **A `platform.h`** with the name shown on the start screen (`GAME_NAME`, `TITLE_ROWS`: name and version on one row or two) and the seven key-help lines of the panel (`HELP_1` … `HELP_7`).

## How the Apple II port differs

The MPF-II is an Apple II clone, so the Apple II port (`platforms/apple2/`) shares everything in `src/game/` and `src/asm/` and needed only these changes. Tested in the Apple2TS emulator as an Apple IIe and an Apple II+.

- **Page 2 is at `$4000`, not `$A000`.** The draw page is chosen by `draw_ofs`: `$00` for page 1, `PAGE_EOR` for page 2. The MPF-II ORs `$80` into a row's high byte (`$20–$3F` → `$A0–$BF`); the Apple II EORs `$60` (`$20–$3F` → `$40–$5F`). The shared code does this with the macro `PAGE_HI` and the constant `PAGE_EOR` from the platform's `hw.inc`. Page 1 is at `$2000` on both, and `$C054`/`$C055` show page 1 / page 2 on both.
- **No `$C051` black-and-white switch.** On the Apple II `$C051` switches to *text* mode. `hires.s` uses `$C050` (graphics), `$C052` (full screen) and `$C057` (hi-res). On a colour monitor single dots show colour fringes; a monochrome monitor (or an emulator's monochrome mode) gives the MPF-II look.
- **The game lives at `$6000–$BFFF`**, above both pages, and is loaded by our own boot sector (`boot.s`) without DOS: the Disk II controller's ROM loads the boot sector, which then uses the ROM's own sector read routine to load tracks 1–6 (about 4 s). `tools/mkdsk.py` builds the `.dsk`. The variables and the C stack stay at `$0800–$1FFF`, as on the MPF-II.
- **The keyboard is different.** `$C000` gives the ASCII code of the last key (bit 7 = new key) and `$C010` clears it. An Apple II+ has only ← and →, and SHIFT cannot be read on its own. `keyboard.s` therefore turns the codes into the MPF-II's key codes: I/J/K/L work as the arrows, and `,` / `.` are reported as ← / → with SHIFT held (turning); lower case is folded to upper case. So `src/game/main.c` is the same for both.
- **What the screen says** (the name and the key help in the panel) comes from the platform's `platform.h`.
- **Distribution:** a bootable `.dsk` disk image instead of a tape.
