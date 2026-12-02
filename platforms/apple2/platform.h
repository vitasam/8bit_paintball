/* platform.h - what the C game shows differently on each platform
 * (Apple II). Included by src/game/view.c.
 */
#ifndef PLATFORM_H
#define PLATFORM_H

/* Start screen title: the title box holds 19 characters, so the
   version goes on the row below the name (TITLE_ROWS 2). */
#define GAME_NAME   "APPLE2-PAINTBALL"
#define TITLE_ROWS  2

/* Key help, panel rows 17-23, at most 7 characters each. The keyboard
   driver (keyboard.s) maps I J K L to the arrows and , . to turning. */
#define HELP_1  "IJKL OR"
#define HELP_2  "ARROWS"
#define HELP_3  "=MOVE"
#define HELP_4  ",.=TURN"
#define HELP_5  "F=FIRE"
#define HELP_6  "SPC=NXT"
#define HELP_7  "RET=END"

#endif
