/* The room on Layer 2: the backdrop, the tiles, and what moves or falls to pieces. */
#include <string.h>

#include "dma/dma.h"
#include "view.h"

#define SCENE_TITLE 2

uint8_t hidden;
static uint8_t drawn[2][CELLS];
static uint8_t scene;                   /* what is in PAGE_BACK, or NONE */


/* The tiles that move, then the one that crumbles and the sea of the flight. */
#define CRUMBLES MOVING
#define FLIGHT_SEA (MOVING + 1)
static uint8_t moving_now[(MOVING + 2) * 64];
static uint8_t crumble_tile;
static uint8_t tiles_page[2], parts_page;

/* The 64 pixels of a tile, with the colours of this room. */
static uint8_t ready_tile[15 * 64];

/* WORKAROUND(z88dk bank-array-integer-range): the plain form of these two is an array of
 * arrays. An index into it makes z80asm warn, because it is in a 16K bank. */
static uint8_t *moving_at(uint8_t n)
{
    uint8_t *p = moving_now;

    return p + ((uint16_t)n << 6);
}

static uint8_t *tile_at(uint8_t n)
{
    uint8_t *p = ready_tile;

    return p + ((uint16_t)n << 6);
}

/* The windows: 0 has tiles, 1 the backdrop, 2 Layer 2. */
static void cell_at(uint8_t column, uint8_t row)
{
    uint8_t third = row >> 2;
    uint16_t at = (uint16_t)(row & 3) << 11 | column << 3;

    ZXN_WRITE_MMU1(PAGE_BACK + third);
    ZXN_WRITE_MMU2(LAYER(hidden) + third);
    cell_to = WIN2 + at;
    cell_back = WIN1 + at;
}

static void tile_in(uint8_t tile)
{
    ZXN_WRITE_MMU0(tile & 0x80 ? tiles_page[1] : tiles_page[0]);
    cell_from = WIN0 + ((uint16_t)(tile & 0x7F) << 6);
}

/* The ink and the paper of an attribute give a ramp each. A black paper is a dark ink inside
 * a thing, and no paper at all where there is air. */
static void tile_make(uint8_t n)
{
    static uint8_t shades[31];
    uint8_t *to = (uint8_t *)(((uint16_t)shades + 15) & 0xFFF0), s, ink, paper, colour = room_colour[n];

    ink = ((colour & 7) | ((colour >> 3) & 8)) << 3;
    paper = (((colour >> 3) & 7) | ((colour >> 3) & 8)) << 3;
    for (s = 0; s != 8; ++s)
        to[s] = ink + s;
    for (; s != 15; ++s)
        to[s] = paper & 0x38 ? paper + s - 8 : ink + (s >= 12);
    to[15] = paper & 0x38 ? paper + 4 : CLEAR;
    /* the clouds of the flight have the backdrop around them, not a box */
    if (st.room == ROOM_FLIGHT && n != cells[17 * COLUMNS] - 1)
        memset(to + 8, CLEAR, 8);
    tile_in(room_tile[n]);
    tile_colour(tile_at(n), to);
}

/* The backdrop, from its runs to PAGE_BACK. */
static void backdrop(uint8_t n)
{
    uint8_t part;
    uint16_t at;

    if (n == scene)
        return;
    scene = n;
    ZXN_WRITE_MMU0(PAGE_RUNS);
    at = ((const uint16_t *)WIN0)[n];
    runs_page = PAGE_RUNS + (uint8_t)(at >> 13);
    runs_from = at & 0x1FFF;
    for (part = 0; part != 5; ++part) {
        ZXN_WRITE_MMU1(PAGE_BACK + part);
        runs_put(part == 4 ? 16 : 32);
    }
}

/* A step of a tile that moves, from the last one: 2 go left, 2 right, 2 up, 2 down, one left
 * and down and one right and down. */
static void step(uint8_t *p, uint8_t left, uint8_t right, uint8_t up, uint8_t down)
{
    uint8_t y, line[8], *q;

    if (left)
        for (y = 8, q = p; y; --y, q += 8) {
            line[0] = q[0];
            memmove(q, q + 1, 7);
            q[7] = line[0];
        }
    if (right)
        for (y = 8, q = p; y; --y, q += 8) {
            line[0] = q[7];
            memmove(q + 1, q, 7);
            q[0] = line[0];
        }
    if (up) {
        memcpy(line, p, 8);
        memmove(p, p + 8, 56);
        memcpy(p + 56, line, 8);
    }
    if (down) {
        memcpy(line, p + 56, 8);
        memmove(p + 8, p, 56);
        memcpy(p, line, 8);
    }
}

static void moving_step(void)
{
    uint8_t n;

    for (n = 0; n != MOVING; ++n)
        if (moving_tile[n] != NONE)
            step(moving_at(n), n < 2 || n == 8, n == 2 || n == 3 || n == 9, n == 4 || n == 5, n >= 6);
    if (st.room == ROOM_FLIGHT)
        step(moving_at(FLIGHT_SEA), 1, 0, 0, 0);
}

static void rooms_tiles(void)
{
    uint8_t n, t;

    memset(moving_tile, NONE, MOVING);
    crumble_tile = NONE;
    for (n = 0; n != 15; ++n) {
        tile_make(n);
        t = room_tile[n];
        if (t == 0x70)
            crumble_tile = n;
        t -= 0xD2;
        if (t < MOVING) {
            moving_tile[t] = n;
            memcpy(moving_at(t), tile_at(n), 64);
        }
    }
    if (st.room == ROOM_FLIGHT) {
        n = cells[17 * COLUMNS];
        memcpy(moving_at(FLIGHT_SEA), tile_at(n ? n - 1 : 0), 64);
    }
}

/* What is left of the tile that Monty stood on. */
static void crumble_step(void)
{
    uint8_t n, *p = moving_at(CRUMBLES);
    const uint8_t *from = tile_at(crumble_tile);

    if (crumble_tile == NONE)
        return;
    for (n = 0; n != 64; ++n)
        *p++ = (uint8_t)((n * 37 + (n >> 3) * 11) & 63) < (uint8_t)(st.crumbling * 3 + 2) ? from[n] : CLEAR;
}

static uint8_t clean;           /* the backdrop is there already */

static void draw(uint8_t c, uint8_t column, uint8_t row)
{
    cell_at(column, row);
    if (!clean)
        cell_clear();
    if (c && c < 16)
        cell_from = st.room == ROOM_FLIGHT && row == 17 ? moving_at(FLIGHT_SEA) : tile_at(c - 1);
    else if ((uint8_t)(c - C_MOVING) < MOVING)
        cell_from = moving_at(c - C_MOVING);
    else if (c == C_CRUMBLE && crumble_tile != NONE)
        cell_from = moving_at(CRUMBLES);
    else
        return;                 /* items are sprites, the crusher comes later */
    cell_put();
}

/* The rod and the head of the crusher, over the backdrop. */
static uint16_t head_off, rod_off;

static void crusher_part(uint8_t row, uint16_t off)
{
    uint8_t i, n, *to;
    const uint8_t *from;

    for (i = 0; i != 3; ++i) {
        cell_at(((uint8_t)st.crush_at & 31) + i, row);
        cell_clear();
        ZXN_WRITE_MMU0(parts_page);
        from = WIN0 + off + ((uint16_t)i << 6);
        to = cell_to;
        for (n = 0; n != 64; ++n) {
            if (from[n] != CLEAR)
                *to = from[n];
            ++to;
            if ((n & 7) == 7)
                to += 248;
        }
    }
}

static void crusher(void)
{
    uint8_t row = (uint8_t)(st.crush_at >> 5), n, down, rows = st.crush_max >> 1;

    down = (st.crush & 0x7F) >> 1;
    if (down)
        --down;
    for (n = 0; n != rows; ++n)
        if (n < down)
            crusher_part(row + n, rod_off);
        else if (n == down)
            crusher_part(row + n, head_off + (st.crush & 1 ? 192 : 0));
        else if (n <= down + 2) {
            cell_at((uint8_t)st.crush_at & 31, row + n);
            cell_clear();
            cell_at(((uint8_t)st.crush_at & 31) + 1, row + n);
            cell_clear();
            cell_at(((uint8_t)st.crush_at & 31) + 2, row + n);
            cell_clear();
        }
}

/* Cells that need a new picture in every pass. */
#define LIVELY 96
static uint16_t lively[LIVELY];
static uint8_t lively_n;

static void draw_at(uint16_t at)
{
    draw(cells[at], (uint8_t)at & 31, (uint8_t)(at >> 5));
}

static void lively_find(void)
{
    uint16_t at;
    uint16_t *to = lively;

    lively_n = 0;
    for (at = 0; at != CELLS && lively_n != LIVELY; ++at)
        if ((uint8_t)(cells[at] - C_MOVING) < MOVING || st.room == ROOM_FLIGHT && at >= 17 * COLUMNS) {
            *to++ = at;
            ++lively_n;
        }
}

static void cells_draw(void)
{
    uint8_t *was = drawn[hidden], n;
    const uint16_t *p = lively;
    uint16_t at = 0;

    for (;;) {
        at = cells_differ(cells, was, at);
        if (at == CELLS)
            break;
        draw_at(at);
        was[at] = cells[at];
        ++at;
    }
    for (n = lively_n; n; --n)
        draw_at(*p++);
    if (st.crumbling)
        for (at = 0; at != CELLS; ++at)
            if (cells[at] == C_CRUMBLE)
                draw_at(at);
    if (st.crush_on)
        crusher();
}

void room_draw(void)
{
    uint8_t n;

    backdrop(st.room == ROOM_TITLE ? SCENE_TITLE : scene_of[st.room]);
    rooms_tiles();
    for (n = 0; n != 5; ++n) {
        ZXN_WRITE_MMU1(PAGE_BACK + n);
        ZXN_WRITE_MMU2(LAYER(hidden) + n);
        sp_dma_copy(WIN1, WIN2, n == 4 ? 4096 : 8192);
    }
    memset(drawn[hidden], 0, CELLS);
    lively_find();
    clean = 1;
    cells_draw();
    clean = 0;
}

void room_pass(void)
{
    moving_step();
    if (st.crumbling)
        crumble_step();
    cells_draw();
}

/* Pages first to 5. The room is in 0 to 4, the panel in 4 and 5. */
void room_same(uint8_t first)
{
    uint8_t n;

    for (n = first; n != 6; ++n) {
        ZXN_WRITE_MMU1(LAYER(hidden ^ 1) + n);
        ZXN_WRITE_MMU2(LAYER(hidden) + n);
        sp_dma_copy(WIN1, WIN2, 8192);
    }
    memcpy(drawn[hidden], drawn[hidden ^ 1], CELLS);
}

void room_cells(uint8_t column, uint8_t row, uint8_t columns, uint8_t rows)
{
    uint8_t n, c, *was = drawn[hidden];

    for (; rows; --rows, ++row)
        for (n = 0; n != columns; ++n) {
            c = cells[(uint16_t)row << 5 | column + n];
            draw(c, column + n, row);
            was[(uint16_t)row << 5 | column + n] = c;
        }
}

void room_start(void)
{
    pic_t p;

    scene = NONE;
    pic_get(PIC_PARTS_ROD, &p);
    rod_off = p.off;
    pic_get(PIC_PARTS_HEAD, &p);
    head_off = p.off;
    parts_page = p.page;
    pic_get(PIC_TILES_T0, &p);
    tiles_page[0] = p.page;
    pic_get(PIC_TILES_T1, &p);
    tiles_page[1] = p.page;
}
