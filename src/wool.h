/* wool.h — Boss logic */

#ifndef WOOL_H
#define WOOL_H

#include "ngpc.h"

void wool_init(u8 boss_level);
void wool_taunt(void);
void wool_update(void);
u8   wool_is_defeated(void);

#endif
