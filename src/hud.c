/* hud.c — HUD rendering and palette setup */

#include "ngpc.h"
#include "library.h"
#include "hud.h"
#include "tiles.h"
#include "game.h"

/* ============================================================
 * Digit rendering helper
 * Renders unsigned number at tile position using system font
 * System font: '0' = tile 48, '1' = tile 49, etc.
 * ============================================================ */
static void put_number(u8 x, u8 y, u16 val, u8 digits)
{
    u8 i;
    u8 d;
    u16 v;

    v = val;
    for (i = digits; i > 0; i--)
    {
        d = (u8)(v % 10);
        PutTile(SCR_1_PLANE, PAL_HUD, x + i - 1, y, 48 + d);
        v = v / 10;
    }
}

/* ============================================================
 * Install all palettes
 * ============================================================ */
void hud_install_palettes(void)
{
    /* Scroll Plane 1 palettes */
    SetPalette(SCR_1_PLANE, PAL_HUD,     0, RGB(15,15,15), RGB(10,10,10), RGB(5,5,5));
    SetPalette(SCR_1_PLANE, PAL_FIRE,    0, RGB(15,5,0),   RGB(12,3,0),   RGB(8,1,0));
    SetPalette(SCR_1_PLANE, PAL_ICE,     0, RGB(4,8,15),   RGB(2,5,12),   RGB(0,2,8));
    SetPalette(SCR_1_PLANE, PAL_WIND,    0, RGB(4,15,6),   RGB(2,12,3),   RGB(0,8,1));
    SetPalette(SCR_1_PLANE, PAL_STAR,    0, RGB(15,14,2),  RGB(12,11,0),  RGB(8,7,0));
    SetPalette(SCR_1_PLANE, PAL_GARBAGE, 0, RGB(8,8,8),    RGB(5,5,5),    RGB(3,3,3));
    SetPalette(SCR_1_PLANE, PAL_BORDER,  0, RGB(6,4,12),   RGB(4,2,8),    RGB(2,1,4));

    /* Sprite palettes — match scroll palettes for falling gems */
    SetPalette(SPRITE_PLANE, PAL_FIRE,    0, RGB(15,5,0),   RGB(12,3,0),   RGB(8,1,0));
    SetPalette(SPRITE_PLANE, PAL_ICE,     0, RGB(4,8,15),   RGB(2,5,12),   RGB(0,2,8));
    SetPalette(SPRITE_PLANE, PAL_WIND,    0, RGB(4,15,6),   RGB(2,12,3),   RGB(0,8,1));
    SetPalette(SPRITE_PLANE, PAL_STAR,    0, RGB(15,14,2),  RGB(12,11,0),  RGB(8,7,0));
    SetPalette(SPRITE_PLANE, PAL_GARBAGE, 0, RGB(8,8,8),    RGB(5,5,5),    RGB(3,3,3));

    /* Character sprite palettes
     * png2sprite 2bpp mapping: 1=brightest, 2=mid, 3=darkest
     * Cotton: bright=skin, mid=blue outfit, dark=red hair/outline
     * Appli: bright=skin, mid=purple outfit, dark=blonde hair/outline
     * Silk: bright=light green wings, mid=green body, dark=dark green/blue
     * Needle: bright=light, mid=dark body, dark=outline
     */
    SetPalette(SPRITE_PLANE, SPAL_COTTON, 0,
        RGB(15,12,10),   /* col1: skin (brightest) */
        RGB(3,5,12),     /* col2: blue outfit (mid) */
        RGB(10,3,3));    /* col3: red hair/outline (darkest) */

    SetPalette(SPRITE_PLANE, SPAL_APPLI, 0,
        RGB(15,13,8),    /* col1: skin/blonde (brightest) */
        RGB(10,3,10),    /* col2: purple outfit (mid) */
        RGB(6,2,8));     /* col3: dark purple/outline (darkest) */

    SetPalette(SPRITE_PLANE, SPAL_SILK, 0,
        RGB(8,15,8),     /* col1: bright green (brightest) */
        RGB(4,10,5),     /* col2: mid green body (mid) */
        RGB(2,6,8));     /* col3: dark teal/outline (darkest) */

    SetPalette(SPRITE_PLANE, SPAL_NEEDLE, 0,
        RGB(12,10,12),   /* col1: light (brightest) */
        RGB(6,4,8),      /* col2: dark purple body (mid) */
        RGB(3,2,4));     /* col3: outline (darkest) */

    /* Scroll Plane 2 — night sky background */
    SetPalette(SCR_2_PLANE, 0, RGB(0,0,2), RGB(1,1,4), RGB(2,2,6), RGB(0,0,0));
    SetPalette(SCR_2_PLANE, 1, 0, RGB(15,15,12), RGB(8,8,10), RGB(4,4,6));
}

/* ============================================================
 * Init HUD
 * ============================================================ */
void hud_init(u8 lv, u8 character)
{
    /* Top bar: SCORE and LEVEL */
    PrintString(SCR_1_PLANE, PAL_HUD, 0, 0, "SC");
    put_number(2, 0, 0, 5);

    PrintString(SCR_1_PLANE, PAL_HUD, 9, 0, "LV");
    put_number(11, 0, (u16)lv, 2);

    /* Character name */
    if (character == 0)
    {
        PrintString(SCR_1_PLANE, PAL_HUD, 14, 0, "COTTON");
    }
    else
    {
        PrintString(SCR_1_PLANE, PAL_HUD, 14, 0, "APPLI ");
    }

    /* NEXT piece label */
    PrintString(SCR_1_PLANE, PAL_HUD, 0, 15, "NX");
}

/* ============================================================
 * Update score display
 * ============================================================ */
void hud_update_score(u16 sc)
{
    put_number(2, 0, sc, 5);
}

/* ============================================================
 * Update level display
 * ============================================================ */
void hud_update_level(u8 lv)
{
    put_number(11, 0, (u16)lv, 2);
}

/* ============================================================
 * Show chain counter (sprite-based, temporary)
 * ============================================================ */
void hud_show_chain(u8 ch)
{
    u8 px;
    u8 py;

    if (ch < 2) return;

    /* Show chain number as sprite at right side of field */
    px = (GRID_X + GRID_COLS + 1) * 8;
    py = 10 * 8;  /* middle-ish */

    /* Use system font tile for digit + 'x' */
    SetSprite(4, 48 + ch, 0, px, py, PAL_HUD);
    SpriteControl(4, SPR_FRONT, 0);
    SetSprite(5, 120, 0, px + 8, py, PAL_HUD);  /* 'x' = tile 120 */
    SpriteControl(5, SPR_FRONT, 0);

    /* TODO: add timer to hide chain display after ~30 frames */
}
