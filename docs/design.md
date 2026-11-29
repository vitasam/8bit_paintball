# Game design

8-bit Paintball is a turn-based paintball tactics game. Nobody gets hurt: you command a team of 4 players, each with action points (AP) per turn to move, turn and fire paint. A computer team with the same rules takes its turn after yours. A player hit by paint is **out** and leaves the field. You win when every rival is out, and lose when all your players are.

This document describes the game as it is in Version 1.1 (MPF-II). The rules live in `src/game/` and are the same for every platform; the numbers on screen (dots, rows, columns) are those of a 280×192 black-and-white bitmap.

## The field

- A **16×16 tile map** (`data/map1.txt`): a wall around a 14×14 field with **22 single-tile pillars** (paintball bunkers). The field is point-symmetric for a fair match: a pillar at (i, j) has a twin at (15−i, 15−j), and the start tiles mirror each other too. No two pillars touch, not even at a corner. An open lane crosses the middle: the tiles with `i + j = 15`, which run left to right across the screen halfway between the two start corners. The straight line from one start corner to the other is blocked by the pillars at (5,5) and (10,10).
- Your team starts at the bottom of the screen around (13,13), on (13,12), (12,13), (14,13) and (13,14); the computer team mirrored around (2,2), on (2,3), (3,2), (1,2) and (2,1).
- Maps are text: line = j, column = i; `.` floor, `#` wall or pillar, space void, `1`–`4` your start tiles, `A`–`D` the computer team's. On screen the text appears turned 45° clockwise.

## The view

- **Pseudo-isometric wireframe**, white on black. Floor tiles are 56×28-dot diamonds; 39 tiles around the camera tile are on screen (the map area is x 0–224, the edge of the view ragged: only whole tiles are drawn). In view coordinates a = di − dj and b = di + dj (relative to the camera tile), the view holds −3 ≤ a ≤ 3 and −5 ≤ b ≤ 5; a tile's floor centre is at x = 112 + 28a, y = 100 + 14b.
- **Walls and pillars** are blocks 14 dots high with white tops, drawn back to front, so they hide what is behind them; a player right behind a pillar shows his head and body above it.
- **Players** are figures about 24 dots tall. Your team: hollow body; the computer team: filled body. The paint marker points the way the player faces (8 directions; the diagonals at 45° on screen). A small triangle above the head marks the selected player.

  ![The 16 figures: your team on top, the computer team below; facing right, down-right, down, down-left, left, up-left, up, up-right](img/facing_figures.png)

- **Scrolling:** the camera jumps to your selected player when he reaches the outer ring of the view.
- **A shot:** a falling sweep sound, a 3×3 paintball flies at chest height from the shooter to the target, then a splat with a hiss for a hit, or a splat where the paint hits a pillar or wall. A miss flies to the target and disappears.
- **The computer team's turn:** the camera stays on your team and only what happens in view is drawn, with a short pause (150 ms) after each action you can see. The marker sits over the rival who acts when he is in view. **The camera jumps** when a rival is about to fire at one of your players, or spots one the team did not know about, if one of the two is out of view: it goes half way between them (on EASY both always fit) and pauses 0.5 s. After the computer turn the camera returns to your selected player if needed.
- **Double buffering:** both hi-res pages always show the same picture; changes are drawn on the hidden page, shown, and copied back. A step redraws only a band of rows around the player.

## The panel

A text panel on the right (columns 33–39, behind a line at x = 227):

| Row | Shows |
|---|---|
| 0–1 | `PAINT` / `BALL` |
| 3–7 | `TEAM`, then one line per player: `>1 AP8*` — `>` selected, AP left, `*` the computer team knows where he is right now; `OUT` when hit |
| 9 | `TURN 01` |
| 10 | the tile of the marked player, `(13,12)` = (i, j); blank when the marker is not on screen, so an unseen rival's place is not given away |
| 11–12 | `RIVALS`, `ABCD` (`-` for a rival who is out) |
| 13–14 | the last shot: `HIT` / `MISS` / `WALL` and the chance that shot had (`93%`); cleared at a new turn |
| 15 | during the computer turn the rival acting (`>A AP6`); at the end `YOU` / `WIN` or `LOSE` (rows 15–16) |
| 17–23 | key help |

## Rules

| Item | Rule |
|---|---|
| Teams | 4 against 4 |
| Action points | 8 per player per turn |
| Step | 1 AP, one tile along a tile axis (the arrow keys); no diagonal steps. The player then faces the way he walked. A step onto a pillar, a wall, off the map or onto another player is refused (no AP spent) |
| Turn | 1 AP per 45° (SHIFT+← anticlockwise, SHIFT+→ clockwise) |
| Fire | 2 AP. The shot goes to the **nearest player inside the 45° sector** the shooter faces whose line is clear. The sector is measured on the map grid: ±22.5° around the facing (integer test: the smaller part of the offset is less than 5/12 of the bigger). With nobody in the sector the paint flies along the facing line to the first pillar or wall; the AP are spent anyway |
| Line of sight | pillars, walls and players of both teams block. The tiles between two players are found with Bresenham's line, always traced from the same end, so A sees B exactly when B sees A |
| Distance | the longer side of the offset + half the shorter side, rounded down |
| Hit chance | (16 − distance) / 15: certain at 1 tile, 0 from 16 tiles. Dice: a 16-bit random generator mixed with the time the player took for his keys |
| Hits | **one hit = out**, at any distance. Friendly fire counts: paint hits whoever is in the way, your own players too |
| Your turn | move your players in any order; SPACE selects the next one, RETURN ends the turn |
| End | every rival out: you win; all your players out: you lose |

## The computer team

It plays by the same rules and costs (8 AP per player). Rivals A, B, C, D act one after another, each until he has nothing more to do, one action at a time:

1. **Fire** if the player he would hit is one of yours, he **sees** him (see below) and the chance is at least 5/15. Never at a teammate.
2. Otherwise **turn** one step towards the best of your players he sees (chance at least 5/15), if he has the AP to turn and then fire. If he sees one but cannot do that and has fewer than 3 AP left, he stays.
3. Otherwise **step** towards the nearest spot where the team last saw one of your players, along the shortest way over the floor (a breadth-first distance map; players block the step, not the way). With nothing known it **patrols**: the field centre (8,7), your corner (13,13), (13,2), (2,13), and round again — the next point when a rival reaches the current one. He stops when no free tile brings him closer.

**It knows only what it has seen.** A rival sees one of your players when the line between them is clear (as for a shot), whichever way the rival faces, and within the reach of the difficulty level. The team shares what it sees and remembers each of your players' last-seen spot. It watches during your turn too: after each of your steps and shots. A rival who reaches a remembered spot (on it or next to it) and does not find the player there forgets it.

**Difficulty** = how far the rivals see:

| Level | Reach |
|---|---|
| 1 EASY (default) | only as far as your screen shows: the rival would be in view with the camera on your player (−3 ≤ a ≤ 3, −5 ≤ b ≤ 5, about 3–4 tiles, more up and down than sideways). The same both ways: if he sees you, you would see him on your screen |
| 2 NORMAL | up to 5 tiles |
| 3 HARD | up to 7 tiles |
| 4 EXPERT | up to 12 tiles |

## Screens

- **Start screen:** the title picture on the left (an original drawing, 126×192 dots, `data/title.txt`: a paintball player in full gear with his marker across the chest); on the right `MPF2-PAINTBALL V1.1`, `4 AGAINST 4`, the difficulty `< 1 EASY >` and what it means. ←/→ or 1–4 choose, RETURN starts.
- **Match over:** `YOU WIN` / `YOU LOSE` in the panel for 2 s, then the results screen.
- **Results screen:** the picture again; on the right `YOU WIN!` or `YOU LOSE` and the level, then `TURNS`, `YOUR TEAM LEFT`, `RIVALS LEFT`, your team's `SHOTS`, `HITS`, `SHOTS PER HIT` (one decimal; `-` without hits), `OWN TEAM HIT`, `STEPS`, and the `SCORE`. `START AGAIN?`: Y or RETURN goes back to the start screen (the level stays chosen) for a new match; N ends with `THANKS FOR PLAYING` / `RESET TO LEAVE`.

**Score:**

- +100 for each rival you hit
- +100 for each of your players still in
- −100 for each of your players you hit yourself
- a win adds +300, and +20 for each turn under 20
- everything × the level (EASY 1, NORMAL 2, HARD 3, EXPERT 4); never below 0

Example: a win in turn 8 on NORMAL, 4 rivals hit, 3 of your players left: (400 + 300 + 300 + 12 × 20) × 2 = 2,480.

## Sounds

| Event | Sound |
|---|---|
| Step | a click |
| Shot | a quiet falling sweep, 3.9 → 0.8 kHz, 0.11 s |
| Hit | a quiet hiss (noise), 0.24 s |

A sound stops the program while it plays (0.1–0.25 s).
