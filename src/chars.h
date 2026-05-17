/* chars.h — Character sprites and animations */

#ifndef CHARS_H
#define CHARS_H

#include "ngpc.h"

void chars_init(u8 character);
void chars_init_vs(u8 character);
void chars_set_state(u8 state);
void chars_set_vs_state(u8 state);
void chars_update(void);

#define CHAR_IDLE     0
#define CHAR_ATTACK   1
#define CHAR_HURT     2
#define CHAR_WIN      3
#define CHAR_SPECIAL  4

#endif
