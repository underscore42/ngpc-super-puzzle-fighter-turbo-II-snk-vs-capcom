/* tiles.h — Tile data and indices for Puzzle Fighter CvS */

#ifndef TILES_H
#define TILES_H

#include "ngpc.h"

/* Gem tiles (144-150) */
#define TILE_GEM_NORMAL   144
#define TILE_GEM_POWER    145
#define TILE_GEM_CRASH    146
#define TILE_GEM_CRASH2   147
#define TILE_GEM_GARBAGE  148
#define TILE_GEM_LOCKED   149
#define TILE_GEM_CLEAR    150

/* Border tiles (152-157) */
#define TILE_BORDER_H     152
#define TILE_BORDER_V     153
#define TILE_BORDER_TL    154
#define TILE_BORDER_TR    155
#define TILE_BORDER_BL    156
#define TILE_BORDER_BR    157

/* HUD tiles (160-161) */
#define TILE_HUD_METER    160
#define TILE_HUD_METER_E  161

/* Fighter sprite tiles: 2 active at a time (P1 + VS) */
#define TILE_FIGHTER_BASE 256
#define TILES_PER_FIGHTER 12

/* Character IDs */
#define CHAR_SAKURA   0
#define CHAR_FELICIA  1
#define CHAR_MORRIGAN 2
#define CHAR_CHUNLI   3
#define CHAR_MAI      4
#define CHAR_YURI     5
#define CHAR_LEONA    6
#define CHAR_ATHENA   7
#define CHAR_COTTON   8
#define CHAR_APPLI    9
#define CHAR_WOOL     10
#define CHAR_COUNT    11

/* Team IDs */
#define TEAM_CAPCOM   0
#define TEAM_SNK      1
#define TEAM_COTTON   2

/* Character tile grid = 24x32 = 3x4 */
#define CHAR_TILES_W   3
#define CHAR_TILES_H   4

/* Scroll palette indices */
#define PAL_HUD       0
#define PAL_FIRE      1
#define PAL_ICE       2
#define PAL_WIND      3
#define PAL_STAR      4
#define PAL_GARBAGE   5
#define PAL_BORDER    6

/* Sprite palette indices */
#define SPAL_P1       7
#define SPAL_VS       8
#define SPAL_GEM1     1
#define SPAL_GEM2     2
#define SPAL_GEM3     3
#define SPAL_GEM4     4

/* Portrait tiles for team select (24x24 = 9 tiles, loaded temporarily) */
#define TILE_PORTRAIT_BASE  300
#define TILES_PER_PORTRAIT  9

void tiles_install(void);
void tiles_install_fighter(u8 char_id, u16 tile_offset);
void tiles_install_fighter_frame(u8 char_id, u8 state, u8 frame, u16 tile_offset);
void tiles_install_portrait(u8 char_id, u16 tile_offset);
void tiles_install_title(void);
void title_draw(void);

/* State indices for animation lookup */
#define ANIM_IDLE     0
#define ANIM_ATTACK   1
#define ANIM_SPECIAL  2
#define ANIM_HURT     3
#define ANIM_WIN      4

/* Frame counts per character per state */
extern const u8 fighter_frame_count[8][5];

/* Tile emptiness flags per character */
extern const u8 fighter_tile_used[11][12];

/* Cotton team frame counts */
extern const u8 cotton_frame_count[3][5];

#endif
