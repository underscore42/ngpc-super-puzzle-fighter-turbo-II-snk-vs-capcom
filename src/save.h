/* save.h — Flash save for high score */

#ifndef SAVE_H
#define SAVE_H

#include "ngpc.h"

void save_init(void);
u16  save_get_highscore(void);
void save_set_highscore(u16 score);

#endif
