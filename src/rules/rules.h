/* The rules of the game: the state, and the two calls that change it.
 *
 * The rules draw nothing and know no hardware. They compile for a computer too,
 * where test/rules/rules.py runs them beside the original. docs/map.md has the
 * numbers and the reasons. Where a comment says "Fault", the original has a
 * mistake that is here on purpose. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

#define COLUMNS 32
#define ROWS    18
#define CELLS   (COLUMNS * ROWS)

/* What a cell can be. 1 to 15 are the tiles of the room, room_tile[n - 1]. */
#define C_PISTON   0x10         /* to 0x12: the rod of the crusher */
#define C_ITEM     0x2F         /* four items of 4 cells, by columns: 0x2F to 0x3E */
#define C_MOVING   0x6D         /* to 0x76: tiles that move and kill */
#define C_CRUMBLE  0x77
#define C_HEAD     0x79         /* to 0x7E: the head of the crusher. Only the view has it */
#define C_EDGE     0xFF

/* The controls. */
#define K_RIGHT 0x01
#define K_LEFT  0x02
#define K_DOWN  0x04
#define K_UP    0x08
#define K_JUMP  0x10

/* What Monty does. */
enum {
    M_WALK, M_JUMP, M_BOUNCE, M_SPRING, M_SPIKED, M_ZAPPED, M_CRUMBLE, M_BURNT,
    M_FALL, M_ICE, M_TAR, M_GLUE, M_ROPE, M_HOT, M_HIT, M_RIDE, M_DROP, M_DRUNK,
    M_ARREST, M_ENDING
};

/* A thing that moves. things[0] is Monty. */
typedef struct {
    uint8_t x, y;
    uint8_t colour;             /* an attribute of the Spectrum */
    uint8_t picture;            /* number of the picture, 32 bytes each from 0x6000 */
    uint8_t kind;               /* how it moves, 0 to 17 */
    int8_t step;                /* pixels for each pass. Bit 7 also mirrors the picture */
    uint8_t count, limit, base;
} thing_t;

#define THINGS 5
#define SLOTS  4
#define ITEMS  236              /* places of items, 3 bytes each, in the original */
#define NONE   0xFF

#define ROOMS_ALL   80
#define ROOM_FLIGHT 0x4F        /* the last one */
#define ROOM_TITLE  0x63

typedef struct {
    thing_t things[THINGS + 1]; /* the last one is only written by a fault */
    uint8_t mode, timer;        /* M_* */
    uint8_t stick, jump, climb; /* the controls of this pass, of the jump, and the ladder's ends */
    uint8_t was_x, was_y;
    uint8_t room, from_x, from_y, from_mode, from_timer;
    uint16_t at;                /* place of the room in the map of rooms */
    uint8_t entered, dead, won, over;
    uint8_t lives;              /* bit 7 set, and the number in bits 0 to 6 */
    uint8_t done, done_seen;    /* what counts for the island */
    uint8_t mixed, mix;         /* passes with changed controls, and the change */
    uint8_t crumbling;          /* passes */
    uint8_t riding, waiting, paid, touching;
    uint8_t slot[SLOTS];        /* what Monty carries, or NONE */
    uint8_t item[SLOTS];        /* what lies in the room */
    uint8_t item_at[SLOTS];     /* its number in the list of places */
    uint8_t item_col[SLOTS], item_row[SLOTS];
    uint8_t items;
    uint8_t score[10], money[10]; /* digits, the lowest first */
    uint8_t crush_on, crush, crush_wait, crush_max;
    uint16_t crush_at;
    /* the flight */
    uint16_t flight;            /* passes to go, 0 when there is none */
    uint8_t flight_from, flight_to, flight_lost, flight_hot;
    uint8_t ours_left, theirs_left, blast;
    uint8_t path, path_by, path_passes;
    uint16_t path_at;
    /* what stays from game to game. It starts at high */
    uint8_t high[8];
    uint8_t toggle, step, step_count, spin, tar;    /* the walk */
    uint8_t beat, beat_count, beat_frame, beat_two; /* the walk of the others */
    uint8_t plane_x, plane_y, enemy_x, enemy_y;
    uint16_t seed;
    uint8_t visit;              /* one more for each room that he comes into. The view reads it */
} state_t;

extern state_t st;
extern uint8_t cells[CELLS];
extern uint8_t taken[ITEMS];
extern uint8_t room_tile[15], room_colour[15];
extern uint16_t room_at[ROOMS_ALL];

/* The island in the panel has a part more at each of these values of `done`. */
#define ISLAND_1 0x41
#define ISLAND_2 0x82
#define ISLAND_3 0xC3

void rules_load(void);          /* once: finds the rooms in the original's data */
void rules_new(void);           /* a new game */
void rules_pass(void);          /* one pass, from one picture to the next. st.over ends the game */
void rules_title(void);         /* the room and Monty of the title */
void rules_title_pass(void);

/* --- what the rules ask for ------------------------------------------------ */
uint8_t controls(void);         /* K_* */
uint8_t flight_key(void);       /* SYMBOL SHIFT */
uint8_t refresh(void);          /* the Z80's R, 0 to 127 */
uint8_t orig_get(uint16_t at);
void orig_copy(uint8_t *to, uint16_t at, uint16_t n);

enum { S_CLICK, S_NOTE, S_SLIDE, S_SPRING, S_BURN, S_HIT, S_CRUSH, S_SHOT, S_BLAST, S_ENGINE };
void sound(uint8_t which, uint8_t with);
void voice(uint8_t which);
void tune(uint8_t which);
void tune_room(uint8_t room);
void tune_off(void);

#endif
