/* ai.c - the computer team's turn
 *
 * The computer paintball team plays by your rules: 8 AP per player per
 * turn, step 1, turn 45 degrees 1, fire 2, same firing rules
 * (fire.c). It knows only what it has seen:
 *
 *   - a rival sees one of your players when there is a clear tile line
 *     between them, whichever way the rival faces, within the reach of
 *     the difficulty level chosen on the start screen: EASY (default)
 *     only as far as your screen shows, then 5, 7 or 12 tiles
 *     (sight() in fire.c)
 *   - the team shares what it sees and remembers where it last saw each
 *     of your players (known[], known_i[], known_j[])
 *   - it watches during your turn too: after each of your steps and
 *     shots, the player who acted is checked (sight_player)
 *   - a rival who reaches a remembered spot (stands on it or next to it)
 *     and does not find the player there drops that memory
 *   - with nothing known, the team walks a patrol route
 *
 * Each rival still in, A to D, acts until he has nothing more to do.
 * One action at a time:
 *   1. fire, if the player he would hit (player_aim) is one of yours,
 *      he sees him, and the chance is at least AI_MIN_CHANCE (never at
 *      a team mate)
 *   2. otherwise, if he sees one of your players with at least
 *      AI_MIN_CHANCE and has the AP to turn towards him and fire: turn
 *      one step towards him (the best chance first); if he sees one but
 *      cannot do that and has fewer than 3 AP left, he stops
 *   3. otherwise step towards the nearest remembered spot (or the patrol
 *      point), along a distance map over the floor, onto a free tile; he
 *      stops when no free tile brings him closer (e.g. next to a player
 *      standing in the way)
 * The camera stays on your team: what happens out of view is not drawn.
 * But it jumps so that you see the rival and your
 * player
 *   - before a rival fires at one of your players, and
 *   - when a rival spots one of your players he did not know about,
 * if one of the two is out of view: the camera goes half way between
 * them (on EASY both always fit; on the longer levels a ball from out of
 * view is drawn from where it enters the view). After the computer turn
 * the camera goes back to your selected player if he is out of view.
 */
#include "hwlib.h"
#include "isolib.h"
#include "sound.h"
#include "game.h"

unsigned char level;            /* difficulty, see game.h */
unsigned char known[TEAM_SIZE];
unsigned char known_i[TEAM_SIZE], known_j[TEAM_SIZE];

/* Patrol route when nothing is known: the field centre, your start
   corner, the right corner, the left corner, again. All floor tiles. */
#define PATROL_POINTS 4
static const unsigned char patrol_i[PATROL_POINTS] = { 8, 13, 13,  2 };
static const unsigned char patrol_j[PATROL_POINTS] = { 7, 13,  2, 13 };
static unsigned char patrol;

/* Distance map: steps to the nearest goal tile over floor; 255 = no
   way. Players do not block it (they only block the step itself): with
   players as walls, a goal ringed by players - your start corner, at the
   start - could not be reached at all, and the rivals stood still. So
   the map depends only on the goals and is made again only when they
   change (map_ok = 0). */
#define FAR 255
static unsigned char dist[256];
static unsigned char queue[256];
static unsigned char q_head, q_tail, q_d, q_n;
static unsigned char map_ok;

/* Your player a rival has just spotted (NOBODY: none), and the rival. */
static unsigned char contact = NOBODY, contact_r;

/* A new match: the computer team knows nothing, patrols from the start. */
void ai_init(void)
{
    unsigned char k;

    for (k = 0; k < TEAM_SIZE; ++k) {
        known[k] = 0;
    }
    patrol = 0;
    map_ok = 0;
    contact = NOBODY;
}

/* Rival r and your player k into view: if one of them is out of view,
   the camera jumps half way between them, then a pause. */
static void show_pair(unsigned char r, unsigned char k)
{
    player_t *a = &players[r];
    player_t *b = &players[k];

    if (iso_pos(a->i, a->j) && iso_pos(b->i, b->j)) {
        return;
    }
    view_at((a->i + b->i + 1) / 2, (a->j + b->j + 1) / 2);
    hw_wait(AI_JUMP_MS);
    hw_wait(AI_JUMP_MS);
}

/* Show a contact made by the last sight_rival, if any. */
static void show_contact(void)
{
    if (contact != NOBODY) {
        show_pair(contact_r, contact);
        contact = NOBODY;
    }
}

/* Is player p on tile (i, j) or on one of its 4 neighbours? */
static unsigned char reached(unsigned char p, unsigned char i, unsigned char j)
{
    unsigned char ai = players[p].i - i;
    unsigned char aj = players[p].j - j;

    if (ai == 0) {
        return aj <= 1 || aj == 255;
    }
    return aj == 0 && (ai == 1 || ai == 255);
}

/* Remember / forget where your player k is (the goals change). */
static void learn(unsigned char k)
{
    player_t *q = &players[k];

    if (!known[k] || known_i[k] != q->i || known_j[k] != q->j) {
        known_i[k] = q->i;
        known_j[k] = q->j;
        known[k] = 1;
        map_ok = 0;
    }
}

static void forget(unsigned char k)
{
    if (known[k]) {
        known[k] = 0;
        map_ok = 0;
    }
}

/* Rival r looks around: learns where every player of yours he sees is,
   and drops the memory of a spot he reached when the player is gone.
   Players who are out are forgotten. */
static void sight_rival(unsigned char r)
{
    unsigned char k;
    player_t *q;

    for (k = 0; k < TEAM_SIZE; ++k) {
        q = &players[k];
        if (q->out) {
            forget(k);
        } else if (sight(r, q->i, q->j)) {
            if (!known[k]) {
                contact = k;            /* spotted: show it (show_contact) */
                contact_r = r;
            }
            learn(k);
        } else if (known[k] && reached(r, known_i[k], known_j[k])) {
            forget(k);                  /* he is not there any more */
        }
    }
}

/* Your player k has stepped or fired: does a rival see him? */
void sight_player(unsigned char k)
{
    unsigned char r;
    player_t *q = &players[k];

    for (r = TEAM_SIZE; r < NUM_PLAYERS; ++r) {
        if (!players[r].out && sight(r, q->i, q->j)) {
            learn(k);
            return;
        }
    }
}

#define VISIT(n)                                                      \
    q_n = (n);                                                        \
    if (dist[q_n] == FAR && map_data[q_n] == TILE_FLOOR) {            \
        dist[q_n] = q_d;                                              \
        queue[q_tail++] = q_n;                                        \
    }

/* Fill dist[] from the goal tiles already in queue[0..q_tail-1] (with
   dist 0). Breadth first: each tile is queued once. The map has a wall
   all round, so k +/- 1 and k +/- 16 of a floor tile stay on the map. */
static void distance_map(void)
{
    unsigned char k;

    q_head = 0;
    while (q_head != q_tail) {
        k = queue[q_head++];
        q_d = dist[k] + 1;
        VISIT(k + 1);
        VISIT(k - 1);
        VISIT(k + 16);
        VISIT(k - 16);
    }
}

/* Goals for rival r: the remembered spots, or the patrol point (the
   next one once r has reached it). Returns with dist[] set. */
static void goals(unsigned char r)
{
    unsigned char k, t;

    for (k = 0; k < TEAM_SIZE && !known[k]; ++k) {
    }
    if (k == TEAM_SIZE && reached(r, patrol_i[patrol], patrol_j[patrol])) {
        patrol = (patrol + 1) & (PATROL_POINTS - 1);
        map_ok = 0;
    }
    if (map_ok) {
        return;
    }
    map_ok = 1;
    k = 0;
    do {
        dist[k] = FAR;
    } while (++k);
    q_tail = 0;
    for (k = 0; k < TEAM_SIZE; ++k) {
        if (known[k]) {
            t = MAP_INDEX(known_i[k], known_j[k]);
            dist[t] = 0;
            queue[q_tail++] = t;
        }
    }
    if (q_tail == 0) {
        t = MAP_INDEX(patrol_i[patrol], patrol_j[patrol]);
        dist[t] = 0;
        queue[q_tail++] = t;
    }
    distance_map();
}

static const signed char step_di[4] = { 1, -1, 0,  0 };
static const signed char step_dj[4] = { 0,  0, 1, -1 };

/* Rival r takes one step towards his goals. Returns 1 if he moved. */
static unsigned char ai_step(unsigned char r)
{
    player_t *pl = &players[r];
    unsigned char s, best_s = 4, n, best_d;
    unsigned char old_i = pl->i, old_j = pl->j;

    if (pl->ap < AP_STEP) {
        return 0;
    }
    goals(r);
    best_d = dist[MAP_INDEX(pl->i, pl->j)];
    for (s = 0; s < 4; ++s) {
        n = MAP_INDEX(pl->i + step_di[s], pl->j + step_dj[s]);
        if (dist[n] < best_d && occupant[n] == FIG_NONE && map_data[n] == TILE_FLOOR) {
            best_d = dist[n];
            best_s = s;
        }
    }
    if (best_s == 4 || !player_move(r, step_di[best_s], step_dj[best_s])) {
        return 0;
    }
    sight_rival(r);
    if (view_moved(old_i, old_j)) {
        snd_click();
        hw_wait(AI_PAUSE_MS);
    }
    show_contact();
    return 1;
}

/* Turns needed to face direction d, and which way (+1 / -1). */
static signed char turn_way;
static unsigned char turns_to(unsigned char from, unsigned char d)
{
    unsigned char n = (d - from) & (DIR_COUNT - 1);

    if (n <= DIR_COUNT / 2) {
        turn_way = 1;
        return n;
    }
    turn_way = -1;
    return DIR_COUNT - n;
}

/* Rival r does one thing. Returns 0 when he is done for this turn. */
static unsigned char ai_action(unsigned char r)
{
    player_t *pl = &players[r];
    player_t *q;
    unsigned char k, c, t, best_c = 0, seen = 0, res;
    signed char best_way = 0;

    /* 1. fire */
    if (pl->ap >= AP_FIRE) {
        player_aim(r);
        if (shot_target < TEAM_SIZE && shot_chance >= AI_MIN_CHANCE
            && sight(r, players[shot_target].i, players[shot_target].j)) {
            show_pair(r, shot_target);
            res = player_fire(r);
            if (res == SHOT_HIT) {
                forget(shot_target);
            }
            if (view_shot(res)) {
                hw_wait(AI_PAUSE_MS);
            }
            return 1;
        }
    }

    /* 2. turn towards the best player of yours in sight */
    for (k = 0; k < TEAM_SIZE; ++k) {
        q = &players[k];
        if (q->out) {
            continue;
        }
        c = sight(r, q->i, q->j);
        if (c < AI_MIN_CHANCE) {
            continue;
        }
        seen = 1;
        t = turns_to(pl->dir, dir_of(q->i - pl->i, q->j - pl->j));
        if (t > 0 && pl->ap >= t * AP_TURN + AP_FIRE && c > best_c) {
            best_c = c;
            best_way = turn_way;
        }
    }
    if (best_c) {
        player_turn(r, best_way);
        if (view_moved(pl->i, pl->j)) {
            hw_wait(AI_PAUSE_MS);
        }
        return 1;
    }
    if (seen && pl->ap < AP_FIRE + AP_TURN) {
        return 0;                       /* stay: in sight, no AP to fire */
    }

    /* 3. step towards the goals */
    return ai_step(r);
}

/* The computer team's turn: A, B, C, D, each until he is done. */
void computer_turn(void)
{
    unsigned char r;

    for (r = TEAM_SIZE; r < NUM_PLAYERS; ++r) {
        players[r].ap = players[r].out ? 0 : AP_PER_TURN;
    }
    contact = NOBODY;
    for (r = TEAM_SIZE; r < NUM_PLAYERS; ++r) {
        if (!players[r].out) {
            sight_rival(r);
            show_contact();
        }
    }
    for (r = TEAM_SIZE; r < NUM_PLAYERS; ++r) {
        if (players[r].out) {
            continue;
        }
        if (!team_left(TEAM_YOURS)) {
            break;
        }
        selected = r;
        if (view_selected()) {
            hw_wait(AI_PAUSE_MS);
        }
        while (ai_action(r) && team_left(TEAM_YOURS)) {
        }
    }
}
