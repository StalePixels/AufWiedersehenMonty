/* Tables of the view that are in main memory. view.h says why. */
#include "view.h"

uint8_t moving_tile[MOVING];
uint8_t had[PATTERNS];
uint8_t odd[THINGS];
uint8_t last_x[THINGS], last_y[THINGS];

/* A backdrop for each room: 0 a city, 1 the Alps, 2 the coast, 3 the country, 4 a cave,
 * 5 a wood, 6 a hall, 7 temples, 8 the sky. tools/art/backdrops.py has the same order. */
const uint8_t scene_of[ROOMS_ALL] = {
    2, 2, 2, 2, 0, 0, 0, 6, 6, 3, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 1, 6, 3, 3, 1, 1, 1, 1, 1, 3, 3,
    3, 1, 5, 6, 3, 5, 2, 2, 2, 1, 3, 3, 2, 1, 1, 0,
    1, 5, 2, 2, 2, 1, 6, 4, 4, 4, 4, 2, 2, 0, 0, 2,
    2, 4, 2, 2, 5, 5, 7, 7, 2, 0, 0, 7, 7, 2, 2, 8
};

const uint8_t slot_x[SLOTS] = { 0, 24, 216, 240 };
const uint8_t life_x[6] = { 8, 24, 40, 200, 216, 232 };
