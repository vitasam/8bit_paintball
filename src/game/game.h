/* game.h - 8-bit Paintball: game state and rules (portable C, cc65)
 *
 * Two teams of 4 on a 16 x 16 field. Players spend action points to
 * step, turn (8 facing directions) and fire paint; a hit player is out.
 * The computer team takes its turn after yours, with the same rules,
 * and knows only what it has seen. See docs/design.md.
 */
#ifndef GAME_H
#define GAME_H

#define TEAM_SIZE    4
#define NUM_PLAYERS  8          /* 0-3 your team (1-4), 4-7 computer team (A-D) */
#define AP_PER_TURN  8          /* action points per player per turn */
#define AP_STEP      1          /* one step along a tile axis; a diagonal is 2 steps */
#define AP_TURN      1          /* turning 45 degrees */
#define AP_FIRE      2          /* one shot */
#define FIRE_RANGE   16         /* hit chance 0 from this distance (tiles) */

#define TEAM_YOURS   0
#define TEAM_RIVAL   1

/* Facing: 8 directions on the map grid, turning clockwise on screen in
   45-degree steps. dir_di / dir_dj give the tile step of each one:
     0 right (+1,-1)  1 down-right (+1,0)  2 down (+1,+1)  3 down-left (0,+1)
     4 left (-1,+1)   5 up-left (-1,0)     6 up (-1,-1)    7 up-right (0,-1) */
#define DIR_COUNT    8
extern const signed char dir_di[DIR_COUNT];
extern const signed char dir_dj[DIR_COUNT];

typedef struct {
    unsigned char i, j;         /* tile */
    unsigned char ap;           /* action points left this turn */
    unsigned char team;         /* TEAM_YOURS / TEAM_RIVAL */
    unsigned char dir;          /* facing, 0-7 */
    unsigned char out;          /* 1 = hit, off the field */
} player_t;

extern player_t players[NUM_PLAYERS];
extern unsigned char selected;  /* the player acting now: yours 0-3, or */
                                /* the rival 4-7 during the computer turn */
extern unsigned char turn;      /* 1, 2, ... */

/* Result of the last shot (fire.c) */
#define SHOT_NONE    0          /* could not fire (AP or out): nothing happened */
#define SHOT_WALL    1          /* nobody in the sector: paint hits a pillar/wall */
#define SHOT_MISS    2
#define SHOT_HIT     3
#define NOBODY       0xFF
extern unsigned char shot_target;       /* player aimed at, or NOBODY */
extern unsigned char shot_chance;       /* hit chance in 15ths (0-15) */
extern unsigned char shot_end_i, shot_end_j;    /* SHOT_WALL: the blocking tile */
extern unsigned char shot_last_i, shot_last_j;  /* SHOT_WALL: last free tile */
extern unsigned dice;                   /* random number generator state */

/* What the computer team knows (ai.c): for each of your players, 1 if
   it has seen him, and where he was when it last saw him. */
extern unsigned char known[TEAM_SIZE];
extern unsigned char known_i[TEAM_SIZE], known_j[TEAM_SIZE];

/* Version shown on the start screen. */
#define GAME_VERSION  "V1.0"

/* Difficulty, chosen on the start screen: how far the computer team
   sees. 0 = EASY, the default: only as far as your screen shows (the
   rival would be in view with the camera on your player); 1-3: up to
   5, 7, 12 tiles. Always a clear line, in any facing. */
#define LEVELS        4
#define LEVEL_SCREEN  0
extern unsigned char level;     /* in ai.c; 0 after start (BSS) */

/* Computer team (ai.c) */
#define AI_MIN_CHANCE 5         /* fires only with at least 5/15 */
#define AI_PAUSE_MS   150       /* pause after an action you can see */
#define AI_JUMP_MS    250       /* and after the camera jumped (twice) */

/* Match statistics for the results screen (players.c): your
   team's shots, hits on rivals, hits on your own team, steps. */
extern unsigned int st_shots, st_steps;
extern unsigned char st_hits, st_own_hits;

/* players.c */
void players_init(void);
unsigned char dir_of(signed char di, signed char dj);
void place(unsigned char p);
unsigned char player_move(unsigned char p, signed char di, signed char dj);
unsigned char player_turn(unsigned char p, signed char by);
void select_next(void);
void turn_end(void);
unsigned char team_left(unsigned char team);

/* fire.c */
unsigned char sight(unsigned char p, unsigned char i, unsigned char j);
void player_aim(unsigned char p);
unsigned char player_fire(unsigned char p);

/* ai.c */
void ai_init(void);
void sight_player(unsigned char k);
void computer_turn(void);

/* title.s: the start screen picture onto the draw page (left 18 bytes) */
void __fastcall__ title_draw(void);

/* view.c (the ones returning unsigned char: 1 if you could see it) */
void view_start(void);
void view_full(void);
void view_at(unsigned char i, unsigned char j);
unsigned char view_moved(unsigned char old_i, unsigned char old_j);
unsigned char view_selected(void);
unsigned char view_shot(unsigned char result);
void view_game_over(unsigned char won);
void view_reset(void);
void view_results(unsigned char won);
void view_bye(void);

#endif
