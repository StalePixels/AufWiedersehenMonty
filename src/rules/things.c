/* The others: how they move, and what a touch does. */
#include "rules/inside.h"

#define HOP     0xAACD          /* 16 signed steps */
#define SCRIPTS 0xAC5E          /* addresses of rows of pictures, which end with 0xFE or 0xDF */
#define LEAP    0xABE9          /* 16 signed steps */
#define GONE    0xDF            /* the empty picture */

static void turn(thing_t *t)
{
    t->step = -t->step;
}

static void walks(thing_t *t)
{
    t->picture = t->base + st.beat_frame;
}

/* Kinds 1, 2 and 12 can have a walk of 3 pictures, of 2, or none. */
static void looks(thing_t *t)
{
    uint8_t how = t->limit & 0xC0;

    if (how == 0x40)
        t->picture = t->base + st.beat_two;
    else if (how)
        walks(t);
}

static uint8_t goes(thing_t *t)
{
    t->x += t->step;
    walks(t);
    return --t->count;
}

static void turns_at_end(thing_t *t)
{
    if (--t->count)
        return;
    t->count = t->limit & 0x3F;
    turn(t);
}

/* The next picture of a row. */
static void acts(thing_t *t)
{
    const uint8_t *row = ORIG(ORIG16(SCRIPTS + ((t->limit & 15) << 1)));
    uint8_t p;

    if (!st.beat)
        return;
    for (;;) {
        p = row[t->count++];
        t->picture = p;
        if (p != 0xFE)
            break;
        t->count = 0;
    }
    if (p == GONE)
        t->kind = 0;
}

static void hops(thing_t *t)
{
    uint8_t n;

    t->x += t->step;
    if (++t->count == t->limit) {
        turn(t);
        t->count = 0;
    }
    n = t->count;
    if (!(t->limit & 0x20))
        n += 8;
    t->y += *ORIG(HOP + (n & 15));
    walks(t);
}

static void swings(thing_t *t)
{
    uint8_t by;

    t->y += t->step;
    t->count = (t->count + 1) & 15;
    if (!t->count)
        turn(t);
    by = *ORIG(HOP + t->count);
    t->x += t->step < 0 ? -by : by;
    walks(t);
}

static void leaps(thing_t *t)
{
    uint8_t n = ++t->count;

    if (n == 16)
        n = t->kind = 0;
    t->y += *ORIG(LEAP + n);
}

static void leaves(thing_t *t)
{
    if (goes(t))
        return;
    t->kind = 0;
    t->picture = GONE;
}

static void acts_and_leaves(thing_t *t)
{
    acts(t);
    if (t->kind)
        return;
    t->picture = t->base;
    turn(t);
    t->count = 30;
    t->kind = 17;
    leaves(t);
}

/* It lets the next thing go. */
static void drops(thing_t *t)
{
    acts(t);
    if (t->kind)
        return;
    t->picture = t->base;
    t[1].x = refresh() & 1 ? 0xC8 : 0x28;
    t[1].kind = 11;
    t[1].picture = t[1].base;
}

static void throws(thing_t *t)
{
    acts(t);
    if (t->kind)
        return;
    t->picture = t->base;
    if (refresh() & 8) {
        t->kind = 10;
        t->limit = 3;
        t->count = 0;
        acts(t);
        return;
    }
    t[1].kind = 12;
    t[1].picture = t[1].base;
    t[1].x = t->x;
    t[1].y = t->y;
}

static void moves(thing_t *t)
{
    switch (t->kind) {
    case 1:
        looks(t);
        t->x += t->step;
        turns_at_end(t);
        break;
    case 2:
        looks(t);
        t->y += t->step;
        turns_at_end(t);
        break;
    case 3:
        hops(t);
        break;
    case 4:
        swings(t);
        break;
    case 5:
        if (!goes(t))
            t->kind = 10;
        break;
    case 6:
        if (goes(t))
            break;
        t->kind = 13;
        /* and starts at once */
    case 13:
        acts_and_leaves(t);
        break;
    case 7:
        if (goes(t))
            break;
        t->kind = 14;
        /* and starts at once */
    case 14:
        drops(t);
        break;
    case 8:
        t[1].picture = GONE;
        if (goes(t))
            break;
        t->kind = 15;
        /* and starts at once */
    case 15:
        throws(t);
        break;
    case 10:
        acts(t);
        break;
    case 11:
        if (--t->count)
            break;
        t->kind = 16;
        /* and starts at once */
    case 16:
        leaps(t);
        break;
    case 12:
        looks(t);
        t->x += t->step;
        if (t->x >= 0xF0) {
            t->kind = 0;
            t->picture = GONE;
        }
        break;
    case 17:
        leaves(t);
        break;
    }
}

/* What a touch of thing t does. 0 to go on with the next thing. */
static uint8_t touch(thing_t *t)
{
    uint8_t p = t->picture;

    if (p == GONE || p == 0xD0 || p == 0xD1)
        return 1;
    if (p == 0x80) {                            /* the car */
        st.touching = 1;
        return 1;
    }
    if (p >= 0x55 && p < 0x58) {                /* wants the football shirts */
        if (!item_use(0x13))
            return 0;
        ++st.done;
        money_times(6);
        return 1;
    }
    if (p == 0x1C) {                            /* the toll */
        if (item_use(0x03)) {
            st.paid = 1;
            ++st.done;
            money_times(37);
        } else if (!st.paid)
            st.mode = M_ARREST;
        return 1;
    }
    if ((p == 0x58 || p == 0x59) && st.room == 5 && item_use(0x0A)) {
        t->picture = GONE;
        t->kind = 0;
        item_give(0x13);
        ++st.done;
        money_times(3);
        return 1;
    }
    player_hit();
    return 1;
}

void things_touch(void)
{
    thing_t *t = &st.things[1];
    uint8_t n;

    if (st.entered)
        return;
    st.touching = 0;
    for (n = THINGS - 1; n; --n, ++t)
        if (ABS(t->x, monty.x) < 12 && ABS(t->y, monty.y) < 12 && touch(t))
            return;
}

void things_pass(void)
{
    uint8_t n;

    st.beat ^= 1;
    if (st.beat) {
        st.beat_count = (st.beat_count + 1) & 3;
        st.beat_frame = st.beat_count == 3 ? 1 : st.beat_count;
        st.beat_two ^= 1;
    }
    for (n = 1; n != THINGS; ++n)
        moves(&st.things[n]);
}
