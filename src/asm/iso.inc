; iso.inc - isometric map view (see iso.s)

VIEW_CX    = 112        ; screen position of the camera tile's centre
VIEW_CY    = 100
TILE_HW    = 28         ; tile half-width / half-height in dots
TILE_HH    = 14

; The view shows tiles with -3 <= a <= 3 and -5 <= b <= 5, where
; a = di - dj and b = di + dj relative to the camera tile. That is 39
; tiles. iso.s checks at build time that they fit on screen with the
; wall height from the Makefile (WALL_H <= 14 for b = -5).
VIEW_A_MAX = 3
VIEW_B_MIN = -5
VIEW_B_MAX = 5

.ifndef ISO_IMPL                ; iso.s itself defines these
        .import iso_draw_scene, iso_draw_band, iso_copy_rows, iso_blit, iso_rel
        .import cam_i, cam_j, rel_a, rel_b
        .import tile_floor, tile_wall, fig_lo, fig_hi
        .importzp WALL_H         ; byte constant from tiles.inc
.endif
