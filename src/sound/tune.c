/* Plays the original's tunes. docs/map.md, "The tunes", has the format.
 *
 * A tune is three rows of events of 2 bytes, one for each voice of the AY:
 * a note or a rest with its length, or a command with its argument. */
#include <string.h>
#include "sound/tune.h"

#ifdef HOST
extern const uint8_t *tune_data;
#define DATA(a) (tune_data + (a) - 0xC000)
#else
#define DATA(a) ((const uint8_t *)((a) - 0x8000))   /* pages 54 and 55 in MMU2 and MMU3 */
#endif
#define WORD(p) ((uint16_t)((p)[0] | (uint16_t)(p)[1] << 8))

#define TUNES  0xD0AD           /* 13 addresses */
#define NOTES  0xD6DF           /* the periods of the lowest octave */
#define SPEEDS 0xD72F           /* pairs: volume steps, ticks */

/* voice_t.how */
#define H_PHASE 0x03            /* 0 louder, 1 softer, 2 stays */
#define H_ODD   0x04
#define H_SLIDE 0x38            /* 1 to the last note, 3 up, others down */
#define H_TWO   0xC0            /* 0x80: an octave, others: the second note, in turn with the note */
/* voice_t.what */
#define W_GATE   0x03
#define W_NOISE  0x04
#define W_FOLLOW 0x08           /* the noise follows the note */
#define W_MUTE   0x10           /* no tone */
#define W_SHAPE  0x20           /* the volume is the AY's envelope */
#define W_TUNED  0x40           /* and its period follows the note */

typedef struct {
    const uint8_t *at;
    const uint8_t *loop[2];
    uint8_t loops[2];
    uint16_t period, other;
    uint8_t left;               /* ticks of the event */
    uint8_t how, what;
    uint8_t loudest, level, volume;
    uint8_t up, up_ticks, down, down_ticks, env_left;
    uint8_t wait, waits;        /* ticks before a note bends */
    uint8_t turn, turns, turned;
    uint8_t slide, drop, bend;
    uint8_t key, second;
    int8_t off;
    uint8_t gate, gate_ticks;
    uint8_t noise, shape, env_low, env_high;
} voice_t;

static voice_t voice[3];
static const uint8_t *row_end;
static uint8_t mixer;
uint8_t tune_on;

static uint16_t period_of(uint8_t n)
{
    uint16_t p;
    uint8_t octave = 0;

    while (n >= 12) {
        n -= 12;
        ++octave;
    }
    p = WORD(DATA(NOTES) + (n << 1));
    return p >> octave;
}

void tune_silence(void)
{
    ay(8, 0);
    ay(9, 0);
    ay(10, 0);
}

void tune_end(void)
{
    tune_on = 0;
}

void tune_start(uint8_t n)
{
    const uint8_t *p = DATA(WORD(DATA(TUNES) + (n << 1)));

    memset(voice, 0, sizeof voice);
    voice[0].at = p + 4;
    voice[1].at = row_end = p + 4 + WORD(p);
    voice[2].at = p + 4 + WORD(p + 2);
    tune_on = 1;
}

/* A loop starts here, or goes back while it has turns left. */
static void again(voice_t *v, uint8_t which, uint8_t n)
{
    if (v->loops[which])
        n = v->loops[which];
    v->loops[which] = --n;
    if (n)
        v->at = v->loop[which];
}

static void command(voice_t *v, uint8_t c, uint8_t n)
{
    const uint8_t *p;

    switch (c) {
    case 1:
        if (n & 0x80)
            v->loudest = n & 15;
        else
            voice[0].loudest = voice[1].loudest = voice[2].loudest = n & 15;
        break;
    case 2:
        p = DATA(SPEEDS) + ((n >> 4) << 1);
        v->up = p[0] & 15;
        v->up_ticks = p[1];
        p = DATA(SPEEDS) + ((n & 15) << 1);
        v->down = p[0] & 15;
        v->down_ticks = p[1] == 1 ? 1 : p[1] - 1;
        v->env_left = 1;
        break;
    case 3:
        v->what &= ~W_TUNED;
        if (n & 0x80)
            v->what |= W_TUNED | W_SHAPE;
        n &= 0x7F;
        if (!n) {
            v->what &= W_GATE;
            break;
        }
        v->what |= W_NOISE;
        if (n < 0x20) {
            v->noise = n;
            break;
        }
        v->what |= W_FOLLOW;
        if (n == 0x20)
            break;
        v->what |= W_MUTE;
        if (n & 0x40)
            v->noise = n & 0x2F;
        break;
    case 5:
        v->what &= ~W_GATE;
        v->gate_ticks = n;
        if (n)
            v->what |= 1;
        else
            v->gate &= 0x7F;
        break;
    case 6:
        v->turn = v->turns = n;
        break;
    case 8:
        v->how = (v->how & ~H_TWO) | (uint8_t)(n << 6);
        break;
    case 9:
        v->wait = n >> 1;
        break;
    case 10:
        v->level = n >> 4;
        break;
    case 11:
        v->bend = (uint8_t)~n >> 6;
        break;
    case 12:
        v->drop = n;
        break;
    case 13:
        v->slide = (n << 1) + 3;
        break;
    case 15:
        v->how = (v->how & ~H_SLIDE) | ((n & 7) << 3);
        break;
    case 16:
        again(v, 0, n);
        break;
    case 17:
        v->loop[0] = v->at;
        break;
    case 18:
        again(v, 1, n);
        break;
    case 19:
        v->loop[1] = v->at;
        break;
    case 20:
        v->key = n;
        break;
    case 21:
        v->shape = n;
        break;
    case 22:
        v->off = (int8_t)n;
        break;
    case 24:
        v->key += n;
        break;
    case 25:
        v->second = n;
        break;
    }
}

/* Reads events up to a note or a rest. 0 at the end of the first row. */
static uint8_t events(voice_t *v, uint8_t first)
{
    uint8_t c, n;

    while (!v->left) {
        v->gate = v->gate_ticks;
        c = v->at[0];
        n = v->at[1];
        if (c && c < 0x80)
            command(v, c, n);
        else {
            if (!c)
                v->period = 0;
            else {
                c &= 0x7F;
                if (v->second)
                    v->other = period_of(c + v->second);
                v->period = period_of(c + v->key);
            }
            if (n == 0xFF)              /* the note that a slide starts from or goes to */
                v->other = v->period;
            else {
                v->left = n >> 1;
                v->volume = 0;
                v->waits = v->wait;
                v->how &= ~H_PHASE;
                v->env_left = 1;
            }
        }
        v->at += 2;
        if (first && v->at >= row_end)
            return 0;
    }
    return 1;
}

static void loudness(voice_t *v)
{
    uint8_t phase = v->how & H_PHASE, a;

    if (phase > 1 || --v->env_left)
        return;
    if (!phase) {
        v->env_left = v->up_ticks;
        a = v->volume + v->up;
        if (a >= v->loudest) {
            ++v->how;
            a = v->loudest;
            v->env_left = 1;
        }
    } else {
        v->env_left = v->down_ticks;
        phase = v->level < v->loudest ? v->level : v->loudest;
        a = v->volume - v->down;
        if (v->volume < v->down || a < phase) {
            ++v->how;
            a = phase;
        }
    }
    v->volume = a;
}

static uint16_t slides(voice_t *v, uint8_t way, uint16_t p)
{
    if (way == 1) {
        if (p == v->other)
            return p;
        if (p < v->other) {
            p += v->slide;
            if (p >= v->other)
                p = v->other;
        } else {
            way = p < v->slide;
            p -= v->slide;
            if (p < v->other && !way)
                p = v->other;
        }
    } else if (way == 3)
        p -= v->slide;
    else
        p += v->slide;
    v->period = p;
    return p;
}

static void voice_tick(uint8_t n)
{
    voice_t *v = &voice[n];
    uint16_t p, q;
    uint8_t a, bit = 1 << n;

    if (!events(v, !n)) {
        tune_on = 0;
        tune_silence();
        return;
    }
    --v->left;
    if (v->waits)
        --v->waits;
    else if (v->turns)
        --v->turns;
    else {
        v->turns = v->turn;
        ++v->turned;
    }
    loudness(v);

    v->period += (uint16_t)v->drop << 8;
    p = v->period;
    a = (v->how & H_SLIDE) >> 3;
    if (a && !v->waits)
        p = slides(v, a, p);
    a = v->how & H_TWO;
    if (a) {
        if (!v->turns)
            v->how ^= H_ODD;
        if (v->how & H_ODD)
            p = a == 0x80 ? p >> 1 : v->other;
    }
    if (!v->waits && !v->turns && (v->turned & 1)) {
        a = (uint8_t)p;
        a = v->turned & 2 ? a + v->bend : a - v->bend;
        p = (p & 0xFF00) | a;
    }
    if ((v->what & W_GATE) == 1) {
        if (!(v->gate & 0x7F))
            v->gate = (v->gate ^ 0x80) | v->gate_ticks;
        --v->gate;
    }

    mixer = (mixer & ~bit) | bit << 3;
    if (!(v->gate & 0x80)) {
        if (!v->period)
            v->volume = 0;
        if ((v->what & W_NOISE) && v->period)
            mixer &= ~(bit << 3);
        if (v->what & W_FOLLOW)
            v->noise = (uint8_t)(p >> 6);
        if (v->what & W_MUTE)
            mixer |= bit;
        if (v->what & W_SHAPE)
            v->volume = 0x10;
        if (v->what & W_TUNED) {
            q = ((uint16_t)(uint8_t)p << 8 | p >> 8) >> 5;
            v->env_low = q >> 8;
            v->env_high = (uint8_t)q;
        }
    }

    p += v->off;
    ay(n << 1, (uint8_t)p);
    ay((n << 1) + 1, p >> 8);
    ay(8 + n, v->volume);
    if (v->what & W_NOISE)
        ay(6, v->noise);
    if (v->what & W_TUNED) {
        ay(11, v->env_low);
        ay(12, v->env_high);
        if ((v->what & W_GATE) && !(v->gate & 0x80))
            ay(13, v->shape);
    }
    ay(7, mixer);
}

void tune_tick(void)
{
    if (!tune_on)
        return;
    voice_tick(0);
    voice_tick(1);
    voice_tick(2);
}
