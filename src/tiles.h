/* tiles.h — Tile data and indices */

#ifndef TILES_H
#define TILES_H

#include "ngpc.h"

/* ============================================================
 * Tile indices in tile RAM
 * System font occupies 0-143
 * Custom tiles from 144+
 * ============================================================ */

/* Gem tiles */
#define TILE_GEM_NORMAL   144
#define TILE_GEM_POWER    145
#define TILE_GEM_CRASH    146    /* crash gem (flashing) */
#define TILE_GEM_CRASH2   147    /* crash gem frame 2 */
#define TILE_GEM_GARBAGE  148
#define TILE_GEM_LOCKED   149
#define TILE_GEM_CLEAR    150    /* clearing animation */

/* Border tiles */
#define TILE_BORDER_H     152    /* horizontal bar */
#define TILE_BORDER_V     153    /* vertical bar */
#define TILE_BORDER_TL    154    /* top-left corner */
#define TILE_BORDER_TR    155    /* top-right corner */
#define TILE_BORDER_BL    156    /* bottom-left corner */
#define TILE_BORDER_BR    157    /* bottom-right corner */

/* HUD tiles */
#define TILE_HUD_METER    160    /* special meter segment */
#define TILE_HUD_METER_E  161    /* empty meter segment */

/* Palette indices (matching game.h gem colours) */
#define PAL_HUD       0
#define PAL_FIRE      1
#define PAL_ICE       2
#define PAL_WIND      3
#define PAL_STAR      4
#define PAL_GARBAGE   5
#define PAL_BORDER    6

/* ============================================================
 * Functions
 * ============================================================ */
void tiles_install(void);

#endif
