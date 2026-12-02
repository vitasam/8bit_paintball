; zp.s - zero page variables (the only place they are allocated)

        .exportzp ptr, gptr, tmp
        .exportzp draw_ofs
        .exportzp lx0, ly0, lx1, ly1
        .exportzp l_dx, l_dy, l_err, l_sx, l_cnt, l_col, l_mask, l_y
        .exportzp tcol, trow, sptr
        .exportzp img, bl_n

        .segment "ZEROPAGE"

; --- general -----------------------------------------------------------
ptr:      .res 2        ; screen row address (set by row_ptr)
gptr:     .res 2        ; glyph pointer (text.s). Not "ptr2": cc65 uses that name
tmp:      .res 2        ; scratch

; --- hi-res pages (hires.s) ----------------------------------------------
draw_ofs: .res 1        ; $00 = drawing on page 1, PAGE_EOR (hw.inc) = page 2

; --- line drawing (line.s) -----------------------------------------------
lx0:      .res 2        ; start x, 0-279
ly0:      .res 1        ; start y, 0-191
lx1:      .res 2        ; end x
ly1:      .res 1        ; end y
l_dx:     .res 2        ; |dx|
l_dy:     .res 1        ; dy (always >= 0, endpoints are swapped if needed)
l_err:    .res 2        ; Bresenham error term (signed)
l_sx:     .res 1        ; $00 = x steps right, $FF = x steps left
l_cnt:    .res 2        ; dots left to plot
l_col:    .res 1        ; current byte column, 0-39
l_mask:   .res 1        ; current dot mask in that byte ($01-$40)
l_y:      .res 1        ; current row

; --- text (text.s) -------------------------------------------------------
tcol:     .res 1        ; text column, 0-39
trow:     .res 1        ; text row, 0-23
sptr:     .res 2        ; string pointer for text_print

; --- isometric view (iso.s) ----------------------------------------------
img:      .res 2        ; tile image pointer for iso_blit
bl_n:     .res 1        ; bytes in the current image row
