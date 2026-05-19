/* save.h — Save data: high scores + unlock flags */

#ifndef SAVE_H
#define SAVE_H

#include "ngpc.h"

void save_init(void);
u16  save_get_highscore(void);
void save_set_highscore(u16 score);
u8   save_is_team_cleared(u8 team);
void save_set_team_cleared(u8 team);
u8   save_is_cotton_unlocked(void);

#endif
