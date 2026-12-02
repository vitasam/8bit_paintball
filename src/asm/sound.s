; sound.s - game sounds on the built-in speaker ($C030)
;
; The routines and their timing come from a beep test program, where they were
; tested on the MPF-II (2026-11-27): one access of $C030 toggles the
; speaker (a click); "quiet" sounds use short pulses (toggle, wait 22 us,
; toggle back) instead of a square wave, which is clearly quieter and
; still clean on the machine.
;
;   snd_click   step: one click, normal volume (beep key 3)
;   snd_shot    shot: falling sweep 3.8 -> 0.8 kHz, 0.11 s, quiet (key 9)
;   snd_hit     hit:  hiss (16-bit noise), 0.24 s, quiet (key 0)
;
; A sound stops the program while it plays. Callable from C as
; snd_click() etc. (src/include/sound.h): no arguments, uses A, X, Y and this
; module's own variables only.
;
; Timing: 1 cycle = 1 us at 1 MHz. A pulse is 5 * W + 7 us long, so
; W = 3 gives 22 us.

        .include "hw.inc"

        .export snd_click, snd_shot, snd_hit
        .export _snd_click, _snd_shot, _snd_hit         ; for C

_snd_click = snd_click
_snd_shot  = snd_shot
_snd_hit   = snd_hit

QUIET_W = 3                     ; pulse width: 5 * 3 + 7 = 22 us

        .segment "CODE"

; snd_click - one toggle of the speaker (about 4 us of work)
snd_click:
        bit SPEAKER
        rts

; snd_shot - the falling sweep with 22 us pulses: for N = 20..118
;  , 3 periods of 62 + 10 * N cycles each
;   uses A, X, Y
snd_shot:
        lda #20
        sta sweep
@step:  lda #3
        sta dur
        lda #0
        sta dur+1
        lda sweep               ; R = 2 * N + 2 (with W = 3)
        asl
        clc
        adc #2
        tax
        lda #QUIET_W
        jsr pulse_tone
        lda sweep
        clc
        adc #2
        sta sweep
        cmp #120
        bcc @step
        rts

; snd_hit - hiss: 4000 samples of about 60 us (~0.24 s). A 16-bit
;   pseudo-random generator (Galois LFSR, repeats after 65535 samples)
;   decides per sample whether the speaker gives a 22 us pulse.
;   uses A, X, Y
snd_hit:
        lda #<4000
        sta dur
        lda #>4000
        sta dur+1
@smp:   lsr seed+1              ; LFSR step, output bit in C
        ror seed
        bcc @quiet
        lda seed+1
        eor #$B4                ; taps 16, 14, 13, 11
        sta seed+1
        ldx #QUIET_W
        bit SPEAKER             ; pulse: on ...
@w:     dex
        bne @w
        bit SPEAKER             ; ... off
        jmp @next
@quiet: nop                     ; roughly the same time, silent
        nop
        nop
        nop
@next:  lda dur
        bne @nl
        dec dur+1
@nl:    dec dur
        lda dur
        ora dur+1
        bne @smp
        rts

; pulse_tone - periods of: pulse (toggle, wait, toggle back), rest
;   in:  A = W, X = R (both >= 1), dur = number of periods
;   period = 38 + 5 * (W + R) cycles
;   uses A, X
pulse_tone:
        sta width
        stx rest
@per:   bit SPEAKER             ; 4  on
        ldx width               ; 4
@w:     dex                     ; 5 * W - 1
        bne @w
        bit SPEAKER             ; 4  off
        ldx rest                ; 4
@r:     dex                     ; 5 * R - 1
        bne @r
        lda dur                 ; 24 counting
        bne @nl
        dec dur+1
@nl:    dec dur
        lda dur
        ora dur+1
        bne @per
        rts

        .segment "DATA"

seed:     .word $ACE1           ; noise generator state (never 0)

        .segment "BSS"

dur:      .res 2
sweep:    .res 1
width:    .res 1
rest:     .res 1
