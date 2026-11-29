; crt0.s - startup code for C programs (cc65) on the MPF-II
;
; Replaces the crt0 of cc65's "none" library. Linked first; the STARTUP
; segment sits at $4000, so a C program starts like the asm game:
; BASIC LOADT + CALL 16384, or Monitor 4000G.
;
;   1. 6502 stack at $01FF, decimal mode off
;   2. C stack pointer (cc65's zero page variable sp) to the top of the
;      C stack area, $2000, growing down to $1800 (see mpf2.cfg)
;   3. zero the BSS segment (C requires uninitialised globals to be 0)
;   4. run the C library's constructors (initlib), then main()
;   5. if main returns (or exit() is called): stop in a loop. The program
;      never returns to BASIC; press RESET.
;
; DATA (initialised globals) is loaded from tape together with the code,
; so there is nothing to copy.
;
; NOTE: cc65 2.18/2.19 call the C stack pointer "sp". Newer cc65 versions
; (from the git master of 2024 on) renamed it "c_sp"; then change the
; .importzp line below.

        .export __STARTUP__ : absolute = 1      ; tells ld65 this is the startup
        .export _exit
        .import _main
        .import zerobss, initlib, donelib
        .import __STACKSTART__                  ; from mpf2.cfg
        .importzp sp

        .segment "STARTUP"

start:
        cld
        ldx #$FF
        txs
        lda #<__STACKSTART__
        sta sp
        lda #>__STACKSTART__
        sta sp+1
        jsr zerobss
        jsr initlib
        jsr _main

_exit:                                  ; void exit(int): code in A/X, ignored
        jsr donelib
@halt:  jmp @halt
