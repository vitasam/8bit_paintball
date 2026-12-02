; isolib.s - C interface (cc65) to the isometric view (iso.s) and the map
;
; Prototypes and comments: isolib.h. Calling convention: see hwlib.s.
; map_data, map_start_i/j and occupant are exported to C by map.s.

        .include "zp.inc"
        .include "map.inc"
        .include "iso.inc"

        .import popa

        .export _iso_camera, _iso_scene, _iso_band, _iso_copy_rows, _iso_pos
        .export _iso_x, _iso_y, _iso_a, _iso_b

_iso_a = rel_a                  ; set by iso_rel
_iso_b = rel_b

        .segment "CODE"

; void iso_camera(unsigned char i, unsigned char j)
_iso_camera:
        sta cam_j
        jsr popa
        sta cam_i
        rts

; void iso_scene(void)
_iso_scene = iso_draw_scene

; void iso_band(unsigned char y0, unsigned char y1)
_iso_band:
        sta arg                 ; y1
        jsr popa                ; y0
        ldx arg
        jmp iso_draw_band

; void iso_copy_rows(unsigned char y0, unsigned char y1)
_iso_copy_rows:
        sta arg                 ; y1
        jsr popa                ; y0
        ldx arg
        jmp iso_copy_rows

; unsigned char iso_pos(unsigned char i, unsigned char j)
_iso_pos:
        sta arg                 ; j
        jsr popa                ; i
        tax
        ldy arg
        jsr iso_rel
        bcc @off
        sta _iso_x
        sty _iso_y
        lda #1
        ldx #0
        rts
@off:   lda #0
        tax
        rts

        .segment "BSS"

arg:      .res 1
_iso_x:   .res 1
_iso_y:   .res 1
