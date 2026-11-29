#!/usr/bin/env python3
"""Draw the start screen picture: a paintball player in a mask, aiming a
marker (an original drawing made for 8-bit Paintball).

Writes data/title.txt ('#' = white dot, '.' = black), 126 x 192 dots:
the left 18 bytes of the hi-res screen. tools/img2inc.py turns that file
into packed data for the game; you can also edit data/title.txt by hand
and never run this script again.

The picture is drawn at 4 times the size: smooth outlines (curves through
the given points), white fills, black outline lines and some hatching for
shadows, then reduced to single dots. Coordinates are in "TV units":
the MPF-II's dots are a little narrower than tall (280 x 192 on a 4:3
screen), so the drawing is 126 / 1.09 = 115.6 units wide and stretched
to 126 dots; on the TV it looks as drawn.

Needs Pillow (pip install pillow); only to draw the picture again, not
for `make`.

Usage: python3 tools/draw_title.py [-o data/title.txt] [--png preview.png]
"""

import argparse
from PIL import Image, ImageChops, ImageDraw

W, H = 126, 192         # dots; 18 bytes x 192 rows
S = 4                   # drawing scale
AX = 1.09               # dot aspect: a dot is 1/1.09 as wide as tall
OUT = 1.4               # outline width in dots


def spline(pts, closed=True, steps=8):
    """Catmull-Rom curve through the points."""
    n = len(pts)
    out = []
    rng = range(n) if closed else range(n - 1)
    for i in rng:
        p0 = pts[(i - 1) % n] if closed or i > 0 else pts[0]
        p1 = pts[i]
        p2 = pts[(i + 1) % n]
        p3 = pts[(i + 2) % n] if closed or i + 2 < n else pts[-1]
        for k in range(steps):
            t = k / steps
            t2, t3 = t * t, t * t * t
            out.append(tuple(0.5 * (2 * p1[c] + (-p0[c] + p2[c]) * t
                                    + (2 * p0[c] - 5 * p1[c] + 4 * p2[c] - p3[c]) * t2
                                    + (-p0[c] + 3 * p1[c] - 3 * p2[c] + p3[c]) * t3)
                             for c in (0, 1)))
    if not closed:
        out.append(pts[-1])
    return out


class Pic:
    def __init__(self):
        self.img = Image.new("L", (W * S, H * S), 0)
        self.d = ImageDraw.Draw(self.img)

    @staticmethod
    def P(pts):
        return [(x * AX * S, y * S) for x, y in pts]

    def shape(self, pts, smooth=True, fill=255, outline=True, width=OUT):
        """A filled shape with an outline: black round a white shape, white
        (thinner) round a black one; smooth = curve through pts."""
        q = spline(pts) if smooth else list(pts)
        self.d.polygon(self.P(q), fill=fill)
        if outline:
            col = 0 if fill else 255
            ww = width if fill else 1.0
            self.d.line(self.P(q + q[:1]), fill=col, width=int(ww * S), joint="curve")
        return q

    def line(self, pts, fill=0, width=OUT, smooth=False):
        q = spline(pts, closed=False) if smooth and len(pts) > 2 else pts
        self.d.line(self.P(q), fill=fill, width=int(width * S), joint="curve")

    def dot(self, x, y, r, fill=0):
        cx, cy = x * AX * S, y * S
        self.d.ellipse([cx - r * S, cy - r * S, cx + r * S, cy + r * S], fill=fill)

    def tube(self, pts, w):
        """A sleeve: white, w units thick, black outline, round ends."""
        q = spline(pts, closed=False) if len(pts) > 2 else pts
        for col, ww in ((0, w + 2 * OUT), (255, w)):
            self.d.line(self.P(q), fill=col, width=int(ww * S), joint="curve")
            for x, y in (q[0], q[-1]):
                self.dot(x, y, ww / 2 / AX if False else ww / 2, fill=col)

    def hatch(self, pts, step=3.0, slope=1.0, smooth=True):
        """Black diagonal lines inside the shape (shadow)."""
        q = spline(pts) if smooth else list(pts)
        mask = Image.new("L", self.img.size, 0)
        ImageDraw.Draw(mask).polygon(self.P(q), fill=255)
        lines = Image.new("L", self.img.size, 0)
        ld = ImageDraw.Draw(lines)
        w, h = self.img.size
        sp = int(step * S)
        for x0 in range(-2 * h, w + 2 * h, sp):
            ld.line([(x0, h), (x0 + h * slope, 0)], fill=255, width=int(1.0 * S))
        cut = ImageChops.multiply(mask, lines)
        self.img = ImageChops.subtract(self.img, cut)
        self.d = ImageDraw.Draw(self.img)


def draw(p):
    """Front view, light from the upper left: black shadow shapes on the
    right side of each form, white highlights on black parts."""
    BLACK = 0

    def spot(pts, smooth=True):          # a black shadow area, no outline
        p.shape(pts, smooth=smooth, fill=BLACK, outline=False)

    # --- paint splats in the background ------------------------------------
    for cx, cy, r, drops in ((10, 12, 5, [(7, -3, 1.6), (-5, 6, 1.3), (3, 8, 1.1), (9, 5, 0.9)]),
                             (104, 40, 3.5, [(-5, 4, 1.2), (4, -4, 1.0), (2, 7, 0.9)])):
        p.dot(cx, cy, r, fill=255)
        for dx, dy, dr in drops:
            p.dot(cx + dx, cy + dy, dr, fill=255)

    # --- torso: padded jersey ----------------------------------------------
    torso = [(0, 192), (0, 120), (6, 96), (24, 84), (44, 80), (70, 80), (90, 84),
             (108, 96), (115.5, 118), (115.5, 192)]
    p.shape(torso, smooth=False)
    spot([(92, 89), (106, 99), (112, 120), (112, 192), (102, 192), (104, 150), (98, 110)])
    p.line([(20, 88), (16, 110), (14, 130)], smooth=True)          # shoulder pad seams
    p.line([(94, 88), (98, 108)], smooth=True)
    p.line([(30, 100), (34, 118)], width=1.0)                      # folds
    p.line([(84, 100), (80, 118)], width=1.0)

    # --- head: hood over the head, mask in front ---------------------------
    hood = [(26, 52), (28, 26), (40, 12), (56, 8), (72, 12), (84, 26), (86, 52),
            (80, 78), (32, 78)]
    p.shape(hood, fill=BLACK)                                      # dark hood, white edge
    p.line([(32, 30), (38, 18), (48, 12)], fill=255, width=1.0, smooth=True)   # lit folds
    p.line([(40, 22), (50, 16)], fill=255, width=0.9)
    # ear pieces
    p.shape([(24, 46), (32, 44), (34, 66), (28, 70), (22, 62)])
    p.shape([(80, 44), (88, 46), (90, 62), (84, 70), (78, 66)])
    p.hatch([(82, 47), (88, 47), (89, 62), (84, 68)], step=2.5)
    # goggle frame and visor
    p.shape([(28, 34), (56, 30), (84, 34), (84, 52), (56, 55), (28, 52)])
    p.shape([(24, 30), (40, 24), (56, 22), (72, 24), (88, 30), (86, 34), (56, 28), (26, 34)])  # visor
    # lens: tinted (hatched), eyes looking at you, frowning brows
    lens = [(32, 37), (56, 34), (80, 37), (80, 49), (56, 51), (32, 49)]
    p.shape(lens, smooth=False)
    p.hatch(lens, step=2.2, smooth=False)
    for ex in (45, 67):
        p.shape([(ex - 6, 43), (ex, 40.5), (ex + 6, 43), (ex, 45.5)], smooth=True)   # eye
        p.dot(ex + 1, 43, 1.5)                                     # pupil
    p.line([(38, 39.5), (51, 41.5)], width=1.6)                    # brows
    p.line([(61, 41.5), (74, 39.5)], width=1.6)
    p.line([(36, 37), (44, 36)], fill=255, width=0.9)              # reflection
    # mouth piece with vents, shadow on the right
    mouth = [(32, 54), (56, 56), (80, 54), (76, 68), (64, 80), (56, 82), (48, 80), (36, 68)]
    p.shape(mouth)
    spot([(58, 57), (80, 54), (76, 68), (64, 80), (58, 81)])
    for k, x in enumerate((50, 54, 58, 62)):                       # vents
        p.line([(x, 62), (x, 74 - abs(k - 1.5) * 2)], fill=0 if x < 58 else 255, width=1.5)
    p.line([(40, 60), (46, 70)], width=1.0)                        # side grill
    p.line([(42, 58), (48, 66)], width=1.0)

    # --- marker across the body, barrel up to the right --------------------
    import math
    a = math.radians(-30)
    ux, uy = math.cos(a), math.sin(a)          # along the marker
    nx, ny = uy, -ux                           # "up" from the marker (to upper left)
    nx, ny = -nx, -ny if False else (nx, ny)
    nx, ny = (-math.sin(a) * -1, -math.cos(a))  # perpendicular, pointing up-left
    nx, ny = (math.sin(a), -math.cos(a))
    cx, cy = 54, 136                           # middle of the body
    K = 1.25                                   # size of the marker

    def at(s, t):                              # s along, t up from the axis
        return (cx + (ux * s + nx * t) * K, cy + (uy * s + ny * t) * K)

    # ink shadows on the jersey: under the chin, in the armpits, under the marker
    spot([(34, 80), (78, 80), (66, 92), (46, 92)])
    spot([(16, 104), (24, 112), (26, 140), (18, 132)])
    spot([(96, 104), (90, 116), (88, 140), (96, 128)])
    spot([at(-30, -6), at(30, -6), at(30, -14), at(-30, -16)], smooth=False)

    def box(s0, s1, t0, t1):
        return [at(s0, t0), at(s1, t0), at(s1, t1), at(s0, t1)]

    p.shape(box(-46, -20, -6, 6), smooth=False)                    # air tank (stock)
    p.hatch(box(-46, -20, -6, -1), smooth=False, step=2.5)
    p.line([at(-34, -6), at(-34, 6)])
    p.shape(box(-22, 22, -6, 7), smooth=False, fill=BLACK)         # body
    p.line([at(-20, 4.5), at(20, 4.5)], fill=255, width=0.8)       # highlight
    p.line([at(2, 0), at(16, 0)], fill=255, width=1.0)             # bolt
    p.shape(box(22, 70, -2.5, 2.5), smooth=False, fill=BLACK)      # barrel
    p.line([at(24, 1.2), at(70, 1.2)], fill=255, width=0.7)
    p.shape(box(-6, 2, 7, 12), smooth=False, fill=BLACK)           # feed neck
    hop = [at(-18, 12), at(-16, 24), at(-6, 31), at(8, 31), at(16, 22), at(14, 12)]
    p.shape(hop)                                                   # hopper
    p.hatch([at(6, 12), at(14, 12), at(16, 22), at(8, 31), at(4, 22)], step=2.5)
    p.line([at(-17, 19), at(0, 23), at(15, 18)], smooth=True)      # lid seam
    p.line([at(-6, 26), at(4, 26)], width=1.0)                     # lid hinge
    p.shape(box(-12, -4, -6, -24), smooth=False, fill=BLACK)       # grip
    p.shape(box(8, 14, -6, -18), smooth=False, fill=BLACK)         # front grip

    # --- arms: sleeves down to the gloves on the grips ----------------------
    g1 = at(-8, -15)                           # rear grip (lower left)
    g2 = at(11, -12)                           # front grip
    p.tube([(10, 100), (6, 142), (g1[0] - 8, g1[1] + 2)], 15)        # left arm (viewer's)
    p.hatch([(0, 134), (8, 152), (30, 162), (10, 156)], step=3)
    p.line([(4, 120), (12, 122)], width=1.0)                       # sleeve folds
    p.line([(14, 146), (18, 140)], width=1.0)
    p.tube([(104, 104), (108, 148), (g2[0] + 8, g2[1] + 2)], 15)     # right arm
    spot([(106, 118), (111, 124), (111, 148), (100, 156), (104, 142)])
    p.line([(98, 126), (104, 130)], width=1.0)
    for gx, gy in (g1, g2):                    # black gloves, fingers round the grip
        p.shape([(gx - 9, gy - 5), (gx - 2, gy - 9), (gx + 7, gy - 7), (gx + 9, gy),
                 (gx + 6, gy + 8), (gx - 4, gy + 9), (gx - 10, gy + 3)], fill=BLACK)
        for k in (-4, 0, 4):
            p.line([(gx - 6, gy + k), (gx + 6, gy + k - 3)], fill=255, width=0.8)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("-o", "--output", default="data/title.txt")
    ap.add_argument("--png", help="also write a preview PNG (3x, dots as narrow as on the TV)")
    args = ap.parse_args()

    p = Pic()
    draw(p)
    small = p.img.resize((W, H), Image.BOX)
    px = small.load()
    rows = ["".join("#" if px[x, y] >= 128 else "." for x in range(W)) for y in range(H)]
    with open(args.output, "w") as f:
        f.write("; title.txt - start screen picture, 126 x 192 dots ('#' white, '.' black)\n")
        f.write("; An original drawing for 8-bit Paintball (tools/draw_title.py), MIT license.\n")
        f.write("; Edit by hand if you like: every line exactly 126 characters.\n")
        for r in rows:
            f.write(r + "\n")
    if args.png:
        prev = Image.new("1", (W, H))
        pp = prev.load()
        for y, r in enumerate(rows):
            for x, c in enumerate(r):
                pp[x, y] = 1 if c == "#" else 0
        prev.resize((int(W * 3 / AX), H * 3)).save(args.png)   # as on the TV
    print(f"{args.output}: {W} x {H} dots")


if __name__ == "__main__":
    main()
