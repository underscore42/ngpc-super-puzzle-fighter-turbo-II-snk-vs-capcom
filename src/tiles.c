/* tiles.c — Tile data arrays and installation
 * Packed 2bpp format: each row is one u16
 * bits 15,14 = pixel 0 (leftmost) ... bits 1,0 = pixel 7
 * Pixel values: 0=transparent, 1=bright, 2=mid, 3=dark
 */

#include "ngpc.h"
#include "library.h"
#include "tiles.h"

/* ============================================================
 * Gem tile — diamond/crystal shape
 * Colour comes from palette selection, not tile data
 * ============================================================ */
static const u16 gem_normal[8] = {
    0x0180,  /* ......##...... -> ..0110.. */
    0x07E0,  /* ....######.... -> .011110. */
    0x1FF8,  /* ..##########.. -> 01111110 */
    0x7FFE,  /* ############## -> 11111111 (approximated: 01111111 11111110) */
    0x7FFE,  /* 01111111 11111110 */
    0x1FF8,  /* 01111110 */
    0x07E0,  /* .011110. */
    0x0180   /* ..0110.. */
};

/* Power gem — solid filled square with highlight */
static const u16 gem_power[8] = {
    0x5555,  /* 01010101 — all colour 1 */
    0x5565,  /* 01010101 01100101 — highlight pixel */
    0x5555,
    0x5555,
    0x5555,
    0x5555,
    0xAAAA,  /* 10101010 — all colour 2 (darker edge) */
    0xAAAA
};

/* Crash gem — star/burst pattern */
static const u16 gem_crash[8] = {
    0x0660,  /* ..0##0.. */
    0x1818,  /* .##..##. */
    0x6006,  /* ##....## */
    0x8181,  /* #......# (using colour 2) */
    0x8181,
    0x6006,
    0x1818,
    0x0660
};

/* Crash gem frame 2 — inverted pattern for flashing */
static const u16 gem_crash2[8] = {
    0xF99F,
    0xE7E7,
    0x9FF9,
    0x7E7E,
    0x7E7E,
    0x9FF9,
    0xE7E7,
    0xF99F
};

/* Garbage gem — flat grey block */
static const u16 gem_garbage[8] = {
    0xFFFF,  /* all colour 3 (darkest) top row */
    0x5555,  /* all colour 1 */
    0x5555,
    0x5555,
    0x5555,
    0x5555,
    0x5555,
    0xFFFF   /* all colour 3 bottom row */
};

/* Locked garbage — X pattern over grey */
static const u16 gem_locked[8] = {
    0xFFFF,
    0x7D5F,  /* colour 1 with colour 3 diagonals */
    0x5F7D,
    0x57D5,
    0x57D5,
    0x5F7D,
    0x7D5F,
    0xFFFF
};

/* Clear animation — dissolving */
static const u16 gem_clear[8] = {
    0x0000,
    0x0140,
    0x0000,
    0x4010,
    0x0100,
    0x0000,
    0x1004,
    0x0000
};

/* ============================================================
 * Border tiles
 * ============================================================ */

/* Horizontal bar */
static const u16 border_h[8] = {
    0x0000,
    0x0000,
    0x0000,
    0x5555,  /* solid line colour 1 */
    0xAAAA,  /* solid line colour 2 */
    0x0000,
    0x0000,
    0x0000
};

/* Vertical bar */
static const u16 border_v[8] = {
    0x0600,  /* ..##.... */
    0x0600,
    0x0600,
    0x0600,
    0x0600,
    0x0600,
    0x0600,
    0x0600
};

/* Top-left corner */
static const u16 border_tl[8] = {
    0x0000,
    0x0000,
    0x0000,
    0x07FE,  /* .0111111 11111110 */
    0x0600,  /* .0##0000 */
    0x0600,
    0x0600,
    0x0600
};

/* Top-right corner */
static const u16 border_tr[8] = {
    0x0000,
    0x0000,
    0x0000,
    0x5554,  /* 01010101 01010100 */
    0x0004,  /* ......01 */
    0x0004,
    0x0004,
    0x0004
};

/* Bottom-left corner */
static const u16 border_bl[8] = {
    0x0600,
    0x0600,
    0x0600,
    0x07FE,
    0x0000,
    0x0000,
    0x0000,
    0x0000
};

/* Bottom-right corner */
static const u16 border_br[8] = {
    0x0004,
    0x0004,
    0x0004,
    0x5554,
    0x0000,
    0x0000,
    0x0000,
    0x0000
};

/* HUD meter segment (filled) */
static const u16 hud_meter[8] = {
    0x0000,
    0x5555,
    0x5555,
    0x5555,
    0x5555,
    0x5555,
    0x5555,
    0x0000
};

/* HUD meter segment (empty) */
static const u16 hud_meter_e[8] = {
    0x0000,
    0x5001,  /* border only */
    0x4001,
    0x4001,
    0x4001,
    0x4001,
    0x5001,
    0x0000
};

/* ============================================================
 * Install all custom tiles into tile RAM
 * ============================================================ */
void tiles_install(void)
{
    /* InstallTileSetAt(data, len_in_words, offset_tile)
     * One tile = 8 words (8 rows × 1 u16 per row)
     */

    InstallTileSetAt((u16*)gem_normal,   8, TILE_GEM_NORMAL);
    InstallTileSetAt((u16*)gem_power,    8, TILE_GEM_POWER);
    InstallTileSetAt((u16*)gem_crash,    8, TILE_GEM_CRASH);
    InstallTileSetAt((u16*)gem_crash2,   8, TILE_GEM_CRASH2);
    InstallTileSetAt((u16*)gem_garbage,  8, TILE_GEM_GARBAGE);
    InstallTileSetAt((u16*)gem_locked,   8, TILE_GEM_LOCKED);
    InstallTileSetAt((u16*)gem_clear,    8, TILE_GEM_CLEAR);

    InstallTileSetAt((u16*)border_h,     8, TILE_BORDER_H);
    InstallTileSetAt((u16*)border_v,     8, TILE_BORDER_V);
    InstallTileSetAt((u16*)border_tl,    8, TILE_BORDER_TL);
    InstallTileSetAt((u16*)border_tr,    8, TILE_BORDER_TR);
    InstallTileSetAt((u16*)border_bl,    8, TILE_BORDER_BL);
    InstallTileSetAt((u16*)border_br,    8, TILE_BORDER_BR);

    InstallTileSetAt((u16*)hud_meter,    8, TILE_HUD_METER);
    InstallTileSetAt((u16*)hud_meter_e,  8, TILE_HUD_METER_E);
}
