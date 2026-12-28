; The speaker and the voices, at 3.5 MHz with the interrupts off.
; Each routine is timed in T-states, so none has a form in C.

SECTION code_user

PUBLIC _speaker_pulses
PUBLIC _speaker_noise
PUBLIC _voice_play
EXTERN _rom_start
EXTERN _st

DEFC NOISE_HIT    = 5            ; S_HIT and those after it in rules.h
DEFC NOISE_CRUSH  = 6
DEFC NOISE_SHOT   = 7
DEFC NOISE_BLAST  = 8

; void speaker_pulses(uint8_t wait, uint8_t n) __z88dk_callee
; n times on and off, 13 * wait T-states and a few more for each.
_speaker_pulses:
    pop hl
    pop de                      ; e = wait, d = n
    push hl
pulse:
    ld a,0x18
    out (0xfe),a
    ld b,e
pulse_on:
    djnz pulse_on
    ld a,0
    nop
    out (0xfe),a
    ld b,e
pulse_off:
    djnz pulse_off
    push hl
    pop hl
    nop
    nop
    dec d
    jr nz,pulse
    ret

; void speaker_noise(uint8_t kind) __z88dk_fastcall
_speaker_noise:
    ld a,l
    ld bc,0
    cp NOISE_HIT
    jr z,hit
    cp NOISE_CRUSH
    jr z,crush
    cp NOISE_SHOT
    jr z,shot
    cp NOISE_BLAST
    jr z,blast

; The engine of the flight: longer steps with height, in a border of blue.
    ld a,(_st + 1)              ; things[0].y
    add a,16
    rrca
    rrca
    rrca
    and 0x1f
    cp 12
    jr c,engine_high
    ld a,12
engine_high:
    ld b,a
    ld de,0x1801
engine:
    ld c,b
engine_step:
    ld a,c
    rlca
    rlca
    rlca
    and d
    or e
    out (0xfe),a
    dec c
    jp nz,engine_step
    djnz engine
    ret

; The first bytes of the ROM in turn with a tone.
hit:
    ld hl,_rom_start
hit_step:
    ld a,c
    and 0x18
    out (0xfe),a
    ld a,l
    add a,c
    ld e,a
    ld a,h
    adc a,0
    ld d,a
    ld a,(de)
    and 0x18
    out (0xfe),a
    dec c
    jr nz,hit_step
    ret

crush:
    ld a,b
    nop
    and 0x18
    out (0xfe),a
    djnz crush
    ret

shot:
    ld a,b
    and 0x18
    or 1
    out (0xfe),a
    inc b
    jp nz,shot
    ret

blast:
    ld hl,0xace1
blast_step:
    ld a,h                      ; a shift register
    rrca
    ld a,l
    rra
    xor h
    ld h,a
    ld a,l
    rra
    ld a,h
    rra
    xor l
    ld l,a
    xor h
    ld h,a
    push hl
    pop hl
    push hl
    pop hl
    push hl
    pop hl
    push hl
    pop hl
    push hl
    pop hl
    push hl
    pop hl
    xor b
    and 0x18
    or 1
    out (0xfe),a
    djnz blast_step
    ret

; void voice_play(const uint8_t *from, uint16_t n, uint8_t wait) __z88dk_callee
; n bytes, two samples each, the high half first. A sample is a volume of all three voices of
; the AY. It lasts 189 + 14 * wait T-states, the original's average.
; BC and BC' are the two ports of the AY, HL the bytes, DE' the count.
_voice_play:
    pop bc
    pop hl                      ; from
    exx
    pop de                      ; n
    ld bc,0xbffd
    exx
    dec sp
    pop af                      ; a = wait
    push bc
    ld (voice_wait_1 + 1),a
    ld (voice_wait_2 + 1),a
    ld bc,0xfffd
voice_byte:
    ld a,(hl)
    rrca
    rrca
    rrca
    rrca
    and 15
    ld e,8
    out (c),e
    exx
    out (c),a
    exx
    inc e
    out (c),e
    exx
    out (c),a
    exx
    inc e
    out (c),e
    exx
    out (c),a
    exx
voice_wait_1:
    ld a,0
voice_1:
    dec a
    jp nz,voice_1
    push hl
    pop hl
    nop
    nop
    nop
    nop
    nop
    ld a,(hl)
    and 15
    ld e,8
    out (c),e
    exx
    out (c),a
    exx
    inc e
    out (c),e
    exx
    out (c),a
    exx
    inc e
    out (c),e
    exx
    out (c),a
    exx
voice_wait_2:
    ld a,0
voice_2:
    dec a
    jp nz,voice_2
    nop
    nop
    nop
    nop
    nop
    inc hl
    exx
    dec de
    ld a,d
    or e
    exx
    jp nz,voice_byte
    ret
