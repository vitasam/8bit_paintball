; hw.inc - MPF-II hardware addresses
;
; Sources, in order of trust:
;   CONFIRMED  tested on the real MPF-II (this project or the tools repo)
;   MANUAL     MPF-II manual, not yet tested here
;   MAME       MAME driver src/mame/apple/tk2000.cpp (the MPF-II runs on the
;              same model as the Microdigital TK2000, a clone of it).
;              Emulator knowledge, NOT yet checked on our machine.
; Anything not CONFIRMED is an assumption that needs a test on the machine.

; --- Soft switches $C050-$C05F (read to trigger) ---------------------
; MAME: an LS259 latch, bit = (address - $C050) / 2, value = address & 1.
COLOR_ON    = $C050     ; hi-res in color                       CONFIRMED
MONO_ON     = $C051     ; hi-res in black and white (game uses) CONFIRMED (monotest)
SHOW_PAGE1  = $C054     ; display hi-res page 1                 CONFIRMED
SHOW_PAGE2  = $C055     ; display hi-res page 2                 CONFIRMED
RAM_HIGH    = $C05A     ; RAM instead of ROM at $C100-$FFFF     MAME - do not use yet
ROM_HIGH    = $C05B     ; ROM at $C100-$FFFF (normal)           MAME
CTRL_ON     = $C05F     ; KBIN reads also give Ctrl in bit 0    CONFIRMED (keyscan)
CTRL_OFF    = $C05E     ; back to normal key reading            CONFIRMED (keyscan)
; $C052/$C053, $C056/$C057: cassette motor A/B; $C058/$C059: printer strobe (MAME)

; --- Keyboard (MAME, confirmed with keyscan 2026-11-24) ----------------------
; Write a one-hot row mask ($01,$02,...,$80) to KBOUT, then read KBIN.
; KBIN bits 0-5 = keys of the selected rows, 1 = pressed.
; KBIN bit 6 = printer busy, bit 7 = cassette input: mask them off.
; Writing KBOUT also drives the printer data lines (harmless).
;
;          bit0   bit1 bit2 bit3 bit4 bit5
;   row 0  SHIFT  B    V    C    X    Z
;   row 1  -      G    F    D    S    A
;   row 2  SPACE  T    R    E    W    Q
;   row 3  LEFT   5    4    3    2    1
;   row 4  RIGHT  6    7    8    9    0
;   row 5  DOWN   Y    U    I    O    P
;   row 6  UP     H    J    K    L    :
;   row 7  RETURN N    M    ,    .    ?
;   Layout above CONFIRMED with keyscan: every key lights its own cell.
;   joystick fire reads as row 7 bit 4 (MAME; no joystick here, not used)
KBOUT       = $C000     ; write: row select                     CONFIRMED (keyscan)
KBIN        = $C010     ; read: key bits of the selected rows   CONFIRMED (keyscan)

; --- Sound and cassette (MAME) ------------------------------------------
CASOUT      = $C020     ; access toggles cassette output        MAME
SPEAKER     = $C030     ; read or write toggles the speaker     CONFIRMED (beep, 2026-11-27)

; --- Hi-res pages ------------------------------------------------------
HIRES1      = $2000     ; page 1, $2000-$3FFF (Monitor draws text here)
HIRES2      = $A000     ; page 2, $A000-$BFFF (NOT $4000 as on Apple II)
PAGE1_HI    = >HIRES1   ; $20
PAGE2_HI    = >HIRES2   ; $A0

; --- Monitor ROM routines ----------------------------------------------
MON_COUT    = $FDED     ; print character in A (tested in Hello World)

; --- Draw page (used by the shared code in src/asm/) -------------------
; draw_ofs (zp.s) is $00 while drawing on page 1 and PAGE_EOR while
; drawing on page 2. Page 1 rows are at $2000-$3FFF; page 2 is page 1
; with bit 7 of the high byte set ($A000-$BFFF).
PAGE_EOR    = $80       ; page 1 high byte EOR this = page 2

; PAGE_HI - A = high byte of a page 1 address -> same address on the
;   draw page. (On the MPF-II ORA and EOR give the same result.)
.macro PAGE_HI
        ora draw_ofs
.endmacro
