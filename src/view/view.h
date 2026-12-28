/* What the files of the view share. */
#ifndef VIEW_H
#define VIEW_H

#include <arch/zxn.h>
#include "game.h"

/* The picture that is drawn now and the one that shows. Each has its own list of what is in
 * its cells, so a pass draws only what differs. */
extern uint8_t hidden;                  /* 0 or 1 */
#define LAYER(n) ((n) ? PAGE_LAYER_B : PAGE_LAYER_A)
#define CLEAR 227

/* Indexes of the palette "world": tools/art/palette.py has the same. */
#define RAMP_WHITE 192
#define RAMP_GOLD  200
#define RAMP_SKY   208
#define RAMP_LEAF  216
#define RAMP_ROSE  232
#define I_BLACK    240
#define I_PANEL    241
#define I_DARK     243

/* room.c */
void room_start(void);
void room_draw(void);                   /* the whole room, in the hidden picture */
void room_pass(void);                   /* what is new in it */
void room_same(uint8_t first);          /* the hidden picture becomes a copy of the other */
void room_cells(uint8_t column, uint8_t row, uint8_t columns, uint8_t rows);    /* again */

/* panel.c */
void panel_start(void);
void panel_room(void);
void panel_pass(void);
void panel_texts(void);
void panel_clear(void);
void panel_same(void);
void text_put(uint8_t column, uint8_t y, uint8_t c, uint8_t ramp, uint8_t paper, uint8_t tall);
void text_orig(uint8_t column, uint8_t y, uint16_t at, uint8_t ramp, uint8_t paper, uint8_t tall);
void title_draw(void);
void over_draw(void);

/* tables.c, in main memory.
 * WORKAROUND(z88dk bank-array-integer-range): the plain form is a static array in the file that
 * uses it. An index into an array of a 16K bank makes z80asm warn. */
#define MOVING   10
#define PATTERNS 18
extern uint8_t moving_tile[MOVING];     /* the place in the room's list, or NONE */
extern uint8_t had[PATTERNS];           /* the picture in each pattern */
extern uint8_t odd[THINGS];             /* which of its two patterns a thing has */
extern uint8_t last_x[THINGS], last_y[THINGS];
extern const uint8_t scene_of[ROOMS_ALL], slot_x[SLOTS], life_x[6];

/* sprites.c */
void sprites_start(void);
void sprites_new(void);                 /* the places before this pass mean nothing now */
void sprites_pass(void);

/* cells.asm: 8 x 8 pixels from cell_from to cell_to on Layer 2. CLEAR leaves what is there. */
extern const uint8_t *cell_from;
extern uint8_t *cell_to;
extern const uint8_t *cell_back;
void cell_put(void) __preserves_regs(iyl,iyh);
void cell_clear(void) __preserves_regs(iyl,iyh);        /* from cell_back, with rows of 256 */
/* Gives a tile at cell_from its colours. */
void tile_colour(uint8_t *to, const uint8_t *shades) __z88dk_callee __preserves_regs(iyl,iyh);
/* The first place from `from` on where the two lists differ, or CELLS. */
uint16_t cells_differ(const uint8_t *now, const uint8_t *was, uint16_t from) __z88dk_callee __preserves_regs(iyl,iyh);
/* Rows of a backdrop, from its runs in MMU0 to MMU1. */
extern uint16_t runs_from;
extern uint8_t runs_page;
void runs_put(uint8_t rows) __z88dk_fastcall __preserves_regs(iyl,iyh);
/* A row of a letter. paper is an index, or CLEAR to leave what is there. */
void letter_row(uint8_t *to, uint8_t bits, uint8_t ink, uint8_t paper) __z88dk_callee __preserves_regs(iyl,iyh);

#endif
