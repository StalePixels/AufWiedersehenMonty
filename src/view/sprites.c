/* Everybody and every item, as hardware sprites. The lowest number is in front. */
#include <string.h>

#include "view.h"

#define S_ITEMS 5
#define S_SLOTS 9
#define S_LIVES 13

/* Patterns: two for each thing, one that shows and one for the next picture, then one for
 * each item and slot, and three for the lives. */
#define P_ITEMS 10
#define P_SLOTS 14
#define P_LIFE_LEFT  PATTERNS
#define P_LIFE_RIGHT 19
#define P_LIFE_TWO   20

#define EMPTY 0xDF
#define VISIBLE 0x80
#define MIRROR  0x08

static uint8_t fresh;

static void upload(uint8_t slot, uint8_t picture)
{
    upload_t *u;

    if (show.uploads == UPLOADS)
        return;
    u = &show.upload[show.uploads++];
    u->slot = slot;
    u->picture = picture;
}

void sprites_new(void)
{
    fresh = 1;
}

static void place(sprite_t *s, uint8_t x, uint8_t y, uint8_t flags, uint8_t pattern)
{
    uint16_t to = x + 32;

    s->x = (uint8_t)to;
    s->y = y + 32;
    s->flags = flags | (uint8_t)(to >> 8);
    s->pattern = pattern | VISIBLE | 0x40;
    s->high = 0;
}

static uint8_t between(uint8_t a, uint8_t b)
{
    uint8_t d = a > b ? a - b : b - a;

    return d > 12 ? b : (uint8_t)(((uint16_t)a + b) >> 1);
}

static void things(void)
{
    const thing_t *t = st.things;
    uint8_t n, s, p, flags;

    for (n = 0; n != THINGS; ++n, ++t) {
        s = THINGS - 1 - n;             /* Monty is behind the others */
        if (t->picture == EMPTY || !t->colour) {
            show.half[s].pattern = show.full[s].pattern = 0x40;
            continue;
        }
        p = (n << 1) + odd[n];
        if (had[p] != t->picture) {
            odd[n] ^= 1;
            p ^= 1;
            if (had[p] != t->picture) {
                had[p] = t->picture;
                upload(p, t->picture);
            }
        }
        flags = t->step & 0x80 ? 0 : MIRROR;
        if (fresh || show.full[s].pattern == 0x40) {
            last_x[n] = t->x;
            last_y[n] = t->y;
        }
        place(&show.half[s], between(last_x[n], t->x), between(last_y[n], t->y), flags, p);
        place(&show.full[s], t->x, t->y, flags, p);
        last_x[n] = t->x;
        last_y[n] = t->y;
    }
    fresh = 0;
}

static void one(uint8_t s, uint8_t pattern, uint8_t picture, uint8_t x, uint8_t y)
{
    if (picture == EMPTY)
        show.full[s].pattern = 0x40;
    else {
        if (had[pattern] != picture) {
            had[pattern] = picture;
            upload(pattern, picture);
        }
        place(&show.full[s], x, y, 0, pattern);
    }
    show.half[s] = show.full[s];
}

void sprites_pass(void)
{
    uint8_t n, lives = 0;

    show.uploads = 0;
    things();
    for (n = 0; n != SLOTS; ++n) {
        one(S_ITEMS + n, P_ITEMS + n, st.item[n] == NONE ? EMPTY : 0xE0 + st.item[n], st.item_col[n] << 3, st.item_row[n] << 3);
        one(S_SLOTS + n, P_SLOTS + n, st.slot[n] == NONE ? EMPTY : 0xE0 + st.slot[n], slot_x[n], 160);
    }
    if (st.room != ROOM_TITLE && st.lives & 0x80)
        lives = st.lives & 0x7F;
    for (n = 0; n != 6; ++n) {
        if (n < lives)
            place(&show.full[S_LIVES + n], life_x[n], 176, 0, lives > 6 + n ? P_LIFE_TWO : n < 3 ? P_LIFE_LEFT : P_LIFE_RIGHT);
        else
            show.full[S_LIVES + n].pattern = 0x40;
        show.half[S_LIVES + n] = show.full[S_LIVES + n];
    }
}

void sprites_start(void)
{
    uint8_t n;
    pic_t p;

    for (n = 0; n != 8; ++n) {
        pic_get(PIC_CAST_P0 + n, &p);
        cast_page[n] = p.page;
    }
    memset(had, EMPTY, PATTERNS);
    show.uploads = 0;
    upload(P_LIFE_LEFT, 0x10);
    upload(P_LIFE_RIGHT, 0x00);
    upload(P_LIFE_TWO, 0xF6);
    for (n = 0; n != SPRITES; ++n)
        show.half[n].pattern = show.full[n].pattern = 0x40;
}
