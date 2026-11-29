/* main.c - 8-bit Paintball: start screen, match loop, results
 *
 * Start screen: LEFT / RIGHT or 1-4 choose how far the computer team
 * sees (1 EASY: as far as your screen shows, the default; 2: 5 tiles;
 * 3: 7 tiles; 4: 12 tiles), RETURN starts the match.
 *
 * Keys in the match:
 *   arrows        move the selected player one tile (1 AP); he then
 *                 faces that way
 *                   RIGHT i+1 (down-right)   LEFT i-1 (up-left)
 *                   DOWN  j+1 (down-left)    UP   j-1 (up-right)
 *   SHIFT+RIGHT   turn 45 degrees clockwise (1 AP)
 *   SHIFT+LEFT    turn 45 degrees anticlockwise (1 AP)
 *   F             fire paint (2 AP)
 *   SPACE         select your next player who is still in (1, 2, 3, 4, 1, ...)
 *   RETURN        end the turn: the computer team (A-D) takes its turn,
 *                 then your players get 8 AP again
 * SHIFT+UP / SHIFT+DOWN do nothing. Press RESET to leave.
 * When one team is all out, the panel shows YOU WIN / YOU LOSE for 2 s,
 * then the results screen: statistics, score and START AGAIN?
 * Y or RETURN: back to the start screen, a new match; N: the game stops
 * (RESET to leave).
 *
 * MPF-II: load with BASIC LOADT + CALL 16384, or Monitor 4000.<end>R +
 * 4000G (see platforms/mpf2/README.md).
 */
#include "hwlib.h"
#include "sound.h"
#include "game.h"

static void step(signed char di, signed char dj)
{
    unsigned char old_i = players[selected].i;
    unsigned char old_j = players[selected].j;

    if (player_move(selected, di, dj)) {
        ++st_steps;
        sight_player(selected);         /* did a rival see him? */
        view_moved(old_i, old_j);
        snd_click();
    }
}

static void turn_by(signed char by)
{
    player_t *pl = &players[selected];

    if (player_turn(selected, by)) {
        view_moved(pl->i, pl->j);       /* redraw his tile: new figure */
    }
}

static void fire(void)
{
    unsigned char result = player_fire(selected);

    if (result != SHOT_NONE) {
        ++st_shots;
        if (result == SHOT_HIT) {
            if (shot_target >= TEAM_SIZE) {
                ++st_hits;
            } else {
                ++st_own_hits;          /* friendly fire */
            }
        }
        sight_player(selected);         /* the shooter may be seen */
        view_shot(result);
    }
}

/* Start screen: LEFT / RIGHT (or 1-4) choose the level, RETURN starts. */
static void choose_level(void)
{
    unsigned char key;

    view_start();
    for (;;) {
        key = hw_key();
        if (key == KEY_RETURN) {
            return;
        }
        if (key == KEY_LEFT && level > 0) {
            --level;
        } else if (key == KEY_RIGHT && level < LEVELS - 1) {
            ++level;
        } else if (key >= '1' && key < '1' + LEVELS) {
            level = key - '1';
        } else {
            continue;
        }
        view_start();
    }
}

/* One match, from the start tiles to one team all out. Returns 1 if
   you won. */
static unsigned char play(void)
{
    unsigned char key, shift;

    players_init();
    ai_init();
    view_reset();
    view_full();

    for (;;) {
        key = hw_key();
        shift = hw_shift();
        switch (key) {
        case KEY_RIGHT:
            if (shift) {
                turn_by(1);
            } else {
                step(1, 0);
            }
            break;
        case KEY_LEFT:
            if (shift) {
                turn_by(-1);
            } else {
                step(-1, 0);
            }
            break;
        case KEY_DOWN:
            if (!shift) {
                step(0, 1);
            }
            break;
        case KEY_UP:
            if (!shift) {
                step(0, -1);
            }
            break;
        case 'F':
            fire();
            if (!team_left(TEAM_RIVAL)) {
                return 1;
            }
            break;
        case ' ':
            select_next();
            view_selected();
            break;
        case KEY_RETURN:
            computer_turn();
            if (!team_left(TEAM_YOURS)) {
                return 0;
            }
            turn_end();
            view_selected();
            break;
        }
    }
}

/* Start screen, match, "YOU WIN" / "YOU LOSE" on the field for 2 s, the
   results screen; Y (or RETURN) starts again, N stops. */
int main(void)
{
    unsigned char won, key, k;

    hw_init();
    for (;;) {
        choose_level();
        won = play();
        view_game_over(won);
        for (k = 0; k < 8; ++k) {
            hw_wait(250);
        }
        view_results(won);
        do {
            key = hw_key();
        } while (key != 'Y' && key != 'N' && key != KEY_RETURN);
        if (key == 'N') {
            view_bye();
            for (;;) {
                hw_key();
            }
        }
    }
    return 0;
}
