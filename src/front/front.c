/* The title: the choices slide into their places, the news goes by, and two of him wait. */
#include <string.h>

#include "sound/tune.h"
#include "game.h"

#define NEWS 0x86E4             /* a text that ends with a 0 */

/* 6 of 4 bytes in the original: the address of a text, its colour, and how many steps of 2
 * pixels it goes down. The ramps are our own. */
#define LINES 0x8596

static uint16_t line_text(uint8_t n)
{
    uint16_t at = LINES + (n << 2);

    return orig_get(at) | (uint16_t)orig_get(at + 1) << 8;
}

static uint8_t line_ramp(uint8_t n)
{
    switch (n) {
    case 0:
        return 208;
    case 1:
        return 216;
    case 2:
        return 232;
    case 3:
        return 200;
    }
    return 192;
}

static uint8_t line, step;

static void lines_pass(void)
{
    if (line == TITLE_LINES)
        return;
    title_line[line].y += 2;
    if (++step < orig_get(LINES + 3 + (line << 2)))
        return;
    if (++line == TITLE_LINES)
        return;
    step = 0;
    title_line[line].text = line_text(line);
    title_line[line].ramp = line_ramp(line);
    title_line[line].y = line == TITLE_LINES - 1 ? 168 : 32;
    if (line == TITLE_LINES - 1) {
        line = TITLE_LINES;
        title_news = NEWS;
        title_shift = 0;
    }
}

static void news_pass(void)
{
    if (!title_news || ++title_shift != 8)
        return;
    title_shift = 0;
    if (!orig_get(++title_news))
        title_news = NEWS;
}

static void keys_pass(void)
{
    uint8_t k = row_read(0xF7), n;

    for (n = 0; n != 4; ++n)
        if (k & (1 << n)) {
            control = n;
            break;
        }
    k = row_read(0xBF);
    if (k & 0x04)
        anthems = 0;
    else if (k & 0x08)
        anthems = 1;
    for (n = 0; n != 4; ++n)
        title_line[3 - n].chosen = line == TITLE_LINES && control == n;
}

void *front_title(void)
{
    memset(title_line, 0, sizeof title_line);
    title_line[0].text = line_text(0);
    title_line[0].ramp = line_ramp(0);
    title_line[0].y = 32;
    line = step = 0;
    title_news = 0;
    tune_loops = 1;
    sound_off();
    tune_end();
    tune_room(ROOM_TITLE);
    RULES(DO_TITLE);
    for (;;) {
        VIEW(SEE_TITLE);
        ready = 1;
        wait_taken();
        sound_pass();
        ++title_beat;
        keys_pass();
        if (line != TITLE_LINES)
            lines_pass();
        else {
            news_pass();
            news_pass();
            if (row_read(0xEF) & 0x01)          /* 0 */
                break;
        }
        RULES(DO_TITLE_PASS);
    }
    sound_off();
    return 0;
}
