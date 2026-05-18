/* hud.h — Score, level, meters display */

#ifndef HUD_H
#define HUD_H

#include "ngpc.h"

void hud_init(u8 level, u8 character);
void hud_install_palettes(void);
void hud_update_score(u16 score);
void hud_update_level(u8 level);
void hud_show_chain(u8 chain);
void hud_set_names(u8 p1_char, u8 vs_char);
void hud_update_vs_health(u8 health);
void hud_update_p1_health(u8 health);
void hud_show_ko(void);
void hud_hide_ko(void);

#endif
