; keyboard.s - keyboard (Apple II)
;
; The Apple II keyboard gives one ASCII code per key press at KBD ($C000):
; bit 7 is set until KBDSTRB ($C010) is accessed. kbd_read turns that
; code into the game's key codes (keyboard.inc), the same as on the
; MPF-II, so the C game does not know which machine it runs on:
;
;   arrows ← → (II+, IIe) and ↑ ↓ (IIe)   KEY_LEFT/RIGHT/UP/DOWN
;   I J K L                                KEY_UP/LEFT/DOWN/RIGHT
;   , and < (same key)                     KEY_LEFT with SHIFT  = turn left
;   . and > (same key)                     KEY_RIGHT with SHIFT = turn right
;   letters a-z (IIe without CAPS LOCK)    upper case A-Z
;   everything else                        its ASCII code
;
; The MPF-II game turns with SHIFT + ← / →; the Apple II cannot read
; SHIFT on its own, so , and . stand for it (kbd_shift = 1).
;
; Unlike the MPF-II matrix scan, the Apple II remembers the last key
; pressed: a key pressed while the game is busy is read afterwards.
;
; kbd_init  clear a waiting key
; kbd_read  A = key code, or 0 (Z set) if no new key; sets kbd_shift
;           uses A, X

        .include "hw.inc"
        .include "keyboard.inc"

        .export kbd_init, kbd_read, kbd_shift

        .segment "CODE"

kbd_init:
        lda KBDSTRB
        lda #0
        sta kbd_shift
        rts

kbd_read:
        lda KBD
        bpl @none
        bit KBDSTRB             ; clear the strobe
        and #$7F
        cmp #'a'                ; a-z -> A-Z
        bcc @map
        cmp #'z'+1
        bcs @map
        and #$DF
@map:   ldx #MAP_N-1
@find:  cmp map_from,x
        beq @found
        dex
        bpl @find
        ldx #0                  ; not in the table: the code itself
        stx kbd_shift
        tax                     ; set Z from the code (never 0 here)
        rts
@found: lda map_shift,x
        sta kbd_shift
        lda map_to,x
        rts
@none:  lda #0
        rts

        .segment "RODATA"

map_from:  .byte 'I',    'J',      'K',      'L',       ',',      '<',      '.',       '>'
map_to:    .byte KEY_UP, KEY_LEFT, KEY_DOWN, KEY_RIGHT, KEY_LEFT, KEY_LEFT, KEY_RIGHT, KEY_RIGHT
map_shift: .byte 0,      0,        0,        0,         1,        1,        1,         1
MAP_N = 8

        .segment "BSS"

kbd_shift: .res 1               ; 1 = the last key means SHIFT + arrow (, or .)
