; hwlib.s - C interface (cc65) to the assembly hardware layer
;
; Prototypes and comments: hwlib.h.
;
; cc65 calling convention (__fastcall__, the default):
;   - the last argument arrives in A (char) or A/X (int, pointer: A = low)
;   - the other arguments are on the C stack, pushed left to right, so
;     they are popped right to left: popa = 1 byte, popax = 2 bytes
;   - return value: A (char, X = 0) or A/X
;   - A, X, Y and our own zero page may be changed freely; cc65's sp is
;     only changed by popping our own arguments.

        .include "hw.inc"               ; PAGE_EOR (platform)
        .include "zp.inc"

        .import popa, popax
        .import page_init, page_flip, hires_clear, page_copy
        .import text_print, text_hex
        .import line_draw, line_mode_or, line_mode_xor
        .import kbd_init, kbd_read, kbd_shift

        .export _hw_init, _hw_clear, _hw_flip, _hw_copy, _hw_swap
        .export _hw_text, _hw_hex
        .export _hw_line, _hw_line_or, _hw_line_xor
        .export _hw_key, _hw_shift, _hw_ticks, _hw_wait

        .segment "CODE"

; void hw_init(void)
_hw_init:
        jsr page_init
        jsr line_mode_or
        jmp kbd_init

; void hw_clear(void)
_hw_clear = hires_clear

; void hw_flip(void)
_hw_flip = page_flip

; void hw_copy(void)
_hw_copy = page_copy

; void hw_line_or(void), void hw_line_xor(void)
_hw_line_or  = line_mode_or
_hw_line_xor = line_mode_xor

; void hw_text(unsigned char col, unsigned char row, const char *s)
_hw_text:
        sta sptr                ; s in A/X
        stx sptr+1
        jsr popa                ; row
        sta trow
        jsr popa                ; col
        sta tcol
        jmp text_print

; void hw_hex(unsigned char col, unsigned char row, unsigned char value)
_hw_hex:
        pha                     ; value in A
        jsr popa                ; row
        sta trow
        jsr popa                ; col
        sta tcol
        pla
        jmp text_hex

; void hw_line(unsigned x0, unsigned char y0, unsigned x1, unsigned char y1)
_hw_line:
        sta ly1                 ; y1 in A
        jsr popax               ; x1
        sta lx1
        stx lx1+1
        jsr popa                ; y0
        sta ly0
        jsr popax               ; x0
        sta lx0
        stx lx0+1
        jmp line_draw

; unsigned char hw_key(void)
;   Same as kbd_wait (a scan every ~20 ms until a key goes down), but
;   counts the scans in hw_ticks: how long the player took varies, so
;   the game can use it to seed its dice.
_hw_key:
@again: inc _hw_ticks
        bne @wait
        inc _hw_ticks+1
@wait:  ldx #16                 ; 16 x 1280 cycles = ~20 ms
@outer: ldy #0
@inner: dey
        bne @inner
        dex
        bne @outer
        jsr kbd_read
        beq @again
        ldx #0
        rts

; unsigned char hw_shift(void) - SHIFT held when the last key went down
_hw_shift:
        lda kbd_shift
        ldx #0
        rts

; void hw_swap(void) - draw on the other page (call again to go back)
_hw_swap:
        lda draw_ofs
        eor #PAGE_EOR
        sta draw_ofs
        rts

; void hw_wait(unsigned char ms) - wait ms milliseconds (0 = no wait)
;   996 cycles per ms
_hw_wait:
        tax
        beq @done
@ms:    ldy #198                ; 2
@in:    dey                     ; 198 * 5 - 1
        bne @in
        dex                     ; 2
        bne @ms                 ; 3
@done:  rts

        .segment "BSS"

_hw_ticks: .res 2               ; key scans while waiting (20 ms each)
