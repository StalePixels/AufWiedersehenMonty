/* The tunes, for the AY. The data is the original's, in the player's file. */
#ifndef TUNE_H
#define TUNE_H

#include <stdint.h>

void tune_start(uint8_t n);     /* 0 to 12 */
void tune_silence(void);        /* the notes stop. The tune goes on at the next tick */
void tune_end(void);            /* the tune does not go on */
void tune_tick(void);           /* once for each pass of the game */
extern uint8_t tune_on;

/* What it writes to. */
void ay(uint8_t reg, uint8_t value);

#endif
