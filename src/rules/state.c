/* The state of the game. It is in main memory, because the view reads it too. */
#include "rules/rules.h"

state_t st;
uint8_t cells[CELLS];
uint8_t taken[ITEMS];
uint8_t room_tile[15], room_colour[15];
uint16_t room_at[ROOMS_ALL];
