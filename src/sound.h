/* sound.h — Sound effect definitions */

#ifndef SOUND_H
#define SOUND_H

#include "ngpc.h"

#define SFX_GEM_LAND    0
#define SFX_ROTATE      1
#define SFX_CRASH       2
#define SFX_CHAIN       3
#define SFX_GARBAGE     4
#define SFX_POWER_GEM   5
#define SFX_LEVEL_CLEAR 6
#define SFX_WOOL_TAUNT  7
#define SFX_GAMEOVER    8
#define SFX_MENU_BLIP   9

void sound_play(u8 sfx_id);

#endif
