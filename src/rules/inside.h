/* What the files of the rules share. */
#ifndef INSIDE_H
#define INSIDE_H

#include "rules/rules.h"

/* 0x7B00 to 0xBAFF of the original, with all the tables that a pass reads. */
#ifdef HOST
extern const uint8_t *orig_tables;
#define ORIG(a) (orig_tables + ((a) - 0x7B00))
#else
#define ORIG(a) ((const uint8_t *)((a) - 0x7B00))
#endif
#define ORIG16(a) ((uint16_t)(ORIG(a)[0] | (uint16_t)ORIG(a)[1] << 8))

#define MAP_OF_ROOMS 0xA843     /* 16 rooms in a row */
#define NO_ROOM      0x63
#define ITEM_PLACES  0x9C0B

#define monty (st.things[0])
#define ABS(a, b) ((uint8_t)((a) >= (b) ? (a) - (b) : (b) - (a)))

extern uint8_t spot_code, spot_tile;  /* what spot() found */
extern uint16_t spot_at;

/* The cell at a pixel. spot_tile is the original's number of its tile, or 0. */
uint8_t spot(uint8_t x, uint8_t y);

uint8_t chance(void);
uint8_t item_use(uint8_t item);
void item_give(uint8_t item);
void score_add(uint8_t n);
void money_add(uint8_t n);
void money_times(uint8_t n);    /* n times 100 */
void room_enter(void);
uint8_t wall(uint8_t x, uint8_t y);
void player_pass(void);
void player_hit(void);
void things_pass(void);
void things_touch(void);

#endif
