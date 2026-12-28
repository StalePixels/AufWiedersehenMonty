/* The start, and the loop of the game. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "game.h"

title_line_t title_line[TITLE_LINES];
uint16_t title_news;
uint8_t title_shift, title_beat;

/* The card gave no data after the start-up: nothing can go on. */
static void failed(void)
{
    ZXN_NEXTREG(REG_FALLBACK_COLOR, 0xE0);
    for (;;)
        ;
}

static void load(void)
{
    if (load_group(GROUP_MAIN) != SPO_OK || load_group(GROUP_TUNES) != SPO_OK || load_group(GROUP_VOICES) != SPO_OK)
        failed();
    /* The loading screen has the first palette of Layer 2 and stays until the title. */
    load_palette(SET_WORLD, RPC_SELECT_LAYER_2_PALETTE_1);
    load_palette(SET_CAST, RPC_SELECT_SPRITES_PALETTE_0);
}

/* 3 and 4 together end the game. */
static uint8_t gives_up(void)
{
    return (row_read(0xF7) & 0x0C) == 0x0C;
}

static void game(void)
{
    tune_loops = !anthems;
    if (anthems)
        tune_off();
    RULES(DO_NEW);
    for (;;) {
        VIEW(SEE_PASS);
        ready = 1;
        wait_taken();
        sound_pass();
        if (gives_up())
            return;
        RULES(DO_PASS);
        if (st.over)
            break;
    }
    sound_off();
    VIEW(SEE_OVER);
    ready = 1;
    wait_ticks(100);
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    load();
    machine_start();
    RULES(DO_LOAD);
    VIEW(SEE_START);
    for (;;) {
        sp_far16(front_title, SP_BANK16(BANK_FRONT));
        game();
        sound_off();
    }
}
