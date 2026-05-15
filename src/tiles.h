/* tiles.h — Tile data and indices */

#ifndef TILES_H
#define TILES_H

#include "ngpc.h"

/* System font occupies 0-143. Custom tiles from 144+ */

/* Gem tiles */
#define TILE_GEM_NORMAL   144
#define TILE_GEM_POWER    145
#define TILE_GEM_CRASH    146
#define TILE_GEM_CRASH2   147
#define TILE_GEM_GARBAGE  148
#define TILE_GEM_LOCKED   149
#define TILE_GEM_CLEAR    150

/* Border tiles */
#define TILE_BORDER_H     152
#define TILE_BORDER_V     153
#define TILE_BORDER_TL    154
#define TILE_BORDER_TR    155
#define TILE_BORDER_BL    156
#define TILE_BORDER_BR    157

/* HUD tiles */
#define TILE_HUD_METER    160
#define TILE_HUD_METER_E  161

/* Character sprite tiles: Cotton 24x32=12 tiles, Silk 16x16=4 tiles */
#define TILE_COTTON_BASE  200
#define TILE_SILK_BASE    216

#define CHAR_TILES_W   3    /* 24/8 */
#define CHAR_TILES_H   4    /* 32/8 */
#define CHEER_TILES_W  2    /* 16/8 */
#define CHEER_TILES_H  2    /* 16/8 */
#define CHAR_TILE_COUNT   12  /* 3x4 */
#define CHEER_TILE_COUNT  4   /* 2x2 */

/* Scroll palette indices */
#define PAL_HUD       0
#define PAL_FIRE      1
#define PAL_ICE       2
#define PAL_WIND      3
#define PAL_STAR      4
#define PAL_GARBAGE   5
#define PAL_BORDER    6

/* Sprite palette indices */
#define SPAL_COTTON   7
#define SPAL_APPLI    8
#define SPAL_SILK     9
#define SPAL_NEEDLE   10
#define SPAL_WOOL     11

void tiles_install(void);
void tiles_install_character(u8 character);

/* Tile emptiness flags (1=has content, 0=empty/transparent) */
extern const u8 cotton_tile_used[12];
extern const u8 silk_tile_used[4];

#endif
