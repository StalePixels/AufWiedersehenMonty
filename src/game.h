/* The plan of the program: its pages, and what the banks and main memory call. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include "mem/mem.h"
#include "spooge.h"
#include "rules/rules.h"

/* --- banks and pages -------------------------------------------------------- */
#define BANK_FRONT  12
#define BANK_RULES  22
#define BANK_VIEW   23

#define PAGE_LAYER_A  18        /* the two Layer 2 pictures, 6 pages each */
#define PAGE_LAYER_B  32
#define PAGE_TABLES   (DATA_MAIN + 1)   /* 0x7B00 to 0xBAFF of the original, 2 pages */
#define PAGE_VOICE_A  DATA_VOICES
#define PAGE_VOICE_B  DATA_TUNES
#define PAGE_BACK     68        /* 5 pages: the backdrop of the room, as Layer 2 has it */
#define PAGE_RUNS     74        /* 6 pages: all backdrops, as runs. Banks back0 to back2 */

#define ORIG_FIRST    0x5B00

/* MMU0 to MMU3 are windows while the game runs, and hold no ROM and no system variables.
 * So every load from the card is before the first use of a window. The interrupt uses MMU3
 * and puts it back. */
#define WIN0 ((uint8_t *)0x0000)
#define WIN1 ((uint8_t *)0x2000)
#define WIN2 ((uint8_t *)0x4000)
#define WIN3 ((uint8_t *)0x6000)

/* --- main memory ------------------------------------------------------------ */
extern uint8_t font[768];       /* the letters of the Spectrum's ROM, from code 32 */
extern uint8_t rom_start[256];
extern uint8_t anthems;         /* 0: one tune all the time. 1: a tune for each room */
extern uint8_t tune_loops;      /* tune 0 starts again when a tune ends */
extern uint8_t control;         /* 0 keyboard, 1 Kempston, 2 cursor, 3 Interface 2 */

uint8_t row_read(uint8_t row);  /* a half row of the keyboard, 1 for a key that is down */
uint8_t keys_read(void);

/* What the next picture shows. The interrupt takes it when `ready` is set, puts the sprites
 * half way, and a frame later at their places. */
#define SPRITES 19
#define UPLOADS 16
typedef struct {
    uint8_t x, y, flags, pattern, high;     /* the five bytes of the hardware */
} sprite_t;
typedef struct {
    uint8_t slot;               /* 8-bit pattern, 0 to 63 */
    uint8_t picture;            /* number in the cast */
} upload_t;
typedef struct {
    sprite_t half[SPRITES], full[SPRITES];
    upload_t upload[UPLOADS];
    uint8_t uploads;
    uint8_t layer;              /* the 16K bank of Layer 2 */
    uint8_t palettes;           /* NextReg 0x43 */
} show_t;
extern show_t show;
extern uint8_t cast_page[8];    /* 32 pictures of the cast in each */
extern volatile uint8_t ready;
extern volatile uint8_t late;   /* frames that had to wait for a picture */
extern volatile uint8_t ticks;  /* 50 a second, at 60 Hz too */

void machine_start(void);
void wait_taken(void);          /* until the interrupt has the picture */
void wait_ticks(uint8_t n);

/* --- sound ------------------------------------------------------------------ */
void sound_pass(void);          /* the sounds of the pass that shows now, then the tune */
void sound_off(void);

/* --- bank rules ------------------------------------------------------------- */
enum { DO_LOAD, DO_NEW, DO_PASS, DO_TITLE, DO_TITLE_PASS };
void *rules_do(uint8_t what);
#define RULES(what) sp_far16_u8(rules_do, what, SP_BANK16(BANK_RULES))

/* --- bank view -------------------------------------------------------------- */
enum { SEE_START, SEE_PASS, SEE_OVER, SEE_TITLE };
void *view_do(uint8_t what);
#define VIEW(what) sp_far16_u8(view_do, what, SP_BANK16(BANK_VIEW))

/* The lines of the title that view_do(SEE_TITLE) draws. */
#define TITLE_LINES 6
typedef struct {
    uint16_t text;              /* an address of the original. 0: not there yet */
    uint8_t y, ramp;
    uint8_t chosen;
} title_line_t;
extern title_line_t title_line[TITLE_LINES];
extern uint16_t title_news;     /* the first letter of the news, an address */
extern uint8_t title_shift;     /* pixels of it that have gone */
extern uint8_t title_beat;

/* --- bank front ------------------------------------------------------------- */
void *front_title(void);        /* returns when a game starts */

#endif
