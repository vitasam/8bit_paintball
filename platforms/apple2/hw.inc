; hw.inc - Apple II hardware addresses (II+ and IIe)
;
; Sources, in order of trust:
;   TESTED     seen working in the Apple2TS emulator, IIe and II+
;              (2026-12-02)
;   DOC        Apple II reference manuals / ROM listings, not yet tested here
; Anything marked DOC is still an assumption.

; --- Display soft switches (read or write to trigger) ----------------
TXTCLR      = $C050     ; graphics (not text)                    TESTED
TXTSET      = $C051     ; text mode (NOT mono as on the MPF-II!) DOC
MIXCLR      = $C052     ; full-screen graphics                   TESTED
MIXSET      = $C053     ; 4 text lines at the bottom             DOC
SHOW_PAGE1  = $C054     ; display page 1                         TESTED
SHOW_PAGE2  = $C055     ; display page 2                         TESTED
LORES       = $C056     ; lo-res                                 DOC
HIRES       = $C057     ; hi-res                                 TESTED
; Black and white: the Apple II has no mono switch for hi-res; on a
; color monitor single dots show as color fringes. Use a monochrome
; monitor, or the emulator's monochrome display mode.

; --- Keyboard ------------------------------------------------------------
KBD         = $C000     ; read: bit 7 = a new key, bits 0-6 = ASCII   TESTED
KBDSTRB     = $C010     ; read or write: clear the key strobe          TESTED
; Codes (with bit 7 set): LEFT $88, RIGHT $95, RETURN $8D, SPACE $A0,
; ESC $9B; IIe only: UP $8B, DOWN $8A. II+ has uppercase only; on the IIe
; letters come lowercase ($E1-$FA) unless CAPS LOCK is down: fold them.
; All these keys gave codes in Apple2TS (2026-12-02); values from the manuals.

; --- Sound ---------------------------------------------------------------
SPEAKER     = $C030     ; each access toggles the speaker             TESTED

; --- Disk II controller, offsets from $C080 + slot * 16 ---------------
DISK_PH0OFF = $C080     ; phase 0 off; phase n off = $C080 + 2n       TESTED
DISK_PH0ON  = $C081     ; phase 0 on;  phase n on  = $C081 + 2n       TESTED
DISK_MOTOFF = $C088     ; drive motor off                             DOC

; --- Monitor ROM routines (same entry points on II+ and IIe) ----------
MON_WAIT    = $FCA8     ; delay (5A^2 + 27A + 26) / 2 cycles, A = 0 after  TESTED
MON_HOME    = $FC58     ; clear the text screen                       TESTED
MON_BASCALC = $FBC1     ; A = text row -> BASL/BASH ($28/$29)          TESTED
MON_ID1     = $FBB3     ; $EA = II+, $06 = IIe/IIc, $38 = II           TESTED
MON_ID2     = $FBC0     ; with $06 above: $EA = IIe (TESTED), $E0 = IIe enhanced, $00 = IIc (DOC)

; --- Hi-res pages ----------------------------------------------------------
HIRES1      = $2000     ; page 1, $2000-$3FFF
HIRES2      = $4000     ; page 2, $4000-$5FFF (on the MPF-II it is $A000)
PAGE_EOR    = $60       ; >HIRES1 EOR $60 = >HIRES2: the draw page offset

; PAGE_HI - A = high byte of a page 1 address -> same address on the
;   draw page (used by the shared code in src/asm/). draw_ofs (zp.s) is
;   $00 or PAGE_EOR.
.macro PAGE_HI
        eor draw_ofs
.endmacro
