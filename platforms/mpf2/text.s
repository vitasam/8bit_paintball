; text.s - the game's own text output on the draw page
;
; The MPF-II has no hardware text mode, so text is drawn into hi-res
; memory. One character = one byte column (7 dots) x 8 rows, which gives
; a 40 x 24 grid. Characters are stored (not XORed) and overwrite
; whatever was in the cell.
;
; The font covers ASCII $20-$5F. Lowercase is shown as uppercase.
; Glyph data is generated from data/font.txt by tools/font2inc.py.

        .include "zp.inc"

        .import row_ptr
        .export text_char, text_print, text_hex

        .segment "CODE"

; text_char - draw one character at (tcol, trow), then tcol += 1
;   in:  A = ASCII code
;   uses A, X, Y, ptr, gptr, tmp
text_char:
        cmp #$60
        bcc @upper
        and #$DF                ; fold lowercase to uppercase
@upper: sec
        sbc #$20
        bcs @inrange
        lda #0                  ; control codes show as space
@inrange:
        sta gptr                ; gptr = font + code * 8
        lda #0
        sta gptr+1
        asl gptr
        rol gptr+1
        asl gptr
        rol gptr+1
        asl gptr
        rol gptr+1
        lda gptr
        clc
        adc #<font
        sta gptr
        lda gptr+1
        adc #>font
        sta gptr+1

        lda trow                ; first screen row = trow * 8
        asl
        asl
        asl
        tax
        lda #0
        sta tmp                 ; glyph line 0-7
@line:  jsr row_ptr
        ldy tmp
        lda (gptr),y
        ldy tcol
        sta (ptr),y
        inx
        inc tmp
        lda tmp
        cmp #8
        bne @line
        inc tcol
        rts

; text_print - draw a zero-terminated string at (tcol, trow)
;   in:  sptr = string address (advanced past the string on return)
text_print:
@next:  ldy #0
        lda (sptr),y
        beq @done
        jsr text_char
        inc sptr
        bne @next
        inc sptr+1
        jmp @next
@done:  rts

; text_hex - draw A as two hex digits at (tcol, trow)
text_hex:
        pha
        lsr
        lsr
        lsr
        lsr
        jsr @digit
        pla
        and #$0F
@digit: cmp #10
        bcc @num
        adc #6                  ; carry is set: +7 gives 'A'-'F'
@num:   adc #'0'
        jmp text_char

        .segment "RODATA"

font:
        .include "font.inc"
