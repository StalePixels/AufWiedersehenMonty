/* The view: it reads the state and makes the next picture. It never changes the state. */
#include "sprite/sprite.h"
#include "view.h"

static uint8_t room_seen;       /* the room of the last pass, or NONE */
static uint8_t visit_seen;
static uint8_t both;            /* the hidden picture has another room */

/* The next pass draws in the picture that shows now. */
static void turn(void)
{
    show.layer = LAYER(hidden) >> 1;
    show.palettes = 0x04;       /* the second one of Layer 2: the first has the loading screen */
    hidden ^= 1;
}

static void start(void)
{
    room_start();
    panel_start();
    sprites_start();
    show.layer = PAGE_LAYER_A >> 1;
    show.palettes = 0;
    hidden = 1;
    room_seen = NONE;
    ZXN_NEXTREG(REG_GLOBAL_TRANSPARENCY_COLOR, 0xE3);
    ZXN_NEXTREG(REG_FALLBACK_COLOR, 0);
    ZXN_NEXTREG(REG_SPRITE_TRANSPARENCY_INDEX, CLEAR);
    /* sprites on, the lowest number in front, over Layer 2 */
    ZXN_NEXTREG(REG_SPRITE_LAYER_SYSTEM, 0x41);
    ready = 1;
    wait_taken();
}

static void room_new(void)
{
    if (room_seen == NONE || room_seen == ROOM_TITLE || st.room == ROOM_TITLE) {
        panel_clear();
        if (st.room != ROOM_TITLE)
            panel_texts();
    } else {
        /* the panel goes on from the other picture */
        room_same(4);
        panel_same();
    }
    room_seen = st.room;
    visit_seen = st.visit;
    room_draw();
    if (st.room != ROOM_TITLE)
        panel_room();
    sprites_new();
    both = 1;
}

static void pass(void)
{
    if (st.visit != visit_seen || room_seen == NONE)
        room_new();
    else {
        if (both) {
            both = 0;
            room_same(0);
            panel_same();
        }
        room_pass();
    }
    if (st.room == ROOM_TITLE)
        title_draw();
    else
        panel_pass();
    sprites_pass();
    turn();
}

static void over(void)
{
    if (both) {
        both = 0;
        room_same(0);
        panel_same();
    }
    room_pass();
    panel_pass();
    over_draw();
    sprites_pass();
    turn();
    room_seen = NONE;
}

void *view_do(uint8_t what)
{
    switch (what) {
    case SEE_START:
        start();
        break;
    case SEE_PASS:
    case SEE_TITLE:
        pass();
        break;
    case SEE_OVER:
        over();
        break;
    }
    return 0;
}
