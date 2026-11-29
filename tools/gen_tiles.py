#!/usr/bin/env python3
"""Generate the pre-rendered isometric tile and player images for platforms/mpf2/iso.s.

Why images and not lines
------------------------
The map view puts every tile centre at x = 112 + 28*a (see platforms/mpf2/iso.s).
28 = 4 * 7, so every tile starts on a byte boundary of the hi-res screen
and the same bytes can be copied for every tile: no shifting, no line
drawing, no clipping. The images are still drawn as wireframe lines,
here on the PC, with one line routine, so edges shared by two tiles get
exactly the same dots.

Each image has an AND mask and an OR pattern per byte:
  screen = (screen AND mask) OR pattern
The floor uses mask $FF (only adds its edges). The wall clears everything
inside its outline first, so a wall hides what was drawn behind it when
tiles are drawn back to front.

Geometry (dots, relative to the tile centre on the floor)
---------------------------------------------------------
  floor diamond: corners (-28,0) (0,-14) (28,0) (0,14)
  wall block:    the floor diamond raised by WALL_H for the top face,
                 three front vertical edges, two front floor edges.
                 The back edges are hidden.
  player:        a figure about 24 dots tall standing on the tile centre:
                 legs, body box, head, paint marker. Your team: hollow
                 body. Computer team: filled body. Both clear what is
                 behind them (mask = each row's span), so a player
                 stands in front of whatever was drawn before.
                 8 images per team, one per facing direction.
                 The paint marker points the way the player faces
                 (MARKERS below); diagonals at 45 degrees on screen (not
                 along the 2:1 tile edges, where they would vanish in
                 the grid); up and down are a raised / lowered marker
                 on the right-hand side.

Output format (one image)
-------------------------
  .byte top_dy, rows            first row relative to the centre (signed), row count
  then per row, top to bottom:
  .byte col_off, n              first byte column relative to the centre's
                                byte column (signed), byte count (0 = empty row)
  .byte and0, or0, and1, or1 ...   n pairs

Also writes WALL_H, so the code knows how high the wall's top face is,
and fig_lo / fig_hi: the addresses of the 16 player images, indexed by
occupant code - 1 (platforms/mpf2/map.inc): your team 1-8, computer team 9-16,
facing 0-7 within a team.

Usage
-----
  python3 tools/gen_tiles.py -o build/mpf2/tiles.inc [--wall-height 14]
                             [--wall-top none|solid|dither|lines] [--preview]

Wall top: the inside of the wall's top face can be
filled, to make walls and pillars look more solid. In black and white the
"colour" is white: solid = all dots on, dither = every other dot
(checkerboard, looks grey), lines = every other row. The outline stays.
Tile centres are always at even x and y, so the patterns line up from
tile to tile. Chosen on the real screen: solid (the Makefile's
WALL_TOP); this script's own default stays none.
"""

import argparse

HW, HH = 28, 14            # tile half-width / half-height in dots


def line(p0, p1):
    """Dots of a line, both ends included. Always drawn from the left end
    (then the top end), so a shared edge gives the same dots in every tile."""
    (x0, y0), (x1, y1) = sorted([p0, p1])
    dx, dy = x1 - x0, abs(y1 - y0)
    sy = 1 if y1 >= y0 else -1
    dots = []
    if dx >= dy:
        err = dx // 2
        y = y0
        for x in range(x0, x1 + 1):
            dots.append((x, y))
            err -= dy
            if err < 0:
                err += dx
                y += sy
    else:
        err = dy // 2
        x = x0
        for i in range(dy + 1):
            dots.append((x, y0 + i * sy))
            err -= dx
            if err < 0:
                err += dy
                x += 1
    return dots


def diamond(cy):
    l, t, r, b = (-HW, cy), (0, cy - HH), (HW, cy), (0, cy + HH)
    return [(l, t), (t, r), (l, b), (b, r)]


def floor_edges():
    return diamond(0)


def wall_edges(h):
    edges = diamond(-h)                         # top face
    edges += [((-HW, -h), (-HW, 0)),            # front vertical edges
              ((0, -h + HH), (0, HH)),
              ((HW, -h), (HW, 0))]
    edges += [((-HW, 0), (0, HH)), ((0, HH), (HW, 0))]   # front floor edges
    return edges


BODY_EDGES = [((-4, 3), (-2, -8)), ((4, 3), (2, -8)),                   # legs
              ((-5, -8), (5, -8)), ((5, -8), (5, -16)),                  # body box
              ((5, -16), (-5, -16)), ((-5, -16), (-5, -8)),
              ((0, -24), (3, -21)), ((3, -21), (0, -18)),                # head
              ((0, -18), (-3, -21)), ((-3, -21), (0, -24))]

# Paint marker per facing direction. Direction d = 0-7 turns
# clockwise on screen in 45-degree steps (on the map grid); the tile step
# (di, dj) of each direction is in src/game/players.c (dir_di / dir_dj).
# The diagonals are drawn at 45 degrees on screen, not in the 2:1 slope
# of the tile edges: at 2:1 the down-right / down-left marker lay exactly
# on the floor diamond's back edge (it passes the body at chest height,
# y = -14 + |x|/2) and could not be seen. The down diagonals start low on
# the body and the up diagonals high, so each moves away from that edge.
MARKERS = [((6, -12), (13, -12)),       # 0 right       (di, dj) = (+1, -1)
           ((6, -9), (12, -3)),         # 1 down-right  (+1,  0)
           ((7, -9), (7, -2)),          # 2 down        (+1, +1)  lowered
           ((-6, -9), (-12, -3)),       # 3 down-left   ( 0, +1)
           ((-6, -12), (-13, -12)),     # 4 left        (-1, +1)
           ((-6, -13), (-10, -17)),     # 5 up-left     (-1,  0)
           ((7, -15), (7, -22)),        # 6 up          (-1, -1)  raised
           ((6, -13), (10, -17))]       # 7 up-right    ( 0, -1)


def player_dots(filled, facing=None):
    marker = [((5, -12), (13, -15))] if facing is None else [MARKERS[facing]]
    dots = rasterize(BODY_EDGES + marker)
    if filled:
        dots |= {(x, y) for x in range(-4, 5) for y in range(-15, -8)}
    return dots


def top_fill(h, style):
    """Dots inside the wall's top face (between its edge dots on each
    row), in the given style. Empty for 'none'."""
    if style == "none":
        return set()
    top = rasterize(diamond(-h))
    fill = set()
    for y in {yy for _, yy in top}:
        xs = [x for x, yy in top if yy == y]
        for x in range(min(xs) + 1, max(xs)):
            if (style == "solid"
                    or (style == "dither" and (x + y) % 2 == 0)
                    or (style == "lines" and y % 2 == 0)):
                fill.add((x, y))
    return fill


def rasterize(edges):
    dots = set()
    for p0, p1 in edges:
        dots.update(line(p0, p1))
    return dots


def encode(dots, solid):
    """Rows of (col_off, [(and, or), ...]). solid: clear inside the outline."""
    ys = [y for _, y in dots]
    top, bottom = min(ys), max(ys)
    rows = []
    for y in range(top, bottom + 1):
        xs = sorted(x for x, yy in dots if yy == y)
        if not xs:
            rows.append((0, []))
            continue
        lo, hi = xs[0], xs[-1]
        c0, c1 = lo // 7, hi // 7               # floor division: works for x < 0
        pairs = []
        for c in range(c0, c1 + 1):
            mask, bits = 0xFF, 0
            for b in range(7):
                x = c * 7 + b
                if solid and lo <= x <= hi:
                    mask &= ~(1 << b) & 0xFF
                if (x, y) in dots:
                    bits |= 1 << b
            pairs.append((mask, bits))
        rows.append((c0, pairs))
    return top, rows


def emit(name, top, rows, comment):
    out = [f"; {comment}", f"{name}:",
           f"        .byte ${top & 0xFF:02X}, {len(rows)}"
           f"{'':10}; first row {top:+d}, {len(rows)} rows"]
    for i, (c0, pairs) in enumerate(rows):
        data = [c0 & 0xFF, len(pairs)] + [v for p in pairs for v in p]
        out.append("        .byte " + ",".join(f"${v:02X}" for v in data)
                   + f"  ; dy {top + i:+d}")
    return out


def size(rows):
    return 2 + sum(2 + 2 * len(p) for _, p in rows)


def preview(name, dots):
    xs = [x for x, _ in dots]
    ys = [y for _, y in dots]
    print(name)
    for y in range(min(ys), max(ys) + 1):
        print("".join("#" if (x, y) in dots else "." for x in range(min(xs), max(xs) + 1)))
    print()


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("-o", "--output", required=True)
    ap.add_argument("--wall-top", choices=["none", "solid", "dither", "lines"], default="none",
                    help="fill of the wall's top face (default none)")
    ap.add_argument("--wall-height", type=int, default=14,
                    help="height of the wall's top face above the floor, in dots (default 14)")
    ap.add_argument("--preview", action="store_true", help="print the images as ASCII art")
    args = ap.parse_args()
    h = args.wall_height

    floor = rasterize(floor_edges())
    wall = rasterize(wall_edges(h)) | top_fill(h, args.wall_top)
    ftop, frows = encode(floor, solid=False)
    wtop, wrows = encode(wall, solid=True)

    lines = ["; generated by tools/gen_tiles.py - do not edit",
             f"WALL_H = {h}             ; wall top face height in dots", ""]
    lines += emit("tile_floor", ftop, frows, f"floor diamond, {size(frows)} bytes")
    lines.append("")
    lines += emit("tile_wall", wtop, wrows, f"wall block, {h} dots high, top {args.wall_top}, {size(wrows)} bytes")
    names = []
    total = 0
    for team, filled in (("yours", False), ("rival", True)):
        for d in range(8):
            ftop_, frows_ = encode(player_dots(filled, d), solid=True)
            name = f"fig_{team}_{d}"
            names.append(name)
            total += size(frows_)
            lines.append("")
            lines += emit(name, ftop_, frows_,
                          f"{'your' if team == 'yours' else 'computer team'} player facing {d}, {size(frows_)} bytes")
    lines += ["", f"; player images by occupant code - 1 ({total} bytes of images)",
              "fig_lo: .lobytes " + ", ".join(names),
              "fig_hi: .hibytes " + ", ".join(names)]
    with open(args.output, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")

    if args.preview:
        preview("floor", floor)
        preview("wall", wall)
        for d in range(8):
            preview(f"player facing {d}", player_dots(False, d))
        preview("rival facing 0", player_dots(True, 0))


if __name__ == "__main__":
    main()
