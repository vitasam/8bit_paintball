/* isolib.h - the isometric map view and the map, callable from C (cc65)
 *
 * Thin wrappers in isolib.s around the platform's iso.s and map.s
 * (MPF-II: platforms/mpf2/). The view
 * shows 39 tiles around the camera tile; see iso.s for the geometry.
 */
#ifndef ISOLIB_H
#define ISOLIB_H

#define MAP_SIZE   16
#define MAP_INDEX(i, j) ((unsigned char)(((j) << 4) | (i)))

/* tile codes in map_data (platforms/mpf2/map.inc, tools/map2inc.py) */
#define TILE_VOID  0
#define TILE_FLOOR 1
#define TILE_WALL  2

/* occupant codes (platforms/mpf2/map.inc): who stands on a tile and which way he
   faces (0-7): FIG_YOURS + facing or FIG_RIVAL + facing; FIG_NONE = nobody */
#define FIG_NONE   0
#define FIG_YOURS  1
#define FIG_RIVAL  9

extern const unsigned char map_data[256];      /* index MAP_INDEX(i, j) */
extern const unsigned char map_start_i[8];     /* players 1-4, then A-D */
extern const unsigned char map_start_j[8];
extern unsigned char occupant[256];            /* kept up to date by C */

/* Camera: the tile shown at the centre of the view, (112, 100). */
void __fastcall__ iso_camera(unsigned char i, unsigned char j);

/* Draw all on-screen tiles and players on the draw page (after hw_clear). */
void iso_scene(void);

/* Redraw rows y0..y1 of the map area (x 0-226) exactly as iso_scene would:
   clears them first. The separator line at x 227 and the panel stay. */
void __fastcall__ iso_band(unsigned char y0, unsigned char y1);

/* Copy rows y0..y1 (whole width) of the shown page into the draw page.
   After hw_flip(), this brings the hidden page up to date when only these
   rows changed: much faster than hw_copy(). */
void __fastcall__ iso_copy_rows(unsigned char y0, unsigned char y1);

/* Where tile (i, j) is: returns 1 if it is on screen, then iso_x/iso_y
   is its floor centre. iso_a = di - dj, iso_b = di + dj relative to the
   camera (always set). */
unsigned char __fastcall__ iso_pos(unsigned char i, unsigned char j);
extern unsigned char iso_x, iso_y;
extern signed char iso_a, iso_b;

#endif
