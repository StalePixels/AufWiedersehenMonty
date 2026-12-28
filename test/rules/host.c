/* What src/rules/ asks for, on this computer. rules.py sets the inputs. */
#include <string.h>
#include "rules/rules.h"

uint8_t memory[65536] __attribute__((aligned(16)));
const uint8_t *orig_tables = memory + 0x7B00;
uint8_t key, fly_key, r_list[4096], voices;
uint32_t r_at, sounds;

uint8_t controls(void) { return key; }
uint8_t flight_key(void) { return fly_key; }
uint8_t refresh(void) { return r_list[r_at++ & 4095]; }
uint8_t orig_get(uint16_t at) { return memory[at]; }
void orig_copy(uint8_t *to, uint16_t at, uint16_t n) { while (n--) *to++ = memory[at++]; }
void sound(uint8_t which, uint8_t with) { (void)which; (void)with; ++sounds; }
void voice(uint8_t which) { voices = which + 1; }
void tune(uint8_t which) { (void)which; }
void tune_room(uint8_t room) { (void)room; }
void tune_off(void) {}
int state_size(void) { return sizeof(state_t); }
void room_enter(void);
