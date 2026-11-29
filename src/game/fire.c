/* fire.c - firing paint, seeing
 *
 * Rules (see docs/design.md):
 *   - a shot costs AP_FIRE (2)
 *   - target: the nearest player (either team: friendly fire) inside the
 *     45-degree slice the shooter faces (dir_of), whose line from the
 *     shooter is clear; off-screen players count too
 *   - line of sight: every tile between the two must be floor with
 *     nobody on it (pillars, walls and players all block)
 *   - distance in tiles: longer side + half the shorter side (close to
 *     the straight-line distance); hit chance 15/15 at 1 tile, falling
 *     by 1/15 per tile, 0 from FIRE_RANGE (16) tiles
 *   - hit: the target is out and leaves the field
 *   - nobody in the slice: the paint flies along the facing line to the
 *     first pillar or wall; the AP are spent anyway
 * Seeing (for the computer team): a clear line, as for a shot,
 * in any facing, within the reach of the difficulty level (sight()).
 */
#include "hwlib.h"
#include "isolib.h"
#include "game.h"

unsigned char shot_target;
unsigned char shot_chance;
unsigned char shot_end_i, shot_end_j;
unsigned char shot_last_i, shot_last_j;
unsigned dice = 0xACE1;         /* never 0 */

static unsigned char blocked(unsigned char i, unsigned char j)
{
    unsigned char k;

    if (i >= MAP_SIZE || j >= MAP_SIZE) {
        return 1;
    }
    k = MAP_INDEX(i, j);
    return map_data[k] != TILE_FLOOR || occupant[k] != FIG_NONE;
}

/* Is every tile strictly between (i0, j0) and (i1, j1) free? Bresenham
   over tiles, always traced from the lower end of the longer axis, so
   the line from A to B is the same as from B to A. */
static unsigned char clear_line(unsigned char i0, unsigned char j0,
                                unsigned char i1, unsigned char j1)
{
    unsigned char ai, aj, k, t;
    signed char si, sj, err;

    ai = i1 > i0 ? i1 - i0 : i0 - i1;
    aj = j1 > j0 ? j1 - j0 : j0 - j1;
    if ((ai >= aj && i0 > i1) || (ai < aj && j0 > j1)) {
        t = i0; i0 = i1; i1 = t;        /* swap the ends */
        t = j0; j0 = j1; j1 = t;
    }
    si = i1 > i0 ? 1 : -1;
    sj = j1 > j0 ? 1 : -1;
    if (ai >= aj) {
        err = ai / 2;
        for (k = 1; k < ai; ++k) {
            i0 += si;
            err -= aj;
            if (err < 0) {
                err += ai;
                j0 += sj;
            }
            if (blocked(i0, j0)) {
                return 0;
            }
        }
    } else {
        err = aj / 2;
        for (k = 1; k < aj; ++k) {
            j0 += sj;
            err -= ai;
            if (err < 0) {
                err += aj;
                i0 += si;
            }
            if (blocked(i0, j0)) {
                return 0;
            }
        }
    }
    return 1;
}

/* A number 0-14 for the hit roll. The generator is a 16-bit Galois LFSR
   (as the hiss in platforms/mpf2/sound.s); before each roll the key-wait counter
   is mixed in, so the result depends on the player's timing. */
static unsigned char roll15(void)
{
    unsigned char k;

    dice ^= hw_ticks;
    if (dice == 0) {
        dice = 0xACE1;
    }
    for (k = 0; k < 8; ++k) {
        if (dice & 1) {
            dice = (dice >> 1) ^ 0xB400;
        } else {
            dice >>= 1;
        }
    }
    return dice % 15;
}

/* Distance in tiles: longer side + half the shorter side. */
static unsigned char tile_dist(signed char di, signed char dj)
{
    unsigned char ai = di < 0 ? -di : di;
    unsigned char aj = dj < 0 ? -dj : dj;

    return ai > aj ? ai + aj / 2 : aj + ai / 2;
}

/* How far the computer team sees, per level (LEVEL_SCREEN: see sight). */
static const unsigned char sight_max[LEVELS] = { 0, 5, 7, 12 };

/* Can player p see tile (i, j)? A clear line (as for a shot), whichever
   way p faces, and within reach for the difficulty level: on level
   LEVEL_SCREEN the tile must be in view with the camera on p's tile
   (-3 <= a <= 3, -5 <= b <= 5, as iso.s; the same both ways, so p sees
   q exactly when q sees p), otherwise at most sight_max[level] tiles.
   Returns 0 if not, else FIRE_RANGE - distance: the hit chance in 15ths
   (16 for his own tile). Used by the computer team. */
unsigned char sight(unsigned char p, unsigned char i, unsigned char j)
{
    player_t *pl = &players[p];
    signed char di = i - pl->i;
    signed char dj = j - pl->j;
    signed char a = di - dj;
    signed char b = di + dj;
    unsigned char d = tile_dist(di, dj);

    if (level == LEVEL_SCREEN) {
        if (a < -3 || a > 3 || b < -5 || b > 5) {
            return 0;
        }
    } else if (d > sight_max[level]) {
        return 0;
    }
    if (!clear_line(pl->i, pl->j, i, j)) {
        return 0;
    }
    return FIRE_RANGE - d;
}

/* Whom would player p hit if he fired now? Sets shot_target (NOBODY if
   nobody is in the slice faced) and shot_chance; no AP, no dice. */
void player_aim(unsigned char p)
{
    player_t *pl = &players[p];
    player_t *q;
    unsigned char k, d, best_d = 255;
    signed char di, dj;

    shot_target = NOBODY;
    for (k = 0; k < NUM_PLAYERS; ++k) {
        q = &players[k];
        if (k == p || q->out) {
            continue;
        }
        di = q->i - pl->i;
        dj = q->j - pl->j;
        if (dir_of(di, dj) != pl->dir) {
            continue;
        }
        d = tile_dist(di, dj);
        if (d < best_d && clear_line(pl->i, pl->j, q->i, q->j)) {
            best_d = d;
            shot_target = k;
        }
    }
    shot_chance = best_d >= FIRE_RANGE ? 0 : FIRE_RANGE - best_d;
}

/* Player p fires. Returns SHOT_NONE / SHOT_WALL / SHOT_MISS / SHOT_HIT
   and sets shot_target, shot_chance, shot_end_* / shot_last_*. */
unsigned char player_fire(unsigned char p)
{
    player_t *pl = &players[p];
    player_t *q;

    if (pl->out || pl->ap < AP_FIRE) {
        return SHOT_NONE;
    }
    pl->ap -= AP_FIRE;
    player_aim(p);

    if (shot_target == NOBODY) {        /* along the facing line */
        shot_chance = 0;
        shot_last_i = pl->i;
        shot_last_j = pl->j;
        for (;;) {
            shot_end_i = shot_last_i + dir_di[pl->dir];
            shot_end_j = shot_last_j + dir_dj[pl->dir];
            if (blocked(shot_end_i, shot_end_j)) {
                return SHOT_WALL;
            }
            shot_last_i = shot_end_i;
            shot_last_j = shot_end_j;
        }
    }

    if (roll15() >= shot_chance) {
        return SHOT_MISS;
    }
    q = &players[shot_target];
    q->out = 1;
    q->ap = 0;
    occupant[MAP_INDEX(q->i, q->j)] = FIG_NONE;
    return SHOT_HIT;
}
