/* What is always there: the interrupt, the clock, the keys and the original's bytes. */
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "irq/irq.h"
#include "game.h"

uint8_t font[768];
uint8_t rom_start[256];
uint8_t control;
uint8_t cast_page[8];
show_t show;
volatile uint8_t ready, late, ticks;

static uint8_t slow, part;      /* at 60 Hz, 5 frames in 6 count */
static uint8_t half;            /* the sprites are half way */
static sprite_t places[SPRITES];        /* where they go then: the next pass writes show.full */
static uint8_t vectors[63];

static const uint8_t *send_from;
static uint8_t send_slot;

/* SPRITES sprites of 5 bytes, from sprite 0. */
static void sprites_send(void) __naked __preserves_regs(d,e,iyl,iyh)
{
__asm
    ld bc,0x303b
    xor a
    out (c),a
    ld hl,(_send_from)
    ld bc,19 * 5 * 256 + 0x57
    otir
    ret
__endasm;
}

static void pattern_send(void) __naked __preserves_regs(d,e,iyl,iyh)
{
__asm
    ld a,(_send_slot)
    ld bc,0x303b
    out (c),a
    ld hl,(_send_from)
    ld bc,0x005b
    otir
    ret
__endasm;
}

static void frame(void)
{
    uint8_t old, n;
    const upload_t *u;

    if (slow) {
        part += 5;
        if (part < 6)
            return;
        part -= 6;
    }
    ++ticks;
    if (half) {
        half = 0;
        send_from = (const uint8_t *)places;
        sprites_send();
        return;
    }
    if (!ready) {
        if (late != 255)
            ++late;
        return;
    }
    old = ZXN_READ_MMU3();
    for (n = show.uploads, u = show.upload; n; --n, ++u) {
        ZXN_WRITE_MMU3(cast_page[u->picture >> 5]);
        send_from = WIN3 + ((uint16_t)(u->picture & 31) << 8);
        send_slot = u->slot;
        pattern_send();
    }
    ZXN_WRITE_MMU3(old);
    ZXN_NEXTREGA(REG_LAYER_2_RAM_PAGE, show.layer);
    ZXN_NEXTREGA(REG_PALETTE_CONTROL, show.palettes);
    send_from = (const uint8_t *)show.half;
    sprites_send();
    memcpy(places, show.full, sizeof places);
    half = 1;
    ready = 0;
}

void machine_start(void)
{
    memcpy(font, (const void *)0x3D00, sizeof font);
    memcpy(rom_start, (const void *)0x0000, sizeof rom_start);
    slow = sp_video_is_60hz();
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & 0xFFE0), frame);
}

void wait_taken(void)
{
    while (ready)
        intrinsic_halt();
}

void wait_ticks(uint8_t n)
{
    uint8_t from = ticks;

    while ((uint8_t)(ticks - from) < n)
        intrinsic_halt();
}

/* --- keys ------------------------------------------------------------------- */

uint8_t row_read(uint8_t row)
{
    return ~z80_inp((uint16_t)row << 8 | 0xFE) & 0x1F;
}

/* Of two that go against each other up and down, up counts. */
uint8_t keys_read(void)
{
    uint8_t k = 0, a;

    switch (control) {
    case 1:
        return z80_inp(0x001F) & 0x1F;
    case 2:                             /* 5 6 7 8 0 */
        a = row_read(0xEF);
        if (a & 0x01) k |= K_JUMP;
        if (row_read(0xF7) & 0x10) k |= K_LEFT;
        if (a & 0x04) k |= K_RIGHT;
        if (a & 0x08) k |= K_UP;
        else if (a & 0x10) k |= K_DOWN;
        return k;
    case 3:                             /* 6 7 8 9 0 */
        a = row_read(0xEF);
        if (a & 0x01) k |= K_JUMP;
        if (a & 0x10) k |= K_LEFT;
        if (a & 0x08) k |= K_RIGHT;
        if (a & 0x02) k |= K_UP;
        else if (a & 0x04) k |= K_DOWN;
        return k;
    }
    if (row_read(0x7F) & 0x01) k |= K_JUMP;     /* Q W P L SPACE */
    a = row_read(0xFB);
    if (a & 0x02) k |= K_RIGHT;
    else if (a & 0x01) k |= K_LEFT;
    if (row_read(0xDF) & 0x01) k |= K_UP;
    else if (row_read(0xBF) & 0x02) k |= K_DOWN;
    return k;
}

/* --- what the rules ask for ------------------------------------------------- */

uint8_t controls(void)
{
    return keys_read();
}

uint8_t flight_key(void)
{
    return row_read(0x7F) & 0x02;
}

uint8_t refresh(void) __naked __preserves_regs(b,c,d,e,h,iyl,iyh)
{
__asm
    ld a,r
    and 0x7f
    ld l,a
    ret
__endasm;
}

uint8_t orig_get(uint16_t at)
{
    at -= ORIG_FIRST;
    return sp_peek(at, DATA_MAIN);
}

void orig_copy(uint8_t *to, uint16_t at, uint16_t n)
{
    uint8_t old = ZXN_READ_MMU3();

    at -= ORIG_FIRST;
    while (n) {
        ZXN_WRITE_MMU3(DATA_MAIN + (uint8_t)(at >> 13));
        do
            *to++ = WIN3[at & 0x1FFF];
        while (--n && ++at & 0x1FFF);
    }
    ZXN_WRITE_MMU3(old);
}
