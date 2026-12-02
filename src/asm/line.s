; line.s - Bresenham line drawing on the draw page
;
; line_draw draws from (lx0,ly0) to (lx1,ly1), both ends included.
; x is 16-bit (0-279), y is 8-bit (0-191). No clipping: callers must stay
; on screen. The endpoint variables may be swapped on return.
;
; Two modes, chosen by self-modifying the plot instructions:
;   line_mode_or   set dots (static scenery)
;   line_mode_xor  flip dots (moving objects: drawing again erases)
; XOR note: where two lines share a dot (corners, crossings), the dot is
; flipped twice and shows black. Erasing still restores the screen exactly.

        .include "zp.inc"

        .import row_ptr
        .export line_draw, line_mode_or, line_mode_xor

OP_ORA_ZP = $05
OP_EOR_ZP = $45

        .segment "CODE"

line_mode_or:
        lda #OP_ORA_ZP
        bne set_mode            ; always
line_mode_xor:
        lda #OP_EOR_ZP
set_mode:
        sta plot_x
        sta plot_y
        rts

line_draw:
        ; --- make sure y goes down (ly0 <= ly1) ---
        lda ly1
        cmp ly0
        bcs @ordered
        ldx ly0
        sta ly0
        stx ly1
        lda lx0
        ldx lx1
        sta lx1
        stx lx0
        lda lx0+1
        ldx lx1+1
        sta lx1+1
        stx lx0+1
@ordered:
        ; --- dy = ly1 - ly0 ---
        lda ly1
        sec
        sbc ly0
        sta l_dy

        ; --- dx = lx1 - lx0, keep the sign in l_sx ---
        lda lx1
        sec
        sbc lx0
        sta l_dx
        lda lx1+1
        sbc lx0+1
        sta l_dx+1
        bpl @right
        lda #0
        sec
        sbc l_dx
        sta l_dx
        lda #0
        sbc l_dx+1
        sta l_dx+1
        lda #$FF
        bne @setsx              ; always
@right: lda #$00
@setsx: sta l_sx

        ; --- start position: byte column and dot mask from lx0 ---
        ldx lx0
        lda lx0+1
        bne @x256
        lda div7_lo,x
        sta l_col
        lda mask_lo,x
        sta l_mask
        jmp @xset
@x256:  lda div7_hi,x
        sta l_col
        lda mask_hi,x
        sta l_mask
@xset:
        ldx ly0
        stx l_y
        jsr row_ptr

        ; --- pick the major axis ---
        lda l_dx+1
        bne xmajor
        lda l_dx
        cmp l_dy
        bcs xmajor
        jmp ymajor

; ---------------------------------------------------------------------
; |dx| >= dy: one dot per x step, y steps when the error goes negative
xmajor:
        lda l_dx                ; count = dx + 1
        clc
        adc #1
        sta l_cnt
        lda l_dx+1
        adc #0
        sta l_cnt+1
        lda l_dx+1              ; err = dx / 2
        lsr
        sta l_err+1
        lda l_dx
        ror
        sta l_err
xm_loop:
        ldy l_col
        lda (ptr),y
plot_x: eor l_mask              ; opcode patched by line_mode_*
        sta (ptr),y

        lda l_cnt               ; count -= 1, stop at 0
        bne @dec
        dec l_cnt+1
@dec:   dec l_cnt
        lda l_cnt
        ora l_cnt+1
        beq @done

        bit l_sx                ; step x
        bmi @left
        asl l_mask
        bpl @xok                ; $40 -> $80 means next byte
        lda #$01
        sta l_mask
        inc l_col
        jmp @xok
@left:  lsr l_mask
        bne @xok
        lda #$40
        sta l_mask
        dec l_col
@xok:
        lda l_err               ; err -= dy
        sec
        sbc l_dy
        sta l_err
        lda l_err+1
        sbc #0
        sta l_err+1
        bpl xm_loop

        lda l_err               ; err += dx, y += 1
        clc
        adc l_dx
        sta l_err
        lda l_err+1
        adc l_dx+1
        sta l_err+1
        inc l_y
        ldx l_y
        jsr row_ptr
        jmp xm_loop
@done:  rts

; ---------------------------------------------------------------------
; dy > |dx|: one dot per row, x steps when the error goes negative
ymajor:
        ldx l_dy                ; count = dy + 1 (at most 192)
        inx
        stx l_cnt
        lda l_dy                ; err = dy / 2
        lsr
        sta l_err
        lda #0
        sta l_err+1
ym_loop:
        ldy l_col
        lda (ptr),y
plot_y: eor l_mask              ; opcode patched by line_mode_*
        sta (ptr),y

        dec l_cnt
        beq @done

        inc l_y                 ; next row
        ldx l_y
        jsr row_ptr

        lda l_err               ; err -= dx
        sec
        sbc l_dx
        sta l_err
        lda l_err+1
        sbc l_dx+1
        sta l_err+1
        bpl ym_loop

        lda l_err               ; err += dy, step x
        clc
        adc l_dy
        sta l_err
        lda l_err+1
        adc #0
        sta l_err+1
        bit l_sx
        bmi @left
        asl l_mask
        bpl ym_loop
        lda #$01
        sta l_mask
        inc l_col
        jmp ym_loop
@left:  lsr l_mask
        bne ym_loop
        lda #$40
        sta l_mask
        dec l_col
        jmp ym_loop
@done:  rts

        .segment "RODATA"

; x -> byte column and dot mask. Split at 256 because x is 9-bit.
div7_lo:
        .repeat 256, xx
        .byte xx / 7
        .endrepeat
mask_lo:
        .repeat 256, xx
        .byte 1 << (xx .mod 7)
        .endrepeat
div7_hi:
        .repeat 24, xx
        .byte (xx + 256) / 7
        .endrepeat
mask_hi:
        .repeat 24, xx
        .byte 1 << ((xx + 256) .mod 7)
        .endrepeat
