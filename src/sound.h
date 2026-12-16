/* sound.h — Sound effect IDs and functions */

#ifndef SOUND_H
#define SOUND_H

#include "ngpc.h"

#define SFX_DROP        0
#define SFX_ROTATE      1
#define SFX_CRASH       2
#define SFX_CHAIN       3
#define SFX_GARBAGE     4
#define SFX_POWER_GEM   5
#define SFX_ATTACK      6
#define SFX_HURT        7
#define SFX_KO          8
#define SFX_WIN         9
#define SFX_GAMEOVER    10
#define SFX_MENU_BLIP   11

void sound_init(void);
void sound_play(u8 sfx_id);
void sound_update(void);     /* call once a frame, right after WaitVsync() */
void sound_start_bgm(void);
void sound_stop_bgm(void);

#endif
