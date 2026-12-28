/* Letters, the panel under the room, and the title. */
#include <string.h>

#include "dma/dma.h"
#include "view.h"

#define PLACES      0xB5DE      /* for each room the addresses of its country and its place */
#define TEXT_SCORE  0xB71E
#define TEXT_MONEY  0xB724
#define TEXT_HIGH   0xB72A
#define TEXT_OVER   0xA0DF
#define TEXT_MUSIC  0x8895
#define TEXT_ANTHEMS 0x889F
#define DOT         0xB940
#define ISLAND_ROWS 0xB3A2      /* 20, 20 and 18 numbers of its characters */

/* What the panel shows, for each of the two pictures. */
typedef struct {
    uint8_t score[5], money[5], high[5];
    uint8_t parts;              /* of the island */
    uint8_t room;
} seen_t;
static seen_t seen[2];
static uint16_t island_off;
static uint8_t island_page;

/* The lines of the title in each of the two pictures. */
#define LINE_COLUMN 8
#define LINE_WIDTH  15

typedef struct {
    uint8_t y[TITLE_LINES], ramp[TITLE_LINES];
    uint8_t anthems;
} lines_t;
static lines_t line_seen[2];

static uint8_t *line_at(uint8_t column, uint8_t y)
{
    ZXN_WRITE_MMU2(LAYER(hidden) + (y >> 5));
    return WIN2 + ((uint16_t)(y & 31) << 8 | column << 3);
}

/* A letter: a step of the ramp for each of its 8 rows. paper is an index, or CLEAR to leave
 * what is there. tall doubles the rows. */
static void letter(uint8_t column, uint8_t y, const uint8_t *from, uint8_t ramp, uint8_t paper, uint8_t tall)
{
    uint8_t r, b, k, *to = line_at(column, y);

    for (r = 8; r; --r) {
        b = *from++;
        for (k = tall; ; --k) {
            letter_row(to, b, ramp, paper);
            to += 256;
            if (!(++y & 31))
                to = line_at(column, y);
            if (!k)
                break;
        }
        ++ramp;
    }
}

void text_put(uint8_t column, uint8_t y, uint8_t c, uint8_t ramp, uint8_t paper, uint8_t tall)
{
    if (c < 32 || c > 127)
        c = 32;
    letter(column, y, font + ((uint16_t)(c - 32) << 3), ramp, paper, tall);
}

/* A text of the original. Bit 7 ends it. */
void text_orig(uint8_t column, uint8_t y, uint16_t at, uint8_t ramp, uint8_t paper, uint8_t tall)
{
    uint8_t c;

    do {
        c = orig_get(at++);
        text_put(column++, y, c & 0x7F, ramp, paper, tall);
    } while (!(c & 0x80));
}

static uint8_t length(uint16_t at)
{
    uint8_t n = 1;

    while (!(orig_get(at++) & 0x80))
        ++n;
    return n;
}

static void rows_fill(uint8_t y, uint8_t n, uint8_t v)
{
    for (; n; --n, ++y)
        memset(line_at(0, y), v, 256);
}

/* 5 digits, the highest first, with no zeros in front. */
static void number(uint8_t column, uint8_t row, const uint8_t *d, uint8_t *was)
{
    uint8_t n = 5, c, on = 0;

    if (!memcmp(d, was, 5))
        return;
    memcpy(was, d, 5);
    while (n--) {
        c = d[n];
        on |= c;
        text_put(column++, row << 3, on ? '0' + c : ' ', RAMP_WHITE, I_BLACK, 0);
    }
}

static void island(uint8_t part)
{
    uint8_t row = 2 - part, n = part ? 20 : 18, i, y, column = part ? 6 : 7;
    uint16_t at = ISLAND_ROWS + 20 * row;
    uint8_t *to;
    const uint8_t *from;

    for (i = 0; i != n; ++i) {
        y = orig_get(at++);
        ZXN_WRITE_MMU0(island_page);
        from = WIN0 + island_off + ((uint16_t)y << 6);
        for (y = 0; y != 8; ++y, from += 8) {
            to = line_at(column + i, ((20 + row) << 3) + y);
            memcpy(to, from, 8);
        }
    }
}

void panel_pass(void)
{
    seen_t *s = &seen[hidden];
    uint8_t n;

    number(7, 19, st.score, s->score);
    number(25, 19, st.high, s->high);
    number(17, 23, st.money, s->money);
    n = (st.done_seen >= ISLAND_1) + (st.done_seen >= ISLAND_2) + (st.done_seen >= ISLAND_3);
    while (s->parts < n)
        island(s->parts++);
}

/* The name of the place at the left, the country at the right. */
void panel_room(void)
{
    uint16_t at = PLACES + ((uint16_t)st.room << 2), country, place;
    uint8_t c, dot[8], n;

    country = orig_get(at) | (uint16_t)orig_get(at + 1) << 8;
    place = orig_get(at + 2) | (uint16_t)orig_get(at + 3) << 8;
    orig_copy(dot, DOT, 8);
    for (c = 0; c != 32; ++c)
        letter(c, 144, dot, RAMP_LEAF, I_DARK, 0);
    text_orig(0, 144, place, RAMP_WHITE, I_DARK, 0);
    n = length(country);
    text_orig(32 - n, 144, country, RAMP_GOLD, I_DARK, 0);
}

void panel_clear(void)
{
    lines_t *t = &line_seen[hidden];

    rows_fill(144, 48, I_BLACK);
    memset(&seen[hidden], 0, sizeof(seen_t));
    memset(seen[hidden].score, NONE, 15);
    memset(t, 0, sizeof(lines_t));
    t->anthems = NONE;
}

/* The other picture has the same panel now. */
void panel_same(void)
{
    memcpy(&seen[hidden], &seen[hidden ^ 1], sizeof(seen_t));
    memcpy(&line_seen[hidden], &line_seen[hidden ^ 1], sizeof(lines_t));
}

void panel_start(void)
{
    pic_t p;

    pic_get(PIC_PARTS_ISLAND, &p);
    island_off = p.off;
    island_page = p.page;
}

void panel_texts(void)
{
    text_orig(1, 152, TEXT_SCORE, RAMP_SKY, I_BLACK, 0);
    text_orig(20, 152, TEXT_HIGH, RAMP_SKY, I_BLACK, 0);
    text_orig(10, 184, TEXT_MONEY, RAMP_SKY, I_BLACK, 0);
}

/* --- over the room ---------------------------------------------------------- */

void over_draw(void)
{
    uint8_t c;

    for (c = 10; c != 21; ++c)
        text_put(c, 48, ' ', RAMP_GOLD, I_PANEL, 1);
    text_orig(11, 48, TEXT_OVER, RAMP_GOLD, I_PANEL, 1);
}

/* A line of the title slides down in front of the room, so the room comes back first where
 * it was. A line that is in its place stays, and only the chosen one changes its colour. */
void title_draw(void)
{
    const title_line_t *l;
    lines_t *was = &line_seen[hidden];
    uint8_t n, y, ramp, *to;
    static const uint8_t ramps[5] = { RAMP_GOLD, RAMP_LEAF, RAMP_SKY, RAMP_WHITE, RAMP_ROSE };

    for (n = 0, l = title_line; n != TITLE_LINES; ++n, ++l) {
        y = was->y[n];
        if (y != l->y) {
            if (y)
                room_cells(LINE_COLUMN, y >> 3, LINE_WIDTH, y & 7 ? 3 : 2);
            was->y[n] = l->y;
            was->ramp[n] = 0;
        }
        ramp = l->chosen ? ramps[(title_beat >> 2) % 5] : l->ramp;
        if (ramp != was->ramp[n]) {
            was->ramp[n] = ramp;
            text_orig(LINE_COLUMN, l->y, l->text, ramp, n == TITLE_LINES - 1 ? I_PANEL : CLEAR, 1);
        }
    }
    if (was->anthems != anthems) {
        was->anthems = anthems;
        text_orig(11, 184, anthems ? TEXT_ANTHEMS : TEXT_MUSIC, RAMP_GOLD, I_BLACK, 0);
    }

    /* the news: 17 columns, moved by title_shift pixels */
    if (title_news) {
        uint8_t r, i, bits, line[18], *p;

        orig_copy(line, title_news, 18);
        for (r = 0; r != 8; ++r) {
            p = to = line_at(7, 152 + r);
            memset(to, I_BLACK, 152);
            for (i = 0; i != 18; ++i) {
                bits = line[i];
                if (!bits)
                    break;
                bits = font[((uint16_t)(bits - 32) << 3) + r];
                p = to + 8 + (uint8_t)(i << 3) - title_shift;
                letter_row(p, bits, RAMP_SKY + r, CLEAR);
            }
            /* the letters come and go behind the two ends */
            memset(to, I_BLACK, 8);
            memset(to + 144, I_BLACK, 8);
        }
    }
}
