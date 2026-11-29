# Porting

The game is split in two:

- **`src/game/`** — the game in portable C (cc65): rules, the computer team, the panel, the screens. It is the same on every platform.
- **`platforms/<platform>/`** — everything that touches the hardware: startup, linker config, graphics, text, keyboard, sound, and the Makefile. The MPF-II is `platforms/mpf2/`.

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
| `hw_shift()` | Was SHIFT held with the last key? (SHIFT + ←/→ turns a player) |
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
- **Memory:** the MPF-II build is 22.7 KB of code and data, plus 1.2 KB of variables, a 2 KB C stack and zero page `$60–$98`.

## Notes for the Apple II port

The MPF-II is an Apple II clone, so most of `platforms/mpf2/` should carry over: the hi-res byte layout, the line, text, view and title code, and the speaker at `$C030`. These are the differences we know of. **None of them is tested yet.**

- **Page 2 is at `$4000`, not `$A000`.** The MPF-II code selects page 2 by OR-ing `$80` into a row's high byte (`$20–$3F` → `$A0–$BF`, `draw_ofs` in `hires.s`). For `$40–$5F` that has to become an EOR with `$60`, or an add of `$20`. Page 1 is at `$2000` on both, and `$C054`/`$C055` show page 1 / page 2 on both.
- **No `$C051` black-and-white switch.** On the Apple II `$C051` switches to *text* mode. Use `$C050` (graphics), `$C057` (hi-res) and `$C052` (full screen). On a colour monitor the white dots show colour fringes; a monochrome monitor gives the MPF-II look.
- **The program cannot load at `$4000`**, because that is page 2. The 22.7 KB has to fit around both pages: from `$6000`, and with DOS 3.3 in memory only up to about `$95FF` (13.5 KB). So the port needs a smaller program, part of it at `$0800–$1FFF`, a loader without DOS, or a single page. This is the main work of the port.
- **The keyboard is different.** `$C000` gives the ASCII code of the last key (bit 7 = new key) and `$C010` clears it. An Apple II or II+ has only ← and →, and SHIFT cannot be read on its own. So moving and turning need other keys there (for example I/J/K/L to move, and `,` / `.` to turn); the Apple IIe has all four arrows.
- **Distribution:** most Apple II users load from disk, so a `.dsk` disk image rather than a tape.
