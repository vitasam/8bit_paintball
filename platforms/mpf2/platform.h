/* platform.h - what the C game shows differently on each platform
 * (MPF-II). Included by src/game/view.c.
 */
#ifndef PLATFORM_H
#define PLATFORM_H

/* Start screen title: name and version on one row (TITLE_ROWS 1) or
   the version on the row below the name (TITLE_ROWS 2). The title box
   holds 19 characters. */
#define GAME_NAME   "MPF2-PAINTBALL"
#define TITLE_ROWS  1

/* Key help, panel rows 17-23, at most 7 characters each. */
#define HELP_1  "ARROWS"
#define HELP_2  "=MOVE"
#define HELP_3  "SHIFT+"
#define HELP_4  "<>=TURN"
#define HELP_5  "F=FIRE"
#define HELP_6  "SPC=NXT"
#define HELP_7  "RET=END"

#endif
