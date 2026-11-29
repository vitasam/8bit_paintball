/* players.c - the players, movement and turning
 *
 * Rules:
 *   - each player has AP_PER_TURN (8) action points per turn
 *   - one step to a neighbouring tile along a tile axis costs AP_STEP (1);
 *     there are no diagonal steps (a diagonal is two steps)
 *   - a step is only possible onto floor that nobody stands on, and only
 *     with AP left; the player then faces the way he walked (free)
 *   - turning 45 degrees costs AP_TURN (1)
 *   - ending the turn gives your players their AP back, after the
 *     computer team's turn (ai.c)
 * occupant[] (shared with the renderer) always says who stands where and
 * which way he faces (FIG_YOURS / FIG_RIVAL + facing).
 */
#include "isolib.h"
#include "game.h"

player_t players[NUM_PLAYERS];
unsigned char selected;
unsigned char turn;
unsigned int st_shots, st_steps;
unsigned char st_hits, st_own_hits;

const signed char dir_di[DIR_COUNT] = { 1, 1, 1, 0, -1, -1, -1,  0 };
const signed char dir_dj[DIR_COUNT] = {-1, 0, 1, 1,  1,  0, -1, -1 };

/* Write player p's figure (team + facing) into occupant[]. */
void place(unsigned char p)
{
    player_t *pl = &players[p];

    occupant[MAP_INDEX(pl->i, pl->j)] =
        (pl->team == TEAM_YOURS ? FIG_YOURS : FIG_RIVAL) + pl->dir;
}

/* A new match: players on their start tiles, 8 AP, turn 1, statistics
   to 0 (the field is cleared first: a match may have been played). */
void players_init(void)
{
    unsigned char p;
    player_t *pl;

    p = 0;                              /* a new match: clear the field */
    do {
        occupant[p] = FIG_NONE;
    } while (++p);
    for (p = 0; p < NUM_PLAYERS; ++p) {
        pl = &players[p];
        pl->i = map_start_i[p];
        pl->j = map_start_j[p];
        pl->ap = AP_PER_TURN;
        pl->team = p < TEAM_SIZE ? TEAM_YOURS : TEAM_RIVAL;
        pl->dir = p < TEAM_SIZE ? 6 : 2;    /* the teams face each other */
        pl->out = 0;
        place(p);
    }
    selected = 0;
    turn = 1;
    st_shots = st_steps = 0;
    st_hits = st_own_hits = 0;
}

/* Which of the 8 directions (di, dj) lies in: the 45-degree slice
   around each direction, measured on the map grid. Integer test: a
   direction is an axis if the smaller part is less than 5/12 of the
   bigger (tan 22.5 deg = 0.4142; 5/12 = 0.4167 gives the same answer
   for every offset on a 16 x 16 map). (0, 0) gives 0. */
unsigned char dir_of(signed char di, signed char dj)
{
    unsigned char ai = di < 0 ? -di : di;
    unsigned char aj = dj < 0 ? -dj : dj;

    if (12 * aj < 5 * ai) {
        return di > 0 ? 1 : 5;          /* along i */
    }
    if (12 * ai < 5 * aj) {
        return dj > 0 ? 3 : 7;          /* along j */
    }
    if (di > 0) {
        return dj > 0 ? 2 : 0;
    }
    return dj > 0 ? 4 : 6;
}

/* Move player p one step; returns 1 if he moved, 0 if the step is not
   allowed (out, no AP, off the map, not floor, someone there). */
unsigned char player_move(unsigned char p, signed char di, signed char dj)
{
    player_t *pl = &players[p];
    unsigned char ni = pl->i + di;      /* -1 wraps to 255: off the map */
    unsigned char nj = pl->j + dj;
    unsigned char to;

    if (pl->out || pl->ap < AP_STEP || ni >= MAP_SIZE || nj >= MAP_SIZE) {
        return 0;
    }
    to = MAP_INDEX(ni, nj);
    if (map_data[to] != TILE_FLOOR || occupant[to] != FIG_NONE) {
        return 0;
    }
    occupant[MAP_INDEX(pl->i, pl->j)] = FIG_NONE;
    pl->i = ni;
    pl->j = nj;
    pl->dir = dir_of(di, dj);
    pl->ap -= AP_STEP;
    place(p);
    return 1;
}

/* Turn player p by one 45-degree step: by = +1 clockwise, -1
   anticlockwise. Returns 1 if he turned (needs AP_TURN). */
unsigned char player_turn(unsigned char p, signed char by)
{
    player_t *pl = &players[p];

    if (pl->out || pl->ap < AP_TURN) {
        return 0;
    }
    pl->dir = (pl->dir + by) & (DIR_COUNT - 1);
    pl->ap -= AP_TURN;
    place(p);
    return 1;
}

/* Select your next player who is still in (1, 2, 3, 4, 1, ...). */
void select_next(void)
{
    unsigned char k;

    for (k = 0; k < TEAM_SIZE; ++k) {
        selected = (selected + 1) & (TEAM_SIZE - 1);
        if (!players[selected].out) {
            return;
        }
    }
}

/* A new turn for your team (after the computer team's turn). */
void turn_end(void)
{
    unsigned char p;

    for (p = 0; p < TEAM_SIZE; ++p) {
        players[p].ap = players[p].out ? 0 : AP_PER_TURN;
    }
    ++turn;
    selected = TEAM_SIZE - 1;   /* select_next: the first one still in */
    select_next();
}

/* How many players of a team are still in. */
unsigned char team_left(unsigned char team)
{
    unsigned char p, n = 0;

    for (p = 0; p < NUM_PLAYERS; ++p) {
        if (players[p].team == team && !players[p].out) {
            ++n;
        }
    }
    return n;
}
