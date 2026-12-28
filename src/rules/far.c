/* The calls into this bank, in the form that sp_far16 takes. */
#include <arch/zxn.h>

#include "game.h"

void *rules_do(uint8_t what)
{
    /* ORIG() of inside.h points there */
    ZXN_WRITE_MMU0(PAGE_TABLES);
    ZXN_WRITE_MMU1(PAGE_TABLES + 1);
    switch (what) {
    case DO_LOAD:
        rules_load();
        break;
    case DO_NEW:
        rules_new();
        break;
    case DO_PASS:
        rules_pass();
        break;
    case DO_TITLE:
        rules_title();
        break;
    case DO_TITLE_PASS:
        rules_title_pass();
        break;
    }
    return 0;
}
