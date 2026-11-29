# Data

Source data for the game, kept as text so it can be edited by hand and compared easily. The scripts in `tools/` convert it (the Makefile runs them).

| File | What | Converted by |
|---|---|---|
| `map1.txt` | The 16×16 paintball field: a wall around, 22 single-tile pillars, point-symmetric, none touching. `.` floor, `#` wall, space void, `1`–`4` your players' start tiles, `A`–`D` the computer team's. Line = j, column = i; on screen the text appears turned 45° clockwise | `map2inc.py` |
| `font.txt` | 5×7 font for ASCII `$20–$5F` | `font2inc.py` |
| `title.txt` | The title picture: a paintball player in full gear, front view, holding his marker across the chest. 126×192 dots (`#` white, `.` black); every line exactly 126 characters. An original drawing made with `tools/draw_title.py`, MIT license like the rest | `img2inc.py` |
