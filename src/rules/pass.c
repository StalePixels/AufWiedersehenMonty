/* One pass of the game: the order of the work, the items, the crusher, the places
 * with a rule of their own, scores and lives. */
#include <stddef.h>
#include <string.h>
#include "rules/inside.h"

#define CHANCE_BYTES 0x8460     /* 256 bytes of the original that it stirs in */
#define RIDES        0x977C     /* where a flight goes from each room, 0xFF for nowhere */
#define FLYERS       0xA46F     /* the five things of the flight, 13 bytes each */

uint8_t chance(void)
{
    uint16_t at;

    st.seed += (st.seed << 8) + 0x29;
    at = CHANCE_BYTES + (uint8_t)st.seed;
    return refresh() ^ (uint8_t)at ^ *ORIG(at);
}

/* --- scores ----------------------------------------------------------------- */

static void add(uint8_t *to, uint8_t n)
{
    uint8_t d[3], i, *p;

    d[2] = n / 100;
    n %= 100;
    d[1] = n / 10;
    d[0] = n % 10;
    for (i = 0; i != 3; ++i, ++to) {
        *to += d[i];
        if (*to < 10)
            continue;
        *to -= 10;
        for (p = to + 1; ++*p == 10; ++p)
            *p = 0;
    }
}

void score_add(uint8_t n)
{
    add(st.score, n);
}

void money_add(uint8_t n)
{
    add(st.money, n);
}

void money_times(uint8_t n)
{
    for (; n; --n)
        add(st.money, 100);
}

static void high_set(void)
{
    uint8_t n = 8;

    while (n--) {
        if (st.score[n] < st.high[n])
            return;
        if (st.score[n] > st.high[n]) {
            memcpy(st.high, st.score, 8);
            return;
        }
    }
}

/* --- items ------------------------------------------------------------------ */

/* Takes an item out of what Monty carries. 0 when he has none. */
uint8_t item_use(uint8_t item)
{
    uint8_t n;

    for (n = 0; n != SLOTS; ++n)
        if (st.slot[n] == item) {
            st.slot[n] = NONE;
            return 1;
        }
    return 0;
}

void item_give(uint8_t item)
{
    uint8_t n;

    for (n = 0; n != SLOTS; ++n)
        if (st.slot[n] == NONE) {
            st.slot[n] = item;
            return;
        }
}

static uint8_t mix_new(uint8_t bits)
{
    uint8_t v;

    do
        v = chance() & bits;
    while (!v);
    return v;
}

/* What an item does. 0 when Monty cannot take it. */
static uint8_t item_acts(uint8_t item)
{
    uint8_t n;

    switch (item) {
    case 0x01:                          /* a gun */
        score_add(75);
        break;
    case 0x02:                          /* a Eurocheque */
        score_add(35);
        ++st.done;
        money_add(50);
        break;
    case 0x08:                          /* a drink */
        ++st.done;
        st.mode = M_DRUNK;
        score_add(191);
        tune(6);
        break;
    case 0x09:                          /* a chilli: the controls are mixed */
        st.mix = mix_new(0x1F);
        st.mixed = 255;
        for (n = 6; n; --n)
            score_add(173);
        break;
    case 0x10:
        st.mix = mix_new(0x0F);
        st.mixed = 170;
        for (n = 4; n; --n)
            score_add(103);
        break;
    case 0x0D:                          /* a life */
    case 0x11:
    case 0x1B:
        ++st.lives;
        break;
    case 0x0F:                          /* a vest: somebody is glad */
        st.things[3].picture = 0xA3;
        break;
    case 0x12:
        break;
    case 0x15:
        if (st.room == 2) {             /* a racket at the wrong place */
            st.mode = M_BURNT;
            break;
        }
        ++st.done;
        score_add(177);
        break;
    case 0x0E:
    case 0x14:
    case 0x17:
    case 0x18:
    case 0x19:
        ++st.done;
        money_add(item << 3);
        break;
    case 0x06:
    case 0x1A:
    case 0x1C:
    case 0x1D:
    case 0x1E:
    case 0x1F:
        ++st.done;
        score_add(item << 2);
        break;
    default:                            /* something to carry */
        for (n = 0; n != SLOTS; ++n)
            if (st.slot[n] == NONE) {
                st.slot[n] = item;
                return 1;
            }
        return 0;
    }
    return 1;
}

static void item_meet(void)
{
    uint8_t n;
    uint16_t at;

    spot(monty.x + 2, monty.y + 2);
    n = spot_code - C_ITEM;
    if (n > 12 || n & 3)
        return;
    n >>= 2;
    at = spot_at;
    if (!item_acts(st.item[n]))
        return;
    st.item[n] = NONE;
    taken[st.item_at[n]] = 1;
    cells[at] = cells[at + 1] = cells[at + COLUMNS] = cells[at + COLUMNS + 1] = 0;
}

/* --- the crusher ------------------------------------------------------------ */

static void crusher_cells(uint8_t rows, uint8_t c)
{
    uint8_t *p = cells + st.crush_at;

    for (; rows; --rows, p += COLUMNS) {
        p[0] = c;
        p[1] = c ? c + 1 : 0;
        p[2] = c ? c + 2 : 0;
    }
}

/* crush is how far it is down, in halves of a cell. Bit 7: it goes up. */
static void crusher_pass(void)
{
    uint8_t n;

    if (!st.crush_on)
        return;
    if (st.crush_wait != 1)
        --st.crush_wait;
    else {
        crusher_cells(st.crush_max >> 1, 0);
        if (st.crush & 0x80) {
            if (!(--st.crush & 0x80)) {
                st.crush = 0;
                st.crush_wait = (chance() & 0x7F) + 1;
            }
        } else if (++st.crush > st.crush_max) {
            st.crush |= 0x80;
            sound(S_CRUSH, 0);
        }
    }
    n = (st.crush & 0x7F) >> 1;
    if (st.crush & 0x80) {
        if (n)
            crusher_cells(n - 1, C_PISTON);
    } else
        crusher_cells(n ? n : 1, C_PISTON);
}

static void crusher_hits(void)
{
    uint8_t x, y;

    if (!st.crush_on || st.crush & 0x80)
        return;
    x = ((uint8_t)st.crush_at & 31) << 3;
    if ((uint8_t)(x - monty.x + 18) >= 30)
        return;
    y = (uint8_t)(st.crush_at >> 2);
    y += (st.crush < 2 ? st.crush : st.crush - 2) << 2;
    if ((uint8_t)(y - monty.y + 2) < 12)
        player_hit();
}

/* --- the flight ------------------------------------------------------------- */

#define PATHS 0x9A61            /* 4 addresses of paths: a start, then steps of 3 bytes */

static uint8_t flight_begins(void)
{
    const uint8_t *p;
    thing_t *t = &st.things[1];
    uint8_t n, to;

    for (n = THINGS - 1; ; ++t) {
        if (ABS(monty.x, t->x) < 12 && ABS(monty.y, t->y) < 12 && (t->picture == 0xD0 || t->picture == 0xD1))
            break;
        if (!--n)
            return 0;
    }
    if (st.mode == M_BURNT || st.mode == M_HIT || st.mode == M_DRUNK || !flight_key() || !item_use(0))
        return 0;
    /* Fault: where no flight goes, the ticket is lost. */
    to = *ORIG(RIDES + st.room);
    if (to == NONE)
        return 0;
    st.flight_to = to;
    st.flight_from = st.room;
    st.room = ROOM_FLIGHT;
    room_enter();
    p = ORIG(FLYERS);
    for (n = 0, t = st.things; n != THINGS; ++n, ++t, p += 13) {
        t->x = p[0];
        t->y = p[1];
        t->colour = p[2];
        t->picture = p[7];
        t->kind = p[8];
        t->step = p[9];
        t->count = p[10];
        t->limit = p[11];
        t->base = p[12];
    }
    st.path_passes = 0;
    st.path = 0;
    st.path_at = 0;
    st.flight_lost = 0;
    st.ours_left = 60;
    st.flight = 900;
    return 1;
}

/* The land goes by: 8 rows go a cell to the left, the upper and the lower in turn. */
static void land_goes(void)
{
    uint8_t *p = cells + 3 * COLUMNS, r, first;

    if (st.waiting)
        p += 4 * COLUMNS;
    for (r = 8; r; --r, p += COLUMNS) {
        first = p[0];
        memmove(p, p + 1, COLUMNS - 1);
        p[COLUMNS - 1] = first;
    }
}

static void plane_goes(void)
{
    uint8_t k = controls(), v;

    if (st.mixed) {
        --st.mixed;
        k ^= st.mix;
    }
    st.stick = k;
    if (k & K_RIGHT) {
        v = st.plane_x + 3;
        if (v < 0x80) st.plane_x = v;
    }
    if (k & K_LEFT) {
        v = st.plane_x - 2;
        if (v >= 10) st.plane_x = v;
    }
    if (k & K_UP) {
        v = st.plane_y - 2;
        if (v >= 8) st.plane_y = v;
    }
    if (k & K_DOWN) {
        v = st.plane_y + 2;
        if (v < 0x78) st.plane_y = v;
    }
    if (!(k & 3)) {
        v = st.plane_x - 1;
        if (v >= 10) st.plane_x = v;
    }
    monty.x = st.plane_x;
    monty.y = st.plane_y;
    st.things[1].x = monty.x + 16;
    st.things[1].y = monty.y;
    st.toggle ^= 1;
    if (st.toggle) {
        st.step_count = (st.step_count + 1) & 3;
        st.step = st.step_count == 3 ? 1 : st.step_count;
    }
    monty.picture = 0x9D + st.step;
    st.things[1].picture = 0xA0 + st.step;
}

/* path_at is 0 when the enemy needs a new path. */
static void enemy_goes(void)
{
    const uint8_t *p;
    uint8_t x, y, by;

    if (!st.path_at) {
        st.theirs_left = 20;
        p = ORIG(PATHS + ((chance() & 3) << 1));
        st.path_at = p[0] | (uint16_t)p[1] << 8;
        p = ORIG(st.path_at);
        st.enemy_x = p[0];
        st.enemy_y = p[1];
        st.path_at += 2;
        st.path = 0;
    }
    if (!st.path) {
        p = ORIG(st.path_at);
        st.path = p[0];
        if (!st.path) {
            st.path_at = 0;
            return;
        }
        st.path_by = p[1];
        st.path_passes = p[2];
        st.path_at += 3;
    }
    x = st.enemy_x;
    y = st.enemy_y;
    by = st.path_by;
    if (st.path != 4)
        x += by;
    if (st.path == 1)
        y += by;
    else if (st.path != 2)
        y -= by;
    if ((uint8_t)(x - 8) < 0xD7)
        st.enemy_x = x;
    if (y < 0x78)
        st.enemy_y = y;
    if (!--st.path_passes)
        st.path = 0;
}

static void enemy_shows(void)
{
    thing_t *t = &st.things[2];
    uint8_t n = 0;

    if (st.blast == 3) {
        st.path_at = 0;
        st.blast = 0;
        return;
    }
    if (st.blast) {
        t[0].picture = 0xDA + (st.blast << 1);
        t[1].picture = t[0].picture - 1;
        ++st.blast;
        do
            chance();               /* the noise of the original takes 256 */
        while (++n);
        sound(S_BLAST, 0);
    } else {
        t[0].picture = 0xA8 + st.step;
        t[1].picture = 0xAB + st.step;
    }
    t[0].x = st.enemy_x;
    t[1].x = st.enemy_x + 16;
    t[0].y = t[1].y = st.enemy_y;
}

/* Each shoots when the other is just in front of it. */
static void shots(void)
{
    uint8_t d;

    if (st.blast)
        return;
    if (ABS(st.plane_y, st.enemy_y) >= 12)
        return;
    d = st.plane_x + 30;
    if (ABS(d, st.enemy_x) < 4) {
        sound(S_SHOT, 0);
        if (!--st.theirs_left) {
            st.blast = 1;
            score_add(100);
        }
        return;
    }
    d = st.enemy_x + 30;
    if (ABS(d, st.plane_x) < 4) {
        sound(S_SHOT, 0);
        if (!--st.ours_left)
            st.flight_lost = 1;
    }
}

static void flight_step(void)
{
    st.waiting ^= 0xFF;
    land_goes();
    plane_goes();
    enemy_goes();
    enemy_shows();
    shots();
    sound(S_ENGINE, st.plane_y);
}

/* He lands at the other place, or loses a life and is back. */
static void flight_ends(void)
{
    thing_t *t = &st.things[1];
    uint8_t n;

    st.room = st.flight_to;
    if (st.flight_lost) {
        st.room = st.flight_from;
        st.dead = 1;
    }
    room_enter();
    for (n = THINGS - 1; n; --n, ++t)
        if (t->picture == 0xD0) {
            monty.x = st.from_x = t->x;
            monty.y = st.from_y = t->y;
            return;
        }
}

/* --- places ----------------------------------------------------------------- */

static void places(void)
{
    switch (st.room) {
    case 0x1B:                          /* the car on the mountain */
        if (!st.touching)
            return;
        if (item_use(0x05))
            st.riding = 1;
        st.mode = M_RIDE;
        st.things[4].picture = 0xDF;
        monty.x = st.things[4].x;
        monty.y = st.things[4].y;
        monty.picture = 0x81;
        break;
    case 0x1C:                          /* without the ticket he falls out of it */
        if (monty.x < 0x80)
            st.waiting = 0;
        else if (st.mode == M_RIDE && !st.riding)
            st.mode = M_DROP;
        break;
    case 0x1D:
        if (st.mode == M_RIDE) {
            monty.x = 0x18;
            monty.y = 0x20;
            st.mode = M_WALK;
        }
        break;
    }
}

/* --- the pass --------------------------------------------------------------- */

static void ends(void)
{
    if (st.done != st.done_seen) {
        st.done_seen = st.done;
        if ((st.done == ISLAND_1 || st.done == ISLAND_2 || st.done == ISLAND_3) && st.lives != 0x8C)
            ++st.lives;
    }
    if (st.won) {
        st.over = 1;
        high_set();
        return;
    }
    if (!st.dead)
        return;
    st.dead = st.climb = 0;
    monty.x = st.from_x;
    monty.y = st.from_y;
    st.mode = st.from_mode;
    st.timer = st.from_timer;
    if (!(--st.lives & 0x80)) {
        st.over = 1;
        high_set();
    }
}

static void begins(void)
{
    uint8_t n;

    if (st.entered) {
        n = chance() & 15;
        if (n < 4)
            voice(n);
    }
    st.entered = 0;
    things_pass();
    player_pass();
    if (flight_begins())
        flight_step();
    else
        crusher_pass();
    if (!st.flight)
        crusher_hits();
}

void rules_pass(void)
{
    if (st.flight) {
        if (--st.flight) {
            flight_step();
            return;
        }
        flight_ends();
        crusher_pass();
        crusher_hits();
        return;
    }
    item_meet();
    things_touch();
    places();
    ends();
    if (st.over)
        return;
    begins();
}

void rules_new(void)
{
    memset(&st, 0, offsetof(state_t, high));
    memset(taken, 0, ITEMS);
    memset(st.slot, NONE, SLOTS);
    monty.x = st.from_x = 0x80;
    monty.y = st.from_y = 0x68;
    st.room = 0x48;
    st.lives = 0x86;
    room_enter();
    st.entered = 0;
    begins();
}

/* Two of him, face to face. He stands for 767 passes, then he dances. */
void rules_title(void)
{
    memset(st.things, 0, sizeof st.things);
    memset(st.slot, NONE, SLOTS);
    st.flight = 767;
    st.timer = 0;
    st.mode = M_JUMP;
    monty.x = 0x40;
    monty.y = 0x10;
    st.room = ROOM_TITLE;
    room_enter();
    st.entered = 0;
    monty.colour = st.things[1].colour = 0x47;
}

void rules_title_pass(void)
{
    thing_t *t = &st.things[1];

    if (st.flight != 1)
        --st.flight;
    if (st.flight == 1) {
        st.mode = M_DRUNK;
        player_pass();
    }
    t->x = 0xEF - monty.x;
    t->y = monty.y;
    t->picture = monty.picture;
    t->step = monty.step ^ 0x80;
}
