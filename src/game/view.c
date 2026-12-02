/* view.c - what the player sees: map view, selection marker, panel
 *
 * Double buffering, kept simple: every change is drawn on the hidden
 * page, the page is shown (hw_flip), then the changed rows are copied
 * back into the hidden page (while the player looks): everything after a
 * full redraw (hw_copy, 115 ms), otherwise only the band and the panel
 * value rows (iso_copy_rows). So both pages always hold the same
 * picture, and there is one state to remember: where the selection
 * marker is.
 *
 * A step redraws only the band of rows around the old and new tile
 * (iso_band), not the whole view. When the selected player leaves the
 * inner part of the view, the camera jumps to him and everything is
 * redrawn (view_full).
 *
 * A shot is animated on the page on screen (hw_swap): the
 * paintball and the splat are drawn with XOR and erased again, so both
 * pages are still the same afterwards. Then the hit player's tile is
 * redrawn like a step.
 *
 * The computer team's turn: `selected` is the rival acting.
 * The camera stays where it is (on your team); only tiles in view are
 * redrawn, the marker is over the rival only when he is in view, and
 * panel row 15 shows him (">A AP6"). The view functions return 1 if
 * something changed in the view, so the computer team can pause.
 */
#include <stdlib.h>
#include <string.h>
#include "hwlib.h"
#include "isolib.h"
#include "sound.h"
#include "game.h"
#include "platform.h"             /* name, key help (platforms/<name>/) */

#define PANEL_COL   33          /* text panel: columns 33-39 */
#define SEP_X       227         /* line between map and panel */
#define ROW_TEAM    3           /* "TEAM", then one line per player */
#define ROW_TURN    9           /* "TURN 01" */
#define ROW_TILE    10          /* tile of the marked player "(13,12)" */
#define ROW_RIVAL   11          /* "RIVALS", then "ABCD" (- = out) */
#define ROW_SHOT    13          /* last shot: "HIT" / "MISS" / "WALL", */
                                /* then the hit chance "53%" */
#define ROW_ACT     15          /* the rival acting: ">A AP6"; game over: */
                                /* "YOU" / "WIN" or "LOSE" (rows 15-16) */
#define ROW_HELP    17          /* key help, rows 17-23 */

/* What a step changes: the figure (24 dots above its tile centre to 3
   below) and the marker (34 to 30 above), at the old and the new tile. */
#define BAND_ABOVE  34
#define BAND_BELOW  3

#define TEXT_ROWS   24

/* Shot animation */
#define BALL_DY     12          /* the paint flies at chest height */
#define BALL_STEP   6           /* dots per frame */
#define BALL_MS     8           /* extra wait per frame */
#define MAP_X1      225         /* the ball (3 x 3) stays inside x 0-226 */

static unsigned char mark_on;   /* the marker is on the pages ... */
static unsigned char mark_x, mark_y;    /* ... above this tile centre */
static char line[8];

/* The panel values: what both pages show in each text row, so
   only rows whose text changed are drawn and copied to the other page. */
static char panel_text[TEXT_ROWS][8];
static unsigned char panel_dirty[TEXT_ROWS];    /* drawn, not copied yet */
static unsigned char panel_all;                 /* draw all (after hw_clear) */
static unsigned char shot_word; /* SHOT_* shown in the panel, 0 = none */
static unsigned char shot_shown_chance; /* that shot's chance: shot_chance
                                   itself changes whenever a rival aims */
static unsigned char shown_turn = 1;    /* turn when shot_word was set */

/* Selection marker: a small solid triangle pointing down at the head,
   drawn with XOR (drawing it again erases it). Five rows of 9, 7, 5, 3
   and 1 dots, so no two lines share a dot. */
static void marker_xor(unsigned char x, unsigned char y)
{
    unsigned char k;

    hw_line_xor();
    for (k = 0; k < 5; ++k) {
        hw_line(x - 4 + k, y - 34 + k, x + 4 - k, y - 34 + k);
    }
    hw_line_or();
}

/* Is the selected player in the inner part of the view (one tile in from
   the edge)? Also sets iso_x / iso_y. */
static unsigned char selected_inside(void)
{
    player_t *pl = &players[selected];

    iso_pos(pl->i, pl->j);
    return iso_a >= -2 && iso_a <= 2 && iso_b >= -4 && iso_b <= 4;
}

static void panel_labels(void)
{
    hw_line(SEP_X, 0, SEP_X, 191);
    hw_text(PANEL_COL, 0, "PAINT");
    hw_text(PANEL_COL, 1, "BALL");
    hw_text(PANEL_COL, ROW_TEAM, "TEAM");
    hw_text(PANEL_COL, ROW_TURN, "TURN");
    hw_text(PANEL_COL, ROW_RIVAL, "RIVALS");
    hw_text(PANEL_COL, ROW_HELP, HELP_1);
    hw_text(PANEL_COL, ROW_HELP + 1, HELP_2);
    hw_text(PANEL_COL, ROW_HELP + 2, HELP_3);
    hw_text(PANEL_COL, ROW_HELP + 3, HELP_4);
    hw_text(PANEL_COL, ROW_HELP + 4, HELP_5);
    hw_text(PANEL_COL, ROW_HELP + 5, HELP_6);
    hw_text(PANEL_COL, ROW_HELP + 6, HELP_7);
}

static const char *const shot_words[4] = { "    ", "WALL", "MISS", "HIT " };

/* Text s (at most 7 characters) at (col, row), if the row does not
   show it already. One value per row. */
static void put(unsigned char col, unsigned char row, const char *s)
{
    char *t = panel_text[row];
    unsigned char k = 0;

    if (!panel_all) {
        while (s[k] && s[k] == t[k]) {
            ++k;
        }
        if (s[k] == t[k]) {
            return;                     /* the same */
        }
    }
    for (k = 0; (t[k] = s[k]) != 0; ++k) {
    }
    hw_text(col, row, s);
    panel_dirty[row] = 1;
}

/* Changing panel values; every string has a fixed width, so it
   overwrites the old value completely. */
static void values(void)
{
    unsigned char p;
    player_t *pl;

    for (p = 0; p < NUM_PLAYERS; ++p) {
        if (p >= TEAM_SIZE && p != selected) {
            continue;
        }
        pl = &players[p];
        line[0] = p == selected ? '>' : ' ';    /* ">1 AP8*" / " 1 OUT" */
        line[1] = p < TEAM_SIZE ? '1' + p : 'A' + p - TEAM_SIZE;
        line[2] = ' ';
        if (pl->out) {
            line[3] = 'O';
            line[4] = 'U';
            line[5] = 'T';
        } else {
            line[3] = 'A';
            line[4] = 'P';
            line[5] = '0' + pl->ap;
        }
        /* '*': the computer team knows where he is right now */
        line[6] = p < TEAM_SIZE && !pl->out && known[p]
                  && known_i[p] == pl->i && known_j[p] == pl->j ? '*' : ' ';
        line[7] = 0;
        put(PANEL_COL, p < TEAM_SIZE ? ROW_TEAM + 1 + p : ROW_ACT, line);
    }
    if (selected < TEAM_SIZE) {
        put(PANEL_COL, ROW_ACT, "       ");
    }
    line[0] = '0' + turn / 10 % 10;             /* "07" */
    line[1] = '0' + turn % 10;
    line[2] = 0;
    put(PANEL_COL + 5, ROW_TURN, line);
    if (mark_on) {              /* where the marked player stands (i,j) */
        pl = &players[selected];
        line[0] = '(';
        line[1] = '0' + pl->i / 10;
        line[2] = '0' + pl->i % 10;
        line[3] = ',';
        line[4] = '0' + pl->j / 10;
        line[5] = '0' + pl->j % 10;
        line[6] = ')';
        line[7] = 0;
        put(PANEL_COL, ROW_TILE, line);
    } else {
        put(PANEL_COL, ROW_TILE, "       ");
    }

    for (p = 0; p < TEAM_SIZE; ++p) {           /* "AB-D" */
        line[p] = players[TEAM_SIZE + p].out ? '-' : 'A' + p;
    }
    line[TEAM_SIZE] = 0;
    put(PANEL_COL, ROW_RIVAL + 1, line);
    put(PANEL_COL, ROW_SHOT, shot_words[shot_word]);
    line[0] = line[1] = line[2] = line[3] = ' ';        /* "100%" / " 53%" */
    line[4] = 0;
    if (shot_word >= SHOT_MISS) {
        p = (unsigned)shot_shown_chance * 100 / 15;   /* percent, rounded down */
        if (p >= 100) {
            line[0] = '1';
        }
        if (p >= 10) {
            line[1] = '0' + p / 10 % 10;
        }
        line[2] = '0' + p % 10;
        line[3] = '%';
    }
    put(PANEL_COL, ROW_SHOT + 1, line);
}

/* Show the draw page and bring the other page up to date: everything
   after a full redraw, otherwise the given band (if y1 >= y0) and the
   panel rows that changed. */
static void show(unsigned char full, unsigned char y0, unsigned char y1)
{
    unsigned char r;

    hw_flip();
    if (full) {
        hw_copy();
    } else if (y1 >= y0) {
        iso_copy_rows(y0, y1);
    }
    for (r = 0; r < TEXT_ROWS; ++r) {
        if (panel_dirty[r]) {
            if (!full) {
                iso_copy_rows(r * 8, r * 8 + 7);
            }
            panel_dirty[r] = 0;
        }
    }
}

/* Marker over the selected player if he is in view and the marker fits
   (not for the view's top row, b = -5: it would go above row 0). Your
   selected player is always in the inner view. */
static void marker_to_selected(void)
{
    player_t *pl = &players[selected];

    if (mark_on) {
        marker_xor(mark_x, mark_y);
        mark_on = 0;
    }
    if (!pl->out && iso_pos(pl->i, pl->j) && iso_y >= BAND_ABOVE) {
        mark_x = iso_x;
        mark_y = iso_y;
        marker_xor(mark_x, mark_y);
        mark_on = 1;
    }
}

/* Rows to redraw: band_top..band_bottom (none while band_bottom <
   band_top). band_tile adds a tile's figure and marker rows if the tile
   is in view. */
static unsigned char band_top, band_bottom;

static void band_none(void)
{
    band_top = 191;
    band_bottom = 0;
}

static void band_tile(unsigned char i, unsigned char j)
{
    unsigned char y0, y1;

    if (!iso_pos(i, j)) {
        return;
    }
    y0 = iso_y > BAND_ABOVE ? iso_y - BAND_ABOVE : 0;
    y1 = iso_y < 191 - BAND_BELOW ? iso_y + BAND_BELOW : 191;
    if (band_bottom < band_top) {
        band_top = y0;
        band_bottom = y1;
        return;
    }
    if (y0 < band_top) {
        band_top = y0;
    }
    if (y1 > band_bottom) {
        band_bottom = y1;
    }
}

/* Add the marker's rows (if it is on). */
static void band_marker(void)
{
    if (!mark_on) {
        return;
    }
    if (band_bottom < band_top || mark_y - BAND_ABOVE < band_top) {
        band_top = mark_y - BAND_ABOVE;
    }
    if (band_bottom < band_top || mark_y - 30 > band_bottom) {
        band_bottom = mark_y - 30;
    }
}

/* Camera on the selected player, everything drawn from scratch.
   About 0.5 s plus the page copy. */
void view_full(void)
{
    view_at(players[selected].i, players[selected].j);
}

/* Camera on tile (i, j), everything drawn again (the computer team uses
   it to bring a rival and your player into view). */
void view_at(unsigned char i, unsigned char j)
{
    iso_camera(i, j);
    hw_clear();
    iso_scene();
    panel_labels();
    mark_on = 0;
    marker_to_selected();       /* before values(): the tile row */
    panel_all = 1;
    values();
    panel_all = 0;
    show(1, 0, 0);
}

/* Redraw rows y_top..y_bottom of the map (y_bottom < y_top: none), the
   marker and the panel values, then show them. */
static void redraw_band(unsigned char y_top, unsigned char y_bottom)
{
    if (mark_on) {              /* the band may clear it; this keeps */
        marker_xor(mark_x, mark_y);     /* the rule simple */
        mark_on = 0;
    }
    if (y_bottom >= y_top) {
        iso_band(y_top, y_bottom);
    }
    marker_to_selected();
    values();
    show(0, y_top, y_bottom);
}

/* The selected player made a step from (old_i, old_j), or turned (old
   = his tile). Your player: the camera follows him. A rival: only what
   is in view is redrawn. Returns 1 if a tile in view changed. */
unsigned char view_moved(unsigned char old_i, unsigned char old_j)
{
    player_t *pl = &players[selected];

    if (selected < TEAM_SIZE && !selected_inside()) {
        view_full();
        return 1;
    }
    band_none();
    band_tile(pl->i, pl->j);
    band_tile(old_i, old_j);
    redraw_band(band_top, band_bottom);
    return band_bottom >= band_top;
}

/* Another player was selected (yours, or the rival whose turn begins),
   or a new turn began. Returns 1 if the marker is in view. */
unsigned char view_selected(void)
{
    unsigned char new_turn = turn != shown_turn;

    if (new_turn) {             /* clear the last shot */
        shown_turn = turn;
        shot_word = 0;
    }
    if (selected < TEAM_SIZE && !selected_inside()) {
        view_full();
        return 1;
    }
    band_none();
    band_marker();              /* rows of the old and the new marker */
    marker_to_selected();
    band_marker();
    values();
    show(0, band_top, band_bottom);
    return mark_on;
}

/* --- the shot -------------------------------------------------------- */

/* Screen position of tile (i, j), also off screen (then outside
   0-279 / 0-191): the floor centre, BALL_DY dots up. */
static int tx, ty;
static void tile_xy(unsigned char i, unsigned char j)
{
    iso_pos(i, j);
    tx = 112 + 28 * iso_a;
    ty = 100 + 14 * iso_b - BALL_DY;
}

/* XOR shapes, only where they fit into the map area. */
static void ball_xor(int x, int y)
{
    if (x < 1 || x > MAP_X1 || y < 1 || y > 190) {
        return;
    }
    hw_line(x - 1, y - 1, x + 1, y - 1);
    hw_line(x - 1, y, x + 1, y);
    hw_line(x - 1, y + 1, x + 1, y + 1);
}

/* Splat: a 3 x 3 blob and 8 short spokes; no two lines share a dot. */
static const signed char splat_x0[8] = { 3, 2, 0, -2, -3, -2,  0,  2 };
static const signed char splat_y0[8] = { 0, 2, 3,  2,  0, -2, -3, -2 };
static const signed char splat_x1[8] = { 6, 4, 0, -4, -6, -4,  0,  4 };
static const signed char splat_y1[8] = { 0, 4, 5,  4,  0, -4, -5, -4 };

static void splat_xor(int x, int y)
{
    unsigned char k;

    if (x < 6 || x > 226 - 6 || y < 5 || y > 191 - 5) {
        return;
    }
    ball_xor(x, y);
    for (k = 0; k < 8; ++k) {
        hw_line(x + splat_x0[k], y + splat_y0[k], x + splat_x1[k], y + splat_y1[k]);
    }
}

/* The paintball flies from (x0, y0) to (x1, y1), BALL_STEP dots per
   frame, starting two frames away from the shooter. Positions in 1/16
   dot. A ball from out of view (a rival's shot) is drawn from where it
   enters the map area; it stops when it leaves it (on a straight line
   it cannot come back). Returns 1 if the ball was seen. */
static unsigned char flight(int x0, int y0, int x1, int y1)
{
    int dx = x1 - x0, dy = y1 - y0;
    int n, x, y, sx, sy, px = 0, py = 0;
    unsigned char k, on = 0;

    n = (dx < 0 ? -dx : dx) > (dy < 0 ? -dy : dy) ? dx : dy;
    n = (n < 0 ? -n : n) / BALL_STEP;
    if (n < 3) {
        return 0;               /* too short to see */
    }
    sx = (dx << 4) / n;
    sy = (dy << 4) / n;
    x = (x0 << 4) + 2 * sx;
    y = (y0 << 4) + 2 * sy;
    for (k = 2; k <= n; ++k) {
        if ((x >> 4) < 1 || (x >> 4) > MAP_X1 || (y >> 4) < 1 || (y >> 4) > 190) {
            if (on) {
                break;          /* left the view */
            }
            x += sx;            /* not in view yet */
            y += sy;
            continue;
        }
        ball_xor(x >> 4, y >> 4);       /* new ball first, then erase */
        if (on) {                       /* the old one: never invisible */
            ball_xor(px, py);
        }
        px = x >> 4;
        py = y >> 4;
        on = 1;
        hw_wait(BALL_MS);
        x += sx;
        y += sy;
    }
    if (on) {
        ball_xor(px, py);
    }
    return on;
}

/* The selected player has fired (result from player_fire). Shot sound,
   paintball, splat and hiss, then the panel and the hit player's tile.
   Returns 1 if anything of it was in view. */
unsigned char view_shot(unsigned char result)
{
    player_t *pl = &players[selected];
    int x0, y0, x1, y1;
    unsigned char seen;

    shot_word = result;
    shot_shown_chance = shot_chance;
    tile_xy(pl->i, pl->j);
    x0 = tx;
    y0 = ty;
    if (result == SHOT_WALL) {          /* halfway into the blocking tile */
        tile_xy(shot_last_i, shot_last_j);
        x1 = tx;
        y1 = ty;
        tile_xy(shot_end_i, shot_end_j);
        x1 = (x1 + tx) / 2;
        y1 = (y1 + ty) / 2;
    } else {
        tile_xy(players[shot_target].i, players[shot_target].j);
        x1 = tx;
        y1 = ty;
    }

    snd_shot();
    hw_swap();                  /* draw on the page on screen */
    hw_line_xor();
    seen = flight(x0, y0, x1, y1);
    if (x1 >= 6 && x1 <= 226 - 6 && y1 >= 5 && y1 <= 191 - 5) {
        seen = 1;               /* splat in view (as splat_xor) */
    }
    if (result != SHOT_MISS) {
        splat_xor(x1, y1);
        if (result == SHOT_HIT) {
            snd_hit();
        } else {
            hw_wait(250);
        }
        splat_xor(x1, y1);
    }
    hw_line_or();
    hw_swap();

    band_none();
    if (result == SHOT_HIT) {   /* the figure goes */
        band_tile(players[shot_target].i, players[shot_target].j);
    }
    redraw_band(band_top, band_bottom);
    return seen;
}

/* The match is over: "YOU" / "WIN" or "LOSE" in panel rows 15-16, no
   marker, for 2 s before the results screen. */
void view_game_over(unsigned char won)
{
    if (mark_on) {
        marker_xor(mark_x, mark_y);
        mark_on = 0;
    }
    values();
    put(PANEL_COL, ROW_ACT, "YOU    ");
    put(PANEL_COL, ROW_ACT + 1, won ? "WIN" : "LOSE");
    show(1, 0, 0);
}

/* A new match: no marker, no last shot in the panel. */
void view_reset(void)
{
    mark_on = 0;
    shot_word = 0;
    shown_turn = turn;
}

/* Start screen: the picture on the left (title.s); on the right the title,
   the difficulty level with what it means, the keys. */
static const char * const level_name[LEVELS] = {
    "1 EASY  ", "2 NORMAL", "3 HARD  ", "4 EXPERT"   /* same width */
};
static char level_line[16];
static const char * const level_text[LEVELS][2] = {
    { "ONLY AS FAR AS", "YOUR SCREEN SHOWS" },
    { "UP TO 5 TILES AWAY", "" },              /* "" = no 2nd line */
    { "UP TO 7 TILES AWAY", "" },
    { "UP TO 12 TILES AWAY", "" }
};

#define RIGHT_COL   19          /* text columns 19-39, right of the picture */

static void centre(unsigned char row, const char *s)
{
    hw_text(RIGHT_COL + (40 - RIGHT_COL - strlen(s)) / 2, row, s);
}

void view_start(void)
{
    char *t = level_line;

    hw_clear();
    title_draw();
    hw_line(135, 6, 278, 6);                    /* frame round the title */
    hw_line(135, 49, 278, 49);
    hw_line(135, 6, 135, 49);
    hw_line(278, 6, 278, 49);
#if TITLE_ROWS == 1
    centre(2, GAME_NAME " " GAME_VERSION);
#else
    centre(2, GAME_NAME);
    centre(3, GAME_VERSION);
#endif
    centre(4, "4 AGAINST 4");
    centre(9, "DIFFICULTY");
    *t++ = level > 0 ? '<' : ' ';               /* "< 2 NORMAL >" */
    *t++ = ' ';
    strcpy(t, level_name[level]);
    t += strlen(t);
    *t++ = ' ';
    *t++ = level < LEVELS - 1 ? '>' : ' ';
    *t = 0;
    centre(11, level_line);
    centre(14, "THE RIVALS SEE YOU");
    centre(15, level_text[level][0]);
    t = (char *)level_text[level][1];
    if (*t) {
        centre(16, t);
    }
    centre(*t ? 17 : 16, "IN A CLEAR LINE");
    centre(21, "<- -> OR 1-4: LEVEL");
    centre(22, "RETURN: START");
    hw_flip();
    hw_copy();
}

/* Results screen: the picture on the left; on the
   right the result and the level, the match statistics, the score and
   "START AGAIN?". Score: 100 per rival you hit, 100 per player of yours
   still in, -100 per player of yours you hit; a win adds 300 and 20 per
   turn under 20; all times the level (1 EASY .. 4 EXPERT); not below 0. */
static char num[8];

static void stat_line(unsigned char row, const char *label, const char *value)
{
    hw_text(RIGHT_COL + 1, row, label);
    hw_text(39 - strlen(value), row, value);
}

static void stat_num(unsigned char row, const char *label, unsigned int value)
{
    stat_line(row, label, utoa(value, num, 10));
}

void view_results(unsigned char won)
{
    unsigned char left = team_left(TEAM_YOURS);
    unsigned int score, q;
    char *t;

    hw_clear();
    title_draw();
    hw_line(135, 6, 278, 6);                    /* frame round the result */
    hw_line(135, 49, 278, 49);
    hw_line(135, 6, 135, 49);
    hw_line(278, 6, 278, 49);
    centre(2, won ? "YOU WIN!" : "YOU LOSE");
    t = level_line;                             /* "LEVEL 2 NORMAL" */
    strcpy(t, "LEVEL ");
    strcat(t, level_name[level]);
    centre(4, t);

    stat_num(7, "TURNS", turn);
    stat_num(8, "YOUR TEAM LEFT", left);
    stat_num(9, "RIVALS LEFT", team_left(TEAM_RIVAL));
    stat_num(11, "SHOTS", st_shots);
    stat_num(12, "HITS", st_hits);
    if (st_hits) {                              /* "5.7" */
        q = st_shots * 10 / st_hits;
        utoa(q / 10, num, 10);
        t = num + strlen(num);
        *t++ = '.';
        *t++ = '0' + q % 10;
        *t = 0;
        stat_line(13, "SHOTS PER HIT", num);
    } else {
        stat_line(13, "SHOTS PER HIT", "-");
    }
    stat_num(14, "OWN TEAM HIT", st_own_hits);
    stat_num(15, "STEPS", st_steps);

    score = 100 * (st_hits + left);
    if (won) {
        score += 300;
        if (turn < 20) {
            score += (20 - turn) * 20;
        }
    }
    score = score > 100 * st_own_hits ? score - 100 * st_own_hits : 0;
    score *= level + 1;
    stat_num(17, "SCORE", score);

    centre(20, "START AGAIN?");
    centre(22, "Y = YES   N = NO");
    hw_flip();
    hw_copy();
}

/* N on the results screen: the game stops here. */
void view_bye(void)
{
    centre(20, "THANKS FOR PLAYING");
    centre(22, "  RESET TO LEAVE  ");
    hw_flip();
    hw_copy();
}
