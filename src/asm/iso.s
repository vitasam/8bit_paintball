; iso.s - isometric map view
;
; The view is a fixed set of 39 tiles around the camera tile (cam_i, cam_j).
; For a tile at (di, dj) from the camera, let a = di - dj, b = di + dj.
; Its floor centre is at
;     x = 112 + 28 * a      y = 100 + 14 * b
; The view keeps the tiles that fit on screen whole, walls included:
; -3 <= a <= 3 and -5 <= b <= 5 (see iso.inc). Nothing ever needs clipping;
; the map fills x 0-224 and leaves columns 33-39 for a text panel.
;
; 28 = 4 * 7, so every tile centre is on a byte boundary (bit 0 of byte
; column 16 + 4a). Tiles are therefore drawn as pre-rendered images
; (tools/gen_tiles.py) copied straight into screen bytes, with an AND mask
; and an OR pattern per byte. Drawn back to front (b ascending), a wall
; clears and hides what lies behind it.
;
; Map tile (i, j) for an on-screen tile: i = cam_i + di, j = cam_j + dj,
; with di = (a + b) / 2, dj = (b - a) / 2. Off-map and void tiles stay black.
;
; Players: occupant[j * 16 + i] says who stands on a tile and
; which way he faces (map.inc: 0 = nobody, else the image number + 1;
; fig_lo / fig_hi from tools/gen_tiles.py, 16 images). A
; player is drawn right after his tile, so tiles in front of him (drawn
; later) hide him correctly.
;
; Partial redraw: iso_draw_band redraws a band of rows of the
; map area. All drawing is clipped to clip_y0 <= row < clip_end, and
; tiles whose images miss the band are skipped. The band ends up exactly
; as iso_draw_scene would draw it.

ISO_IMPL = 1
        .include "hw.inc"               ; PAGE_HI, PAGE_EOR (platform)
        .include "zp.inc"
        .include "map.inc"
        .include "iso.inc"

        .import row_lo, row_hi
        .export iso_draw_scene, iso_draw_band, iso_copy_rows, iso_blit, iso_rel
        .export cam_i, cam_j, rel_a, rel_b
        .export tile_floor, tile_wall, fig_lo, fig_hi, WALL_H

        .segment "CODE"

; iso_draw_scene - draw every on-screen map tile and player onto the
;   draw page. Does not clear the page first (call hires_clear).
;   uses A, X, Y, img, bl_n
iso_draw_scene:
        lda #0                  ; no clipping
        sta clip_y0
        lda #192
        sta clip_end
        jmp draw_tiles

; iso_draw_band - redraw rows y0..y1 of the map area (x 0-226; the
;   separator line at x 227 and the panel stay): clear them, then draw
;   every tile and player that reaches into them, clipped to the band.
;   in:  A = y0, X = y1 (0 <= y0 <= y1 <= 191)
;   uses A, X, Y, ptr, img, bl_n
iso_draw_band:
        sta clip_y0
        inx
        stx clip_end
        jsr clear_band
        ; fall through to draw_tiles

; draw_tiles - the tile loop of iso_draw_scene and iso_draw_band
draw_tiles:
        ldx #0
@tile:  stx vis_k
        lda vis_y,x             ; skip tiles whose images miss the clip
        clc                     ; rows: images reach from y-30 to y+15
        adc #15                 ; (y >= 30, so no wrap)
        cmp clip_y0
        bcc @skip
        lda vis_y,x
        sec
        sbc #30
        cmp clip_end
        bcs @skip
        lda cam_i               ; i = cam_i + di, skip if outside 0-15
        clc                     ; (a negative result wraps to $F0+)
        adc vis_di,x
        cmp #MAP_SIZE
        bcs @skip
        sta sc_i
        lda cam_j               ; j = cam_j + dj
        clc
        adc vis_dj,x
        cmp #MAP_SIZE
        bcs @skip
        asl                     ; index = j * 16 + i
        asl
        asl
        asl
        ora sc_i
        tay
        sty sc_idx
        lda map_data,y
        beq @skip               ; void
        cmp #TILE_WALL
        beq @wall
        lda #<tile_floor
        ldy #>tile_floor
        bne @set                ; always (image is above $00FF)
@wall:  lda #<tile_wall
        ldy #>tile_wall
@set:   sta img
        sty img+1
        lda vis_col,x
        ldy vis_y,x
        jsr iso_blit
        ldy sc_idx              ; a player on this tile?
        lda occupant,y
        beq @skip
        tay                     ; occupant code 1-16 -> image
        lda fig_lo-1,y
        sta img
        lda fig_hi-1,y
        sta img+1
        ldx vis_k
        lda vis_col,x
        ldy vis_y,x
        jsr iso_blit
@skip:  ldx vis_k
        inx
        cpx #VIS_N
        beq @done
        jmp @tile               ; (too far for a branch)
@done:  rts

; iso_copy_rows - copy rows y0..y1 (all 40 bytes) of the shown page into
;   the draw page. After a small change, cheaper than page_copy: about
;   600 cycles per row.
;   in:  A = y0, X = y1 (0 <= y0 <= y1 <= 191)
;   uses A, X, Y, ptr, gptr
iso_copy_rows:
        stx cp_last
        tax
@row:   lda row_lo,x
        sta ptr
        sta gptr
        lda row_hi,x
        PAGE_HI                 ; draw page
        sta ptr+1               ; ptr = draw page
        eor #PAGE_EOR           ; the other page
        sta gptr+1              ; gptr = shown page
        ldy #39
@byte:  lda (gptr),y
        sta (ptr),y
        dey
        bpl @byte
        cpx cp_last
        beq @done
        inx
        bne @row                ; always
@done:  rts

; clear_band - clear rows clip_y0..clip_end-1 of the map area on the draw
;   page: bytes 0-31 and bits 0-2 of byte 32 (x 224-226). Bit 3 of byte 32
;   is the separator line at x 227; it stays. About 350 cycles per row.
;   uses A, X, Y, ptr
clear_band:
        ldx clip_y0
@row:   lda row_lo,x
        sta ptr
        lda row_hi,x
        PAGE_HI
        sta ptr+1
        ldy #32
        lda (ptr),y
        and #%11111000
        sta (ptr),y
        lda #0
        dey
@byte:  sta (ptr),y
        dey
        bpl @byte
        inx
        cpx clip_end
        bne @row
        rts

; iso_blit - draw one image: screen = (screen AND mask) OR pattern
;   in:  A = byte column of the tile centre, Y = row of the tile centre,
;        img = image (format in tools/gen_tiles.py)
;   Only rows clip_y0 <= row < clip_end are drawn (the others are
;   skipped). The image must fit on screen horizontally.
;   uses A, X, Y, img (advanced past the image), bl_n
;   about 31 cycles per byte + 70 per row; a skipped row about 40
iso_blit:
        sta bl_col
        tya
        ldy #0
        clc
        adc (img),y             ; first row = centre + top_dy
        sta bl_row
        iny
        lda (img),y
        sta bl_rows
        iny
@row:   ldx bl_row
        cpx clip_y0
        bcc @skiprow
        cpx clip_end
        bcs @skiprow
        lda (img),y             ; first byte column of this row
        iny
        clc
        adc bl_col
        clc
        adc row_lo,x            ; never carries: a row stays in one 256-byte page
        sta @ld+1
        sta @st+1
        lda row_hi,x
        PAGE_HI
        sta @ld+2
        sta @st+2
        lda (img),y             ; byte count
        iny
        sta bl_n
        tax                     ; (sets Z: sta does not, and iny above
        beq @next               ;  set it from Y; fixed 2026-11-27)
        ldx #0
@ld:    lda $FFFF,x             ; address patched above
        and (img),y
        iny
        ora (img),y
        iny
@st:    sta $FFFF,x             ; address patched above
        inx
        cpx bl_n
        bne @ld
        beq @next               ; always
@skiprow:                       ; outside the clip rows: step over the row
        iny                     ; column
        lda (img),y             ; byte count
        iny
        asl                     ; 2 bytes per screen byte
        sta bl_n
        tya
        clc
        adc bl_n
        tay
@next:  tya                     ; img += Y, so Y never overflows
        clc
        adc img
        sta img
        bcc @nc
        inc img+1
@nc:    ldy #0
        inc bl_row
        dec bl_rows
        bne @row
        rts

; iso_rel - where map tile (i, j) is relative to the camera
;   in:  X = i, Y = j
;   out: rel_a, rel_b (signed); C = 1 if the tile is on screen, then
;        A = x and Y = y of its floor centre
;   uses A, X, Y
iso_rel:
        txa
        sec
        sbc cam_i
        sta rel_di
        tya
        sec
        sbc cam_j
        sta rel_dj
        lda rel_di              ; a = di - dj
        sec
        sbc rel_dj
        sta rel_a
        lda rel_di              ; b = di + dj
        clc
        adc rel_dj
        sta rel_b

        lda rel_a               ; on screen: -3 <= a <= 3, -5 <= b <= 5
        clc
        adc #VIEW_A_MAX
        cmp #NA
        bcs @off
        tax
        lda rel_b
        sec
        sbc #<VIEW_B_MIN        ; b + 5
        cmp #NB
        bcs @off
        tay
        lda view_y,y
        tay
        lda view_x,x
        sec
        rts
@off:   clc
        rts

        .segment "RODATA"

        .include "tiles.inc"

; The tiles must fit on screen: the top of a wall in the top row, the
; bottom of the floor in the bottom row, and the right corner of the
; rightmost tile left of the panel.
        .assert VIEW_CY + TILE_HH * VIEW_B_MIN - TILE_HH - WALL_H >= 0, error, "view: walls in the top row go off screen (lower WALL_H or raise VIEW_B_MIN)"
        .assert VIEW_CY + TILE_HH * VIEW_B_MAX + TILE_HH <= 191, error, "view: bottom row goes off screen"
        .assert VIEW_CX + TILE_HW * VIEW_A_MAX + TILE_HW <= 230, error, "view: map runs into the panel"

; The on-screen tiles, back to front (b ascending, then a ascending).
; Loop counters: aa = a + VIEW_A_MAX, bb = b - VIEW_B_MIN. A tile exists
; where a and b have the same parity.
NA = 2 * VIEW_A_MAX + 1
NB = VIEW_B_MAX - VIEW_B_MIN + 1
.macro vis_table expr
        .repeat NB, bb
        .repeat NA, aa
        .if ((aa + bb - VIEW_A_MAX + VIEW_B_MIN + 32) .mod 2) = 0
        .byte <(expr)
        .endif
        .endrepeat
        .endrepeat
.endmacro

vis_di:   vis_table {(aa - VIEW_A_MAX + bb + VIEW_B_MIN) / 2}
VIS_N = * - vis_di
vis_dj:   vis_table {(bb + VIEW_B_MIN - aa + VIEW_A_MAX) / 2}
vis_col:  vis_table {VIEW_CX / 7 + 4 * (aa - VIEW_A_MAX)}
vis_y:    vis_table {VIEW_CY + TILE_HH * (bb + VIEW_B_MIN)}

; Floor centre for a = -VIEW_A_MAX.. and b = VIEW_B_MIN..
view_x:
        .repeat NA, k
        .byte VIEW_CX + TILE_HW * (k - VIEW_A_MAX)
        .endrepeat
view_y:
        .repeat NB, k
        .byte VIEW_CY + TILE_HH * (k + VIEW_B_MIN)
        .endrepeat

        .segment "BSS"

cam_i:    .res 1        ; camera tile: shown with its centre at (112, 100)
cam_j:    .res 1
rel_di:   .res 1
rel_dj:   .res 1
rel_a:    .res 1
rel_b:    .res 1
vis_k:    .res 1
sc_i:     .res 1
sc_idx:   .res 1        ; map index of the tile being drawn
clip_y0:  .res 1        ; drawing is clipped to clip_y0 <= row < clip_end
clip_end: .res 1
cp_last:  .res 1        ; iso_copy_rows: last row
bl_col:   .res 1
bl_row:   .res 1
bl_rows:  .res 1
