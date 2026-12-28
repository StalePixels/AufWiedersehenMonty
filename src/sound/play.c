/* What is heard: the speaker, the sampled voices and the tunes.
 *
 * The original stops for each sound of the speaker, and for a voice. So does this program:
 * the CPU goes to 3.5 MHz, and the loops in speaker.asm have the original's times. */
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "game.h"
#include "sound/tune.h"

void speaker_pulses(uint8_t wait, uint8_t n) __z88dk_callee;
void speaker_noise(uint8_t kind) __z88dk_fastcall;
void voice_play(const uint8_t *from, uint16_t n, uint8_t wait) __z88dk_callee;

uint8_t anthems, tune_loops;
static uint8_t room_tune;       /* the tune of the last room that has one */

#define SOUNDS 8
static uint8_t queue[SOUNDS][2], queued, voiced;

/* Where the tunes of the rooms are in the data of the tunes, 0 for a room with none. */
#define ROOM_TUNES 0xD7ED

void ay(uint8_t reg, uint8_t value)
{
    z80_outp(0xFFFD, reg);
    z80_outp(0xBFFD, value);
}

static void tunes_in(void)
{
    ZXN_WRITE_MMU2(DATA_TUNES);
    ZXN_WRITE_MMU3(DATA_TUNES + 1);
}

void tune(uint8_t which)
{
    if (!which && anthems)
        return;
    tunes_in();
    tune_start(which);
}

void tune_room(uint8_t room)
{
    uint8_t n;

    if (!anthems)
        return;
    if (room == ROOM_TITLE) {
        room_tune = 0;
        return;
    }
    tunes_in();
    n = ((const uint8_t *)(ROOM_TUNES - 0x8000))[room];
    if (n && n != room_tune) {
        room_tune = n;
        tune_start(n);
    }
}

void tune_off(void)
{
    if (st.room != ROOM_FLIGHT)
        tune_end();
    tune_silence();
}

void sound(uint8_t which, uint8_t with)
{
    if (queued == SOUNDS)
        return;
    queue[queued][0] = which;
    queue[queued][1] = with;
    ++queued;
}

void voice(uint8_t which)
{
    voiced = which + 1;
}

void sound_off(void)
{
    queued = voiced = 0;
    tune_silence();
}

static void play(uint8_t which, uint8_t with)
{
    static uint8_t click;
    uint8_t n;

    switch (which) {
    case S_CLICK:
        click ^= 1;
        speaker_pulses(click ? 75 : 20, 5);
        break;
    case S_NOTE:                        /* the faster he moves, the lower */
        if (with & 0x80)
            with = -with;
        speaker_pulses((with + 1) << 2, 10);
        break;
    case S_SLIDE:
        speaker_pulses((~with & 7) << 3, 5);
        break;
    case S_SPRING:
        for (n = 170; n != 220; n += 10)
            speaker_pulses(n, 1);
        break;
    case S_BURN:
        speaker_pulses(rom_start[with], 3);
        break;
    default:
        speaker_noise(which);
    }
}

/* The four voices: a place in a page, a length, and how slow. */
static const struct {
    uint8_t page;
    uint16_t at, n;
    uint8_t wait;
} voices[4] = {
    { PAGE_VOICE_A, 0x40BB, 0x0E00, 6 },
    { PAGE_VOICE_A, 0x4EBB, 0x0CE8, 13 },
    { PAGE_VOICE_B, 0x40CE, 0x0800, 6 },
    { PAGE_VOICE_B, 0x48CE, 0x07C0, 6 }
};

void sound_pass(void)
{
    uint8_t n;

    if (queued | voiced) {
        intrinsic_di();
        ZXN_NEXTREG(REG_TURBO_MODE, 0x00);
        if (voiced) {
            n = voiced - 1;
            ay(0, 0);
            ay(1, 0);
            ay(7, 0x3E);
            ZXN_WRITE_MMU2(voices[n].page);
            voice_play((const uint8_t *)voices[n].at, voices[n].n, voices[n].wait);
            tune_silence();
            voiced = 0;
        }
        for (n = 0; n != queued; ++n)
            play(queue[n][0], queue[n][1]);
        queued = 0;
        ZXN_NEXTREG(REG_TURBO_MODE, 0x03);
        intrinsic_ei();
    }
    if (st.room == ROOM_FLIGHT)
        return;
    tunes_in();
    if (tune_on)
        tune_tick();
    else if (tune_loops)
        tune_start(0);
}
