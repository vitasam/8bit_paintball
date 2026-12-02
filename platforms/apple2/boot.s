; boot.s - boot sector of the Apple II disk (track 0, sector 0)
;
; The Disk II boot PROM (slot n, code at $Cn00) reads track 0 sector 0
; to $0800 and jumps to $0801. This sector then loads the program with
; the PROM's own sector read routine at $Cn5C:
;
;   in:  $26/$27 buffer ($26 = 0), $3D physical sector, $41 track the
;        head is on, X = slot * 16
;   out: the sector in the buffer, $27 + 1, $3D + 1; the PROM then
;        jumps to $0801 because $3D >= ($0800) = 1.
;
; The first thing done here is to put an RTS at $0801, so every later
; read returns to the JSR that called it (the routine itself does not
; return). The PROM retries a sector until its checksum is right.
;
; Disk layout (written by tools/mkdsk.py): program page n is on track
; 1 + n / 16, physical sector n mod 16. The PROM needs about 10 ms
; after a sector to decode it, so the next physical sector has already
; passed; reading every other sector (order below) gets a whole track
; in about two turns of the disk (0.4 s).
;
; The head is stepped here (the PROM only recalibrates to track 0):
; two half-track steps per track, phases on $C081 + 2n / off $C080 + 2n.
;
; While loading, the text screen shows PAINTBALL and a grid: one row
; per track, one cell per sector; a cell turns into a block when its
; sector is read. A hang shows which sector it waits for.
;
; The last 6 bytes are set by tools/mkdsk.py: magic "PB", load page,
; number of pages, run address.

        .include "hw.inc"

; Disk II boot PROM zero page
P_BUF     = $26         ; 2 bytes: sector buffer ($26 stays 0)
P_SLOT16  = $2B         ; slot * 16
P_SECTOR  = $3D         ; physical sector to read (the PROM adds 1)
P_TRACK   = $41         ; track the head is on (the PROM only compares)
BASL      = $28         ; text row address from MON_BASCALC

MSG_ADDR  = $0400 + 2 * $80 + $28 + 15  ; text row 10, column 15
GRID_ROW  = 11          ; grid row of track t: GRID_ROW + t (rows 12-17)
GRID_COL  = 11          ; column after a read: GRID_COL + P_SECTOR (12-27)
BLOCK     = $20         ; inverse space

STEP_WAIT = $40         ; MON_WAIT: about 11 ms, twice per half-track step
SETTLE    = $56         ; about 20 ms after the two steps

        .segment "BOOT"

        .byte 1                 ; $0800: the PROM reads one sector
boot:   lda #$60                ; $0801: from now on an RTS
        sta boot
        txa                     ; X = slot * 16
        lsr
        lsr
        lsr
        lsr
        ora #$C0
        sta read+2              ; read: JMP $Cn5C
        jsr MON_HOME
        ldx #msg_end-msg-1
@msg:   lda msg,x
        ora #$80                ; normal (not inverse) characters
        sta MSG_ADDR,x
        dex
        bpl @msg
        lda #0
        sta P_BUF
        sta P_TRACK

; --- one track: step in, then read its sectors in 2:1 order ----------
track:  inc P_TRACK
        jsr seek
        lda #SETTLE
        jsr MON_WAIT
        lda #0
        sta idx
sector: ldy idx
        lda order,y
        sta P_SECTOR
        ora trk_page            ; page number in the program
        cmp npages
        bcs @skip               ; past the end of the program
        adc load_page           ; carry is clear
        sta P_BUF+1
        ldx P_SLOT16
        jsr read
        lda P_TRACK             ; mark the sector in the grid
        clc
        adc #GRID_ROW
        jsr MON_BASCALC
        lda P_SECTOR            ; sector + 1 after the read
        clc
        adc #GRID_COL
        tay
        lda #BLOCK
        sta (BASL),y
@skip:  inc idx
        lda idx
        cmp #16
        bne sector
        lda trk_page
        clc
        adc #16
        sta trk_page
        cmp npages
        bcc track

; --- done: motor and phase off, start the program --------------------
        ldx P_SLOT16
        lda DISK_MOTOFF,x
        lda phase
        jsr phase_x
        lda DISK_PH0OFF,x
        jmp (run)

read:   jmp $C05C               ; high byte = $C0 + slot, set above

; seek - move the head one track in (two half-track steps)
seek:   jsr half
half:   lda phase               ; one half-track step
        jsr phase_x
        stx old_x
        inc phase
        lda phase
        jsr phase_x
        lda DISK_PH0ON,x        ; next phase on
        lda #STEP_WAIT
        jsr MON_WAIT
        ldx old_x
        lda DISK_PH0OFF,x       ; previous phase off
        lda #STEP_WAIT
        jmp MON_WAIT

; phase_x - X = slot * 16 + (A mod 4) * 2
phase_x:
        and #3
        asl
        ora P_SLOT16
        tax
        rts

order:  .byte 0, 2, 4, 6, 8, 10, 12, 14, 1, 3, 5, 7, 9, 11, 13, 15
msg:    .byte "PAINTBALL"
msg_end:
idx:      .byte 0               ; position in order
trk_page: .byte 0               ; page number of the track's sector 0
phase:    .byte 0               ; head position in half tracks (PROM: 0)
old_x:    .byte 0

        .segment "PARAMS"       ; $08FA-$08FF, set by tools/mkdsk.py
        .byte "PB"              ; magic
load_page:
        .byte 0                 ; first page to load into
npages: .byte 0                 ; number of 256-byte pages
run:    .word 0                 ; start address
