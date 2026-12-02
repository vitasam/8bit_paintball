; map.s - the mission map
;
; 16 x 16 tiles, one byte each, index = j * 16 + i. The map is drawn as
; text in data/map1.txt and converted to build/mpf2/map1.inc by
; tools/map2inc.py (run by the Makefile). map1.inc also holds the start
; tiles of the 8 players (map_start_i / map_start_j: 1-4, then A-D).

        .export map_data, map_get, occupant
        .export map_start_i, map_start_j
        .export _map_data, _map_start_i, _map_start_j, _occupant   ; for C

_map_data    = map_data         ; C names (cc65 adds a leading _)
_map_start_i = map_start_i
_map_start_j = map_start_j
_occupant    = occupant

        .segment "CODE"

; map_get - tile code at (i, j)
;   in:  X = i, Y = j (any values; outside 0-15 counts as void)
;   out: A = tile code (TILE_VOID / TILE_FLOOR / TILE_WALL), Z set if void
;   keeps X and Y
map_get:
        cpx #16
        bcs @void
        cpy #16
        bcs @void
        stx map_i
        sty map_j
        tya
        asl
        asl
        asl
        asl
        ora map_i
        tay
        lda map_data,y
        ldy map_j
        cmp #0                  ; flags from the tile code again
        rts
@void:  lda #0
        rts

        .segment "RODATA"

        .include "map1.inc"

        .segment "BSS"

map_i:    .res 1
map_j:    .res 1

; Who stands on each tile and which way he faces (FIG_NONE, or
; FIG_YOURS / FIG_RIVAL + facing, see map.inc), index = j * 16 + i. Kept up to date by the C game logic;
; read by iso_draw_scene. Zeroed at start by crt0.
occupant: .res 256
