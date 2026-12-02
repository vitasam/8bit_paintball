; hires.s - hi-res pages and screen rows (Apple II)
;
; Same interface as platforms/mpf2/hires.s. Screen layout: 40 bytes per
; row, 7 dots per byte, bit 0 is the leftmost dot, bit 7 is the color
; group bit. Rows are interleaved.
;
; Double buffering: all drawing goes to the "draw page" chosen by
; draw_ofs ($00 = page 1 at $2000, $60 = page 2 at $4000; row addresses
; are EORed with it: $20-$3F -> $40-$5F). page_flip shows the page that
; was just drawn and switches drawing to the other one.

        .include "hw.inc"
        .include "zp.inc"

        .export page_init, page_flip, hires_clear, page_copy, row_ptr
        .export row_lo, row_hi

        .segment "CODE"

; page_init - full-screen hi-res, draw on page 1, show page 2
page_init:
        lda #$00
        sta draw_ofs
        lda TXTCLR
        lda MIXCLR
        lda HIRES
        lda SHOW_PAGE2
        rts

; page_flip - show the draw page, then draw on the other page
page_flip:
        lda draw_ofs
        bne @was2
        lda SHOW_PAGE1
        lda #PAGE_EOR
        sta draw_ofs
        rts
@was2:  lda SHOW_PAGE2
        lda #$00
        sta draw_ofs
        rts

; hires_clear - fill the draw page with $00 (black). About 90 ms.
;   uses A, X, Y, ptr
hires_clear:
        lda #>HIRES1
        eor draw_ofs
        sta ptr+1
        lda #0
        sta ptr
        ldx #$20                ; 32 x 256 bytes = 8 KB
        tay
@loop:  sta (ptr),y
        iny
        bne @loop
        inc ptr+1
        dex
        bne @loop
        rts

; page_copy - copy the shown page into the draw page. About 115 ms.
;   Afterwards both pages hold the same picture.
;   uses A, X, Y
page_copy:
        lda draw_ofs
        eor #PAGE_EOR ^ >HIRES1 ; the shown page
        sta @ld+2
        lda draw_ofs
        eor #>HIRES1
        sta @st+2
        ldx #$20                ; 32 x 256 bytes = 8 KB
        ldy #0
@ld:    lda $FF00,y             ; high byte patched above
@st:    sta $FF00,y
        iny
        bne @ld
        inc @ld+2
        inc @st+2
        dex
        bne @ld
        rts

; row_ptr - point ptr at the start of a row on the draw page
;   in:  X = row (0-191)
;   out: ptr
;   uses A only (X and Y are kept)
row_ptr:
        lda row_lo,x
        sta ptr
        lda row_hi,x
        eor draw_ofs            ; $20-$3F -> $40-$5F for page 2
        sta ptr+1
        rts

        .segment "RODATA"

; Row start addresses for page 1.
row_lo:
        .repeat 192, row
        .byte <($2000 + (row & 7) * $400 + ((row >> 3) & 7) * $80 + (row >> 6) * $28)
        .endrepeat
row_hi:
        .repeat 192, row
        .byte >($2000 + (row & 7) * $400 + ((row >> 3) & 7) * $80 + (row >> 6) * $28)
        .endrepeat
