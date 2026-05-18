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

    /* Fighter palettes are set dynamically in chars.c set_fighter_palette() */

    /* Scroll Plane 2 — gradient background palettes */
    /* Pal 0: sky (dark purple-blue gradient) */
    SetPalette(SCR_2_PLANE, 0, RGB(0,0,0), RGB(2,1,3), RGB(1,0,2), RGB(3,2,4));
    /* Pal 1: ground (dark brown/maroon) */
    SetPalette(SCR_2_PLANE, 1, RGB(0,0,0), RGB(2,1,1), RGB(1,1,1), RGB(1,0,0));
}

/* ============================================================
 * Init HUD — shows P1 name on left, VS name on right
 * ============================================================ */
void hud_init(u8 lv, u8 character)
{
    /* Top bar: P1 name, score, level, VS name */
    PrintString(SCR_1_PLANE, PAL_HUD, 0, 0, "SC");
    put_number(2, 0, 0, 5);

    PrintString(SCR_1_PLANE, PAL_HUD, 8, 0, "LV");
    put_number(10, 0, (u16)lv, 2);

    /* Next piece shown as sprites 2-3 in gems_draw_sprites() */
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

/* ============================================================
 * Character names above sprites — row 2 (above y=80 fighters)
 * Health bar at row 3
 * ============================================================ */
static const char * const char_full_names[8] = {
    "SAKURA  ", "FELICIA ", "MORRIGAN", "CHUN-LI ",
    "MAI     ", "YURI    ", "LEONA   ", "ATHENA  "
};

/* Right-justified name positions for each character */
static const u8 char_name_x[8] = {
    12, 12, 12, 12,   /* Capcom: SAKURA(12), FELICIA(12), MORRIGAN(12), CHUN-LI(12) */
    15, 16, 15, 14    /* SNK: MAI(15), YURI(16), LEONA(15), ATHENA(14) */
};

void hud_set_names(u8 p1_char, u8 vs_char)
{
    /* P1 name — left side, tile row 2 */
    if (p1_char < 8)
        PrintString(SCR_1_PLANE, PAL_HUD, 0, 2, char_full_names[p1_char]);
    /* VS name — right-justified at row 2 */
    if (vs_char < 8)
    {
        /* Clear the area first */
        PrintString(SCR_1_PLANE, PAL_HUD, 12, 2, "        ");
        PrintString(SCR_1_PLANE, PAL_HUD, char_name_x[vs_char], 2, char_full_names[vs_char]);
    }

    /* Initial health bars for both */
    hud_update_vs_health(100);
    hud_update_p1_health(100);
}

/* ============================================================
 * Health bars — P1 at left (0-4, row 3), VS at right (14-18, row 3)
 * ============================================================ */
static u8 vs_max_health;

void hud_update_p1_health(u8 health)
{
    u8 i;
    u8 filled;

    filled = health / 20;
    if (health > 0 && filled == 0) filled = 1;

    for (i = 0; i < 5; i++)
    {
        if (i < filled)
            PutTile(SCR_1_PLANE, PAL_WIND, i, 3, TILE_HUD_METER);
        else
            PutTile(SCR_1_PLANE, PAL_HUD, i, 3, TILE_HUD_METER_E);
    }
}

void hud_update_vs_health(u8 health)
{
    u8 i;
    u8 filled;

    filled = health / 20;
    if (health > 0 && filled == 0) filled = 1;

    for (i = 0; i < 5; i++)
    {
        if (i < filled)
            PutTile(SCR_1_PLANE, PAL_FIRE, 14 + i, 3, TILE_HUD_METER);
        else
            PutTile(SCR_1_PLANE, PAL_HUD, 14 + i, 3, TILE_HUD_METER_E);
    }
}

/* ============================================================
 * KO! display — sprites 6 and 7 in center of screen
 * ============================================================ */
void hud_show_ko(void)
{
    /* K = tile 75, O = tile 79, ! = tile 33 from system font */
    /* Position: center of playfield */
    u8 cx;
    u8 cy;
    cx = (GRID_X + 2) * 8;
    cy = 7 * 8;

    SetSprite(6, 75, 0, cx, cy, PAL_FIRE);       /* K */
    SpriteControl(6, SPR_FRONT, 0);
    SetSprite(7, 79, 0, cx + 8, cy, PAL_FIRE);   /* O */
    SpriteControl(7, SPR_FRONT, 0);
}

void hud_hide_ko(void)
{
    UnsetSprite(6);
    UnsetSprite(7);
}
