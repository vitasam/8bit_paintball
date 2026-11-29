; keyboard.s - MPF-II key matrix scanning
;
; Hardware (from MAME, see hw.inc): write a one-hot row mask to KBOUT
; ($C000), read the six key bits of that row from KBIN ($C010).
;
; kbd_read reports a key once, when it goes down (edge detection).
; Call kbd_init once first. Call kbd_read no more often than every ~10 ms, or contact bounce can show up
; as extra presses; kbd_wait does the waiting for you.
;
; Key codes:
;   letters, digits, space, : , . ?   their ASCII code
;   KEY_LEFT $08  KEY_RIGHT $15  KEY_DOWN $0A  KEY_UP $0B  KEY_RETURN $0D
;   (Apple II conventions). SHIFT gives no key code; see kbd_shift.

        .include "hw.inc"
        .include "keyboard.inc"

        .import text_char
        .export kbd_init, kbd_scan, kbd_read, kbd_wait, kbd_print_name
        .export kbd_rows, kbd_shift

        .segment "CODE"

; kbd_init - call once at start. Keys already held are not reported.
;   uses A, X
kbd_init:
        jsr kbd_scan
        ldx #7
@copy:  lda kbd_rows,x
        sta kbd_prev,x
        dex
        bpl @copy
        rts

; kbd_scan - read all 8 rows into kbd_rows (bits 0-5, 1 = down)
;   uses A, X
kbd_scan:
        lda #$01
        sta kb_mask
        ldx #0
@row:   lda kb_mask
        sta KBOUT
        nop                     ; let the matrix lines settle
        nop
        lda KBIN
        and #%00111111
        sta kbd_rows,x
        asl kb_mask
        inx
        cpx #8
        bne @row
        lda #0
        sta KBOUT               ; no row selected
        lda kbd_rows            ; SHIFT = row 0 bit 0
        and #%00000001
        sta kbd_shift
        rts

; kbd_read - scan, return the code of a key that just went down
;   out: A = key code, or 0 if no new key (Z flag set)
;   uses A, X, Y
kbd_read:
        jsr kbd_scan
        ldx #0
@edge:  lda kbd_prev,x          ; new = down now AND up last time
        eor #$FF
        and kbd_rows,x
        sta kb_new,x
        lda kbd_rows,x
        sta kbd_prev,x
        inx
        cpx #8
        bne @edge
        lda kb_new              ; SHIFT is a modifier, not a key
        and #%11111110
        sta kb_new

        ldx #0
@find:  lda kb_new,x
        bne @hit
        inx
        cpx #8
        bne @find
        lda #0
        rts
@hit:   ldy #0                  ; lowest set bit -> Y
@bit:   lsr
        bcs @got
        iny
        bne @bit                ; always
@got:   txa                     ; index = row * 8 + bit
        asl
        asl
        asl
        sta kb_mask
        tya
        ora kb_mask
        tax
        lda key_codes,x
        rts

; kbd_wait - wait for a key press, about 20 ms between scans
;   out: A = key code (never 0)
;   uses A, X, Y
kbd_wait:
@again: ldx #16                 ; 16 x 1280 cycles = ~20 ms
@outer: ldy #0
@inner: dey
        bne @inner
        dex
        bne @outer
        jsr kbd_read
        beq @again
        rts

; kbd_print_name - draw the name of key code A at (tcol, trow), 5 chars
;   uses A, X, Y, ptr, gptr, tmp (via text_char)
kbd_print_name:
        cmp #$20
        bcs @plain
        ldx #0                  ; look the code up in name_codes
@look:  cmp name_codes,x
        beq @named
        inx
        cpx #NAME_COUNT
        bne @look
        lda #'?'                ; unknown control code
@plain: jsr text_char
        lda #' '
        jsr text_char
        lda #' '
        jsr text_char
        lda #' '
        jsr text_char
        lda #' '
        jmp text_char
@named: txa                     ; 5 chars per name
        asl
        asl
        sta kb_mask
        txa
        clc
        adc kb_mask
        tax
        ldy #5
@chr:   lda names,x
        stx kb_idx
        sty kb_cnt
        jsr text_char
        ldx kb_idx
        ldy kb_cnt
        inx
        dey
        bne @chr
        rts

        .segment "RODATA"

; row * 8 + bit -> key code (bits 6 and 7 never used)
key_codes:
        .byte 0,          'B', 'V', 'C', 'X', 'Z', 0, 0     ; row 0 (bit 0 = SHIFT)
        .byte 0,          'G', 'F', 'D', 'S', 'A', 0, 0     ; row 1
        .byte ' ',        'T', 'R', 'E', 'W', 'Q', 0, 0     ; row 2
        .byte KEY_LEFT,   '5', '4', '3', '2', '1', 0, 0     ; row 3
        .byte KEY_RIGHT,  '6', '7', '8', '9', '0', 0, 0     ; row 4
        .byte KEY_DOWN,   'Y', 'U', 'I', 'O', 'P', 0, 0     ; row 5
        .byte KEY_UP,     'H', 'J', 'K', 'L', ':', 0, 0     ; row 6
        .byte KEY_RETURN, 'N', 'M', ',', '.', '?', 0, 0     ; row 7

name_codes:
        .byte KEY_LEFT, KEY_RIGHT, KEY_DOWN, KEY_UP, KEY_RETURN
NAME_COUNT = * - name_codes
names:
        .byte "LEFT "
        .byte "RIGHT"
        .byte "DOWN "
        .byte "UP   "
        .byte "RET  "

        .segment "BSS"

kbd_rows:  .res 8       ; last scan, bits 0-5 per row
kbd_prev:  .res 8       ; scan before that (for edge detection)
kb_new:    .res 8       ; keys that went down in the last kbd_read
kbd_shift: .res 1       ; 1 = SHIFT held during the last scan
kb_mask:   .res 1
kb_idx:    .res 1
kb_cnt:    .res 1
