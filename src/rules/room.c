/* The rooms: their cells, their things, and the items that lie in them. */
#include "rules/inside.h"

#define ROOMS      0xBC00       /* one after the other. A 0 ends each */
#define ROOM_TITLES 0xF366
#define THING_ROWS 0xAD9A       /* 16 bytes for each room */
#define COLOURS    0xFC00       /* 4 attributes for each room */
#define CRUSHERS   0xBA37       /* 11 of 4 bytes */

uint8_t spot_code, spot_tile;
uint16_t spot_at;

static uint8_t row_data[256];

uint8_t spot(uint8_t x, uint8_t y)
{
    uint8_t c, t;

    spot_at = (uint16_t)(y & 0xF8) << 2 | x >> 3;
    if (spot_at >= CELLS)
        c = spot_at == CELLS ? C_EDGE : 0;
    else
        c = cells[spot_at];
    spot_code = t = 0;
    if (c >= 16)
        spot_code = c;
    else if (c) {
        t = room_tile[c - 1];
        if (t >= 0xB0 && t < 0xB4)      /* the zip line is only a picture */
            t = 0;
    }
    spot_tile = t;
    return t;
}

void rules_load(void)
{
    uint8_t n;
    uint16_t at = ROOMS;

    for (n = 0; n != ROOMS_ALL; ++n) {
        room_at[n] = at;
        while (orig_get(at++))
            ;
    }
    st.spin = 5;
    st.plane_x = st.plane_y = st.enemy_x = st.enemy_y = 0x32;
}

static void things_set(void)
{
    const uint8_t *p = ORIG(THING_ROWS + ((uint16_t)st.room << 4));
    thing_t *t = &st.things[1];
    uint8_t n, a;

    for (n = 0; n != 4; ++n, ++t) {
        a = *p++;
        t->x = a & 0xF0;
        t->y = a << 4;
        t->y >>= 1;
        a = *p++;
        t->kind = a & 15;
        t->step = (a >> 4) & 7;
        if (a & 0x80)
            t->step = -t->step;
        t->limit = *p++;
        t->base = t->picture = *p++;
        t->count = 0;
        if (t->kind < 3)
            t->count = t->limit & 0x3F;
        else if (t->kind >= 5 && t->kind < 10)
            t->count = 30;
        else if (t->kind == 11)
            t->count = t->limit;
        t->colour = st.room == ROOM_FLIGHT ? 0x4F : orig_get(COLOURS + ((uint16_t)st.room << 2) + n);
    }
    monty.colour = st.room == ROOM_FLIGHT ? 0x4F : 7;
}

/* Rows go left to right and right to left in turn, in runs. */
static void cells_set(void)
{
    const uint8_t *p = row_data;
    uint8_t x = 0, y = 0, left = 0, tile = 0, n;
    uint8_t *row = cells;

    for (n = 0; n != 15; ++n)
        room_tile[n] = *p++;
    for (n = 0; n != 15; ++n)
        room_colour[n] = *p++;
    for (;;) {
        if (!left) {
            left = *p & 15;
            tile = *p++ >> 4;
            if (tile) {
                n = room_tile[tile - 1];
                if (n >= 0xD2 && n < 0xDC)
                    tile = n - 0x65;
            }
        }
        row[y & 1 ? 31 - x : x] = tile;
        --left;
        if (++x == COLUMNS) {
            x = 0;
            row += COLUMNS;
            if (++y == ROWS)
                break;
        }
    }
}

static void items_set(void)
{
    const uint8_t *p = ORIG(ITEM_PLACES);
    uint8_t n, k = 0, c;
    uint16_t at;

    for (n = 0; n != SLOTS; ++n)
        st.item[n] = NONE;
    for (n = 0; n != ITEMS; ++n, p += 3) {
        if (p[0] != st.room || taken[n])
            continue;
        if (k == SLOTS)
            break;
        at = (uint16_t)(p[1] | (uint16_t)p[2] << 8) >> 5;
        st.item[k] = p[1] & 0x1F;
        st.item_at[k] = n;
        st.item_col[k] = (uint8_t)at & 31;
        st.item_row[k] = (uint8_t)(at >> 5);
        c = C_ITEM + (k << 2);
        cells[at] = c;
        cells[at + 1] = c + 2;
        cells[at + COLUMNS] = c + 1;
        cells[at + COLUMNS + 1] = c + 3;
        ++k;
    }
    st.items = k;
}

static void crusher_set(void)
{
    const uint8_t *p = ORIG(CRUSHERS);
    uint8_t n;

    st.crush_on = 0;
    for (n = 11; n; --n, p += 4)
        if (p[0] == st.room) {
            st.crush_on = 1;
            st.crush = 0;
            st.crush_wait = 1;
            st.crush_max = p[1];
            st.crush_at = p[2] | (uint16_t)p[3] << 8;
            return;
        }
}

static void room_find(void)
{
    uint16_t at = MAP_OF_ROOMS;

    while (*ORIG(at) != st.room)
        ++at;
    st.at = at;
}

void room_enter(void)
{
    tune_room(st.room);
    st.entered = 1;
    ++st.visit;
    if (st.room == ROOM_TITLE)
        orig_copy(row_data, ROOM_TITLES, 256);
    else {
        switch (st.room) {
        case 0x4D:                      /* home, with the whole island */
            if (st.done == ISLAND_3) {
                monty.x = 0x90;
                monty.y = 0x40;
                monty.step &= 0x7F;
                st.mode = M_ENDING;
            }
            break;
        case ROOM_FLIGHT:
            tune_off();
            break;
        case 0x1C:
            if (st.mode == M_RIDE)
                monty.y -= 7;
            break;
        case 0x16:                      /* what somebody here waits for */
            if (item_use(0x0B)) {
                ++st.done;
                money_add(12);
            }
            break;
        case 0x2C:
            if (item_use(0x0C)) {
                ++st.done;
                money_add(250);
                money_add(250);
                money_add(250);
                money_add(250);
            }
            break;
        case 0x3E:
            if (item_use(0x07)) {
                ++st.done;
                money_add(250);
                money_add(250);
                money_add(250);
            }
            break;
        case 0x0B:
            if (item_use(0x04)) {
                ++st.done;
                money_times(3);
            }
            break;
        }
        things_set();
        room_find();
        orig_copy(row_data, room_at[st.room], 256);
    }
    crusher_set();
    cells_set();
    items_set();
    wall(monty.x + 8, monty.y);
}
