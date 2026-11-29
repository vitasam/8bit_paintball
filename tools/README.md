# Tools

Python 3 scripts that turn the source data into assembler includes. The Makefile runs them; their output goes to `build/<platform>/` and is never committed. They need only Python's standard library, except `draw_title.py`.

| Script | Does |
|---|---|
| `font2inc.py` | `data/font.txt` → `font.inc`: the 5×7 font as 7×8-dot cells |
| `gen_tiles.py` | floor, wall and player images for the isometric view → `tiles.inc`. Your team hollow, the computer team filled, 8 facings each. `--wall-height`, `--wall-top none\|solid\|dither\|lines`; `--preview` prints the images as ASCII art |
| `map2inc.py` | `data/map1.txt` → `map1.inc`: the tiles and the players' start tiles |
| `img2inc.py` | `data/title.txt` → `title.inc`: the title picture packed column after column with runs (3456 → 1455 bytes), unpacked by `platforms/mpf2/title.s` |
| `draw_title.py` | draws the title picture and writes `data/title.txt` (`--png` for a preview). Not run by the Makefile: only to draw the picture again. Needs Pillow (`pip install pillow`) |

The images are made for a hi-res screen with 7 dots per byte (MPF-II, Apple II).
