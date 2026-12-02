; map.inc - map size and tile codes
;
; The codes must match tools/map2inc.py.

MAP_SIZE   = 16         ; tiles per side; index = j * 16 + i

TILE_VOID  = 0          ; nothing drawn, not walkable
TILE_FLOOR = 1
TILE_WALL  = 2          ; a whole tile, drawn as a block

; occupant codes (who stands on a tile); must match src/include/isolib.h.
; The code also says which way the player faces:
; FIG_YOURS + d (your team) or FIG_RIVAL + d (computer team), facing
; d = 0-7. The code - 1 indexes fig_lo / fig_hi (tools/gen_tiles.py).
FIG_NONE   = 0
FIG_YOURS  = 1          ; 1-8
FIG_RIVAL  = 9          ; 9-16

.ifndef MAP_IMPL
        .import map_data, map_get, occupant
.endif
