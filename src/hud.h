/* hud.h — Score, level, meters display */

#ifndef HUD_H
#define HUD_H

#include "ngpc.h"

void hud_init(u8 level, u8 character);
void hud_install_palettes(void);
void hud_update_score(u16 score);
void hud_update_level(u8 level);
void hud_show_chain(u8 chain);

#endif
