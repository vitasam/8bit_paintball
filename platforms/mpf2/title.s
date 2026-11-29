; title.s - the start screen picture
;
; title_draw unpacks the picture made by tools/img2inc.py from
; data/title.txt onto the draw page: bytes 0 .. TITLE_W-1 of rows
; 0 .. TITLE_H-1 (the left part of the screen), column after column
; (down byte column 0, then 1, ...). Packed format:
;   $00-$7F        one byte as it is
;   $80+n, value   n times value
;   $80            end (not needed: the counts stop it)
; About 70 cycles per byte: 18 x 192 bytes in about 0.25 s.
;
; C: void __fastcall__ title_draw(void);  (in src/game/game.h)

        .include "zp.inc"

        .import row_ptr
        .export _title_draw

        .segment "RODATA"
        .include "title.inc"

        .segment "CODE"

_title_draw:
        lda #<title_data
        sta img
        lda #>title_data
        sta img+1
        lda #0
        sta bl_n                ; bytes of the current run still to put
        sta tcol                ; byte column
@col:   ldx #0                  ; row
@byte:  lda bl_n
        bne @run
        ldy #0
        lda (img),y             ; next code
        jsr @next
        cmp #$80
        bcc @put                ; $00-$7F: the byte itself
        and #$7F
        sta bl_n                ; $80+n: n times the next byte
        lda (img),y
        jsr @next
        sta tmp
@run:   dec bl_n
        lda tmp
@put:   pha
        jsr row_ptr             ; ptr = row X on the draw page (A only)
        pla
        ldy tcol
        sta (ptr),y
        inx
        cpx #TITLE_H
        bne @byte
        inc tcol
        lda tcol
        cmp #TITLE_W
        bne @col
        rts

; img + 1 (A kept; Y = 0 here)
@next:  inc img
        bne :+
        inc img+1
:       rts
