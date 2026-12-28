; Cells of 8 x 8 pixels on Layer 2, 256 bytes for each row of pixels.

SECTION BANK_23

PUBLIC _cell_put
PUBLIC _cell_clear
PUBLIC _cell_from
PUBLIC _cell_to
PUBLIC _cell_back
PUBLIC _tile_colour
PUBLIC _cells_differ
PUBLIC _letter_row
PUBLIC _runs_put
PUBLIC _runs_from
PUBLIC _runs_page

DEFC CLEAR = 227

_cell_from:
    defw 0
_cell_to:
    defw 0
_cell_back:
    defw 0

; void cell_put(void) __preserves_regs(iyl,iyh)
; for (y = 0; y != 8; ++y, cell_to += 256)
;     for (x = 0; x != 8; ++x, ++cell_from)
;         if (*cell_from != CLEAR)
;             cell_to[x] = *cell_from;
_cell_put:
    ld hl,(_cell_from)
    ld de,(_cell_to)
    ld bc,0x0840                ; ldix counts bc down, 64 in all: b is 8 until the end
    ld a,CLEAR
put_row:
    REPT 8
    ldix
    ENDR
    add de,248
    inc c
    dec c
    jp nz,put_row
    ret

; void tile_colour(uint8_t *to, const uint8_t *shades) __z88dk_callee __preserves_regs(iyl,iyh)
; for (n = 0; n != 64; ++n)
;     *to++ = shades[*cell_from++];
; shades is on an address that divides by 16.
_tile_colour:
    pop af
    pop de                      ; to
    pop hl                      ; shades
    push af
    push hl
    exx
    pop hl
    exx
    ld hl,(_cell_from)
    ld b,64
colour_1:
    ld a,(hl)
    inc hl
    exx
    ld c,a
    ld a,l
    and 0xf0
    or c
    ld l,a
    ld a,(hl)
    exx
    ld (de),a
    inc de
    djnz colour_1
    ret

; void cell_clear(void) __preserves_regs(iyl,iyh)
; for (y = 0; y != 8; ++y, cell_to += 256, cell_back += 256)
;     memcpy(cell_to, cell_back, 8);
_cell_clear:
    ld de,(_cell_to)
    ld hl,(_cell_back)
    ld a,8
clear_row:
    push de
    push hl
    REPT 8
    ldi
    ENDR
    pop hl
    pop de
    inc h
    inc d
    dec a
    jr nz,clear_row
    ret

; uint16_t cells_differ(const uint8_t *now, const uint8_t *was, uint16_t from) __z88dk_callee
; for (; from != CELLS && now[from] == was[from]; ++from)
;     ;
; return from;
; __preserves_regs(iyl,iyh)
_cells_differ:
    pop af
    pop hl                      ; now
    pop de                      ; was
    pop bc                      ; from
    push af
    add hl,bc
    ex de,hl
    add hl,bc
    ex de,hl
differ_1:
    ld a,b                      ; 576 is 0x0240
    cp 2
    jr c,differ_2
    ld a,c
    cp 0x40
    jr z,differ_end
differ_2:
    ld a,(de)
    cp (hl)
    jr nz,differ_end
    inc hl
    inc de
    inc bc
    jp differ_1
differ_end:
    ld l,c
    ld h,b
    ret

; void letter_row(uint8_t *to, uint8_t bits, uint8_t ink, uint8_t paper) __z88dk_callee
; for (x = 0x80; x; x >>= 1, ++to)
;     if (bits & x)
;         *to = ink;
;     else if (paper != CLEAR)
;         *to = paper;
; __preserves_regs(iyl,iyh)
_letter_row:
    pop af
    pop hl                      ; to
    pop bc                      ; c = bits, b = ink
    dec sp
    pop de                      ; d = paper
    push af
    ld a,d
    cp CLEAR
    jr z,letter_clear
    REPT 8
    rl c
    ld a,b
    jr c,$+3                    ; over the next load
    ld a,d
    ld (hl),a
    inc hl
    ENDR
    ret
letter_clear:
    REPT 8
    rl c
    jr nc,$+3                   ; over the next load
    ld (hl),b
    inc hl
    ENDR
    ret

_runs_from:
    defw 0
_runs_page:
    defb 0

; void runs_put(uint8_t rows) __z88dk_fastcall
; Rows of a backdrop to 0x2000: for each run a length (0 for 256) and an index. No run goes
; on in the next row. The runs are in MMU0, from runs_from in page runs_page on.
; for (to = WIN1; rows; --rows)
;     do {
;         n = next(); value = next();
;         do *to++ = value; while (--n);
;     } while ((uint8_t)to);
; __preserves_regs(iyl,iyh)
_runs_put:
    ld a,(_runs_page)
    nextreg 0x50,a
    ld c,l
    ld hl,(_runs_from)
    ld de,0x2000
runs_1:
    ld b,(hl)
    inc hl
    bit 5,h
    call nz,runs_next
    ld a,(hl)
    inc hl
    bit 5,h
    call nz,runs_next
    bit 0,b
    jr z,runs_even
    ld (de),a
    inc e
    dec b
    jr z,runs_end
runs_even:
    srl b
    jr nz,runs_2
    ld b,128                    ; 256 was 0
runs_2:
    ld (de),a
    inc e
    ld (de),a
    inc e
    djnz runs_2
runs_end:
    ld a,e
    or a
    jp nz,runs_1
    inc d
    dec c
    jp nz,runs_1
    ld (_runs_from),hl
    ret
runs_next:
    push af
    ld h,0
    ld a,(_runs_page)
    inc a
    ld (_runs_page),a
    nextreg 0x50,a
    pop af
    ret
