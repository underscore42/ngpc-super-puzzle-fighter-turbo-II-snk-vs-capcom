/* main.c — Magical Night: Cotton & Silk
 * NGPC Puzzle Fighter
 * Entry point, state machine, main loop
 */

#define CARTHDR_IMPL
#include "carthdr.h"
#include "library.h"
#include "game.h"
#include "field.h"
#include "gems.h"
#include "chars.h"
#include "wool.h"
#include "hud.h"
#include "sound.h"
#include "save.h"
#include "tiles.h"
#include "save.h"

/* ============================================================
 * Game states
 * ============================================================ */
#define STATE_TITLE       0
#define STATE_CHARSEL     1
#define STATE_INTRO       2
#define STATE_WOOL_TAUNT  3
#define STATE_GAME        4
#define STATE_PAUSE       5
#define STATE_GAMEOVER    6
#define STATE_BOSS        7
#define STATE_WIN         8
#define STATE_LEVELCLEAR  9
#define STATE_MODESEL     10
#define STATE_CHARSEL1P   11

#define MODE_STORY        0
#define MODE_ENDLESS      1

/* ============================================================
 * Globals
 * ============================================================ */
static u8 game_state;
static u8 game_mode;
static u8 pad_cur;
static u8 pad_prev;
static u8 pad_press;
static u8 current_level;
static u16 frame_count;

/* Forward declarations */
static void title_init(void);
static void charsel_init(void);
static void gameover_init(void);
static void pause_init(void);
static void levelclear_init(void);
static void levelclear_update(void);
static void win_update(void);
static void modesel_init(void);
static void modesel_update(void);
static void charsel1p_init(void);
static void charsel1p_update(void);

/* ============================================================
 * Title screen — dark blue gradient, styled text
 * ============================================================ */

/* Konami code: UP UP DOWN DOWN LEFT RIGHT LEFT RIGHT B A */
static const u8 konami_code[10] = {
    J_UP, J_UP, J_DOWN, J_DOWN, J_LEFT, J_RIGHT, J_LEFT, J_RIGHT, J_B, J_A
};
static u8 konami_pos;

static void title_init(void)
{
    u8 i;

    ClearScreen(SCR_1_PLANE);
    ClearScreen(SCR_2_PLANE);
    SetBackgroundColour(RGB(4, 6, 12));

    /* Clear all sprites */
    for (i = 0; i < 64; i++) UnsetSprite(i);

    /* Title graphic palettes (6 palettes for the logo) */
    /* Pal 0: pink main */
    SetPalette(SCR_1_PLANE, 0, 0, RGB(14,3,10), RGB(9,1,4), RGB(14,11,12));
    /* Pal 1: shadow/dark */
    SetPalette(SCR_1_PLANE, 1, 0, RGB(5,2,4), RGB(6,4,8), RGB(9,1,4));
    /* Pal 2: yellow/gold */
    SetPalette(SCR_1_PLANE, 2, 0, RGB(14,14,6), RGB(7,7,3), RGB(15,13,3));
    /* Pal 3: cyan/teal */
    SetPalette(SCR_1_PLANE, 3, 0, RGB(4,13,15), RGB(1,8,10), RGB(9,8,0));
    /* Pal 4: pink+yellow mix */
    SetPalette(SCR_1_PLANE, 4, 0, RGB(14,3,10), RGB(14,14,6), RGB(14,11,12));
    /* Pal 5: pink+dark mix */
    SetPalette(SCR_1_PLANE, 5, 0, RGB(14,3,10), RGB(5,2,4), RGB(9,1,4));

    /* Pal 6: dark text for menu (readable against light blue bg) */
    SetPalette(SCR_1_PLANE, 6, 0, RGB(2,2,4), RGB(4,4,6), RGB(8,8,10));

    /* Install and draw the title graphic */
    tiles_install_title();
    title_draw();

    /* Menu text below the graphic (rows 15-18) */
    PrintString(SCR_1_PLANE, 6, 4, 15, "A:  START");
    PrintString(SCR_1_PLANE, 6, 4, 16, "B:  SCORES");

    /* Blinking prompt */
    PrintString(SCR_1_PLANE, 6, 2, 18, "PRESS  A  OR  B");

    frame_count = 0;
    konami_pos = 0;
}

static void title_update(void)
{
    /* Blink prompt */
    frame_count++;
    if (frame_count == 30)
    {
        PrintString(SCR_1_PLANE, 6, 2, 18, "               ");
    }
    else if (frame_count >= 60)
    {
        PrintString(SCR_1_PLANE, 6, 2, 18, "PRESS  A  OR  B");
        frame_count = 0;
    }

    /* Konami code check */
    if (pad_press)
    {
        if (pad_press & konami_code[konami_pos])
        {
            konami_pos++;
            if (konami_pos >= 10)
            {
                /* Unlocked! */
                save_set_team_cleared(0);
                save_set_team_cleared(1);
                konami_pos = 0;
                PrintString(SCR_1_PLANE, 6, 2, 18, "SECRET UNLOCKED!");
                frame_count = 0;
            }
        }
        else if (!(pad_press & J_A))
        {
            /* Wrong button (but don't reset on A since it also starts game) */
            konami_pos = 0;
        }
    }

    if (pad_press & J_A)
    {
        game_state = STATE_MODESEL;
        modesel_init();
    }
}

/* ============================================================
 * Team select — Capcom vs SNK (+ secret Cotton team)
 * ============================================================ */
static u8 selected_team;    /* 0=Capcom, 1=SNK, 2=Cotton */
static u8 current_round;    /* 0-3 (or 0-1 for Cotton) */
static u8 max_rounds;       /* 4 for CvS, 2 for Cotton */

/* Base team rosters */
static const u8 capcom_team[4] = { 0, 1, 2, 3 };
static const u8 snk_team[4]    = { 4, 5, 6, 7 };

/* Shuffled opponent order — regenerated each playthrough */
static u8 opponent_order[4];

/* Cotton team: Cotton+Silk vs Wool, Appli+Needle vs Wool */
static const u8 cotton_p1[2]   = { CHAR_COTTON, CHAR_APPLI };
static const u8 cotton_vs[2]   = { CHAR_WOOL, CHAR_WOOL };

static const char * const char_names[11] = {
    "SAKURA  ", "FELICIA ", "MORRIGAN", "CHUN-LI ",
    "MAI     ", "YURI    ", "LEONA   ", "ATHENA  ",
    "COTTON  ", "APPLI   ", "WOOL    "
};

static void shuffle_opponents(const u8 *src)
{
    /* Fisher-Yates shuffle using frame_count as seed */
    u8 i;
    u8 j;
    u8 tmp;
    u16 rng;

    rng = frame_count ^ 0xBEEF;
    for (i = 0; i < 4; i++)
    {
        opponent_order[i] = src[i];
    }
    for (i = 3; i > 0; i--)
    {
        rng = rng ^ (rng << 5);
        rng = rng ^ (rng >> 3);
        rng = rng ^ (rng << 7);
        j = (u8)(rng % (i + 1));
        tmp = opponent_order[i];
        opponent_order[i] = opponent_order[j];
        opponent_order[j] = tmp;
    }
}

static u8 get_p1_char(void)
{
    if (selected_team == 2)
        return cotton_p1[current_round < 2 ? current_round : 0];
    else if (selected_team == 0)
        return capcom_team[0];
    else
        return snk_team[0];
}

static u8 get_vs_char(void)
{
    if (selected_team == 2)
        return cotton_vs[current_round < 2 ? current_round : 0];
    /* Use shuffled opponent order */
    return opponent_order[current_round < 4 ? current_round : 0];
}

static void charsel_hide_sprites(void)
{
    u8 i;
    for (i = 0; i < 64; i++)
    {
        UnsetSprite(i);
    }
}

static void charsel_show_team(u8 team)
{
    u8 i;
    u8 spr;
    u8 tx;
    u8 ty;
    u8 idx;
    u8 char_id;
    u8 px;
    u8 py;
    const u8 *team_list;
    u8 pal;
    u8 count;

    for (i = 0; i < 64; i++) UnsetSprite(i);

    if (team == 0)
    {
        team_list = capcom_team; count = 4; pal = SPAL_P1;
        SetPalette(SPRITE_PLANE, pal, 0, RGB(15,15,15), RGB(7,7,14), RGB(3,3,8));
    }
    else if (team == 1)
    {
        team_list = snk_team; count = 4; pal = SPAL_VS;
        SetPalette(SPRITE_PLANE, pal, 0, RGB(15,15,15), RGB(14,7,7), RGB(8,3,3));
    }
    else
    {
        team_list = cotton_p1; count = 2; pal = SPAL_P1;
        SetPalette(SPRITE_PLANE, pal, 0, RGB(15,15,15), RGB(10,5,12), RGB(5,2,6));
        SetPalette(SPRITE_PLANE, SPAL_VS, 0, RGB(15,15,15), RGB(12,4,6), RGB(6,2,3));
    }

    spr = 0;
    for (i = 0; i < count; i++)
    {
        char_id = team_list[i];
        tiles_install_fighter(char_id, TILE_FIGHTER_BASE + (i * TILES_PER_FIGHTER));

        if (count == 2)
            px = i * 56 + 16;
        else
            px = i * 40 + 4;
        py = 48;

        for (ty = 0; ty < CHAR_TILES_H; ty++)
        {
            for (tx = 0; tx < CHAR_TILES_W; tx++)
            {
                idx = ty * CHAR_TILES_W + tx;
                if (fighter_tile_used[char_id][idx])
                {
                    SetSprite(spr,
                        TILE_FIGHTER_BASE + (i * TILES_PER_FIGHTER) + idx,
                        0, px + tx * 8, py + ty * 8, pal);
                    SpriteControl(spr, SPR_FRONT, 0);
                    spr++;
                }
            }
        }
    }

    /* Show Wool on right for Cotton team */
    if (team == 2)
    {
        tiles_install_fighter(CHAR_WOOL, TILE_FIGHTER_BASE + (2 * TILES_PER_FIGHTER));
        for (ty = 0; ty < CHAR_TILES_H; ty++)
        {
            for (tx = 0; tx < CHAR_TILES_W; tx++)
            {
                idx = ty * CHAR_TILES_W + tx;
                if (fighter_tile_used[CHAR_WOOL][idx])
                {
                    SetSprite(spr,
                        TILE_FIGHTER_BASE + (2 * TILES_PER_FIGHTER) + idx,
                        0, 120 + tx * 8, 48 + ty * 8, SPAL_VS);
                    SpriteControl(spr, SPR_FRONT, SPR_HFLIP);
                    spr++;
                }
            }
        }
    }
}

static void charsel_init(void)
{
    ClearScreen(SCR_1_PLANE);
    ClearScreen(SCR_2_PLANE);
    SetBackgroundColour(RGB(4, 6, 12));

    /* Band on scroll plane 2 (in front) */
    {
        u8 x;
        u8 y;
        SetPalette(SCR_2_PLANE, 0, RGB(4,6,12), RGB(4,6,12), RGB(4,6,12), RGB(4,6,12));
        SetPalette(SCR_2_PLANE, 1, RGB(12,13,15), RGB(12,13,15), RGB(12,13,15), RGB(12,13,15));
        FillScreen(SCR_2_PLANE, 0, 0);
        for (y = 4; y <= 13; y++)
        {
            for (x = 0; x < 20; x++)
            {
                PutTile(SCR_2_PLANE, 1, x, y, 0);
            }
        }
    }

    /* Text palettes */
    SetPalette(SCR_1_PLANE, 0, 0,
        RGB(15, 15, 15), RGB(10, 10, 10), RGB(6, 6, 6));
    SetPalette(SCR_1_PLANE, 1, 0,
        RGB(15, 14, 4), RGB(12, 10, 2), RGB(8, 6, 0));
    SetPalette(SCR_1_PLANE, 3, 0,
        RGB(4, 14, 15), RGB(2, 10, 12), RGB(0, 6, 8));
    SetPalette(SCR_1_PLANE, 2, 0,
        RGB(15, 4, 8), RGB(12, 2, 5), RGB(8, 0, 3));

    /* Header */
    PrintString(SCR_1_PLANE, 1, 2, 0, "SELECT  YOUR");
    PrintString(SCR_1_PLANE, 1, 5, 1, "TEAM!");

    /* Team label — changes with selection */
    PrintString(SCR_1_PLANE, 3, 5, 3, "CAPCOM");

    /* Character names under sprites */
    PrintString(SCR_1_PLANE, 0, 0, 14, "SAKURA FELICIA");
    PrintString(SCR_1_PLANE, 0, 0, 15, "MORRIGN CHUNLI");

    /* VS in center */
    PrintString(SCR_1_PLANE, 1, 9, 12, "VS");

    /* Controls */
    PrintString(SCR_1_PLANE, 0, 1, 17, "L/R: TEAM");
    PrintString(SCR_1_PLANE, 0, 12, 17, "A:OK");
    PrintString(SCR_1_PLANE, 0, 1, 18, "B:BACK");

    selected_team = 0;

    /* Show Capcom team full sprites */
    charsel_show_team(0);
}

static void charsel_update(void)
{
    u8 changed;
    u8 max_team;
    changed = 0;

    max_team = save_is_cotton_unlocked() ? 2 : 1;

    if ((pad_press & J_RIGHT) && selected_team < max_team)
    {
        selected_team++;
        changed = 1;
    }
    if ((pad_press & J_LEFT) && selected_team > 0)
    {
        selected_team--;
        changed = 1;
    }
    if ((pad_press & J_DOWN) && selected_team < max_team)
    {
        selected_team++;
        changed = 1;
    }
    if ((pad_press & J_UP) && selected_team > 0)
    {
        selected_team--;
        changed = 1;
    }

    if (changed)
    {
        charsel_show_team(selected_team);

        /* Update team label and names */
        PrintString(SCR_1_PLANE, 0, 0, 3, "                    ");
        PrintString(SCR_1_PLANE, 0, 0, 14, "                    ");
        PrintString(SCR_1_PLANE, 0, 0, 15, "                    ");

        if (selected_team == 0)
        {
            PrintString(SCR_1_PLANE, 3, 5, 3, "CAPCOM");
            PrintString(SCR_1_PLANE, 0, 0, 14, "SAKURA FELICIA");
            PrintString(SCR_1_PLANE, 0, 0, 15, "MORRIGN CHUNLI");
        }
        else if (selected_team == 1)
        {
            PrintString(SCR_1_PLANE, 2, 7, 3, "SNK");
            PrintString(SCR_1_PLANE, 0, 0, 14, "MAI    YURI");
            PrintString(SCR_1_PLANE, 0, 0, 15, "LEONA  ATHENA");
        }
        else
        {
            PrintString(SCR_1_PLANE, 1, 3, 3, "COTTON & SILK");
            PrintString(SCR_1_PLANE, 0, 1, 14, "COTTON   APPLI");
            PrintString(SCR_1_PLANE, 0, 4, 15, "VS  WOOL");
        }
    }

    /* Confirm team */
    if (pad_press & J_A)
    {
        charsel_hide_sprites();
        current_round = 0;
        current_level = 1;
        max_rounds = (selected_team == 2) ? 2 : 4;

        /* Shuffle opponent order for variety */
        if (selected_team == 0)
            shuffle_opponents(snk_team);
        else if (selected_team == 1)
            shuffle_opponents(capcom_team);

        game_state = STATE_GAME;
        sound_start_bgm();
        game_init(get_p1_char(), get_vs_char(), current_level);
    }

    if (pad_press & J_B)
    {
        charsel_hide_sprites();
        game_state = STATE_TITLE;
        sound_play(SFX_MENU_BLIP);
        title_init();
    }
}

/* ============================================================
 * Pause
 * ============================================================ */
static void pause_init(void)
{
    PrintString(SCR_1_PLANE, 0, 5, 9, "= PAUSED =");
}

static void pause_update(void)
{
    if (pad_press & J_OPTION)
    {
        /* Clear pause text and resume */
        PrintString(SCR_1_PLANE, 0, 5, 9, "           ");
        game_state = STATE_GAME;
    }
    if (pad_press & J_B)
    {
        game_state = STATE_TITLE;
        title_init();
    }
}

/* ============================================================
 * Mode select — Story Mode or Endless Mode
 * ============================================================ */
static u8 mode_cursor;

static void modesel_init(void)
{
    u8 i;
    ClearScreen(SCR_1_PLANE);
    ClearScreen(SCR_2_PLANE);
    SetBackgroundColour(RGB(4, 6, 12));
    for (i = 0; i < 64; i++) UnsetSprite(i);

    SetPalette(SCR_1_PLANE, 0, 0, RGB(15,15,15), RGB(10,10,10), RGB(6,6,6));
    SetPalette(SCR_1_PLANE, 1, 0, RGB(15,14,4), RGB(12,10,2), RGB(8,6,0));

    PrintString(SCR_1_PLANE, 1, 3, 2, "GAME  MODE");

    PrintString(SCR_1_PLANE, 0, 3, 6, "STORY  MODE");
    PrintString(SCR_1_PLANE, 0, 3, 8, "PICK A TEAM");
    PrintString(SCR_1_PLANE, 0, 3, 9, "BEAT 4 RIVALS");

    PrintString(SCR_1_PLANE, 0, 3, 12, "ENDLESS MODE");
    PrintString(SCR_1_PLANE, 0, 3, 14, "PICK A FIGHTER");
    PrintString(SCR_1_PLANE, 0, 3, 15, "PLAY UNTIL KO");

    PrintString(SCR_1_PLANE, 0, 4, 18, "A:OK  B:BACK");

    mode_cursor = 0;
    PrintString(SCR_1_PLANE, 1, 1, 6, ">");
}

static void modesel_update(void)
{
    if (pad_press & (J_UP | J_LEFT))
    {
        mode_cursor = 0;
    }
    if (pad_press & (J_DOWN | J_RIGHT))
    {
        mode_cursor = 1;
    }

    PrintString(SCR_1_PLANE, 0, 1, 6, " ");
    PrintString(SCR_1_PLANE, 0, 1, 12, " ");
    if (mode_cursor == 0)
        PrintString(SCR_1_PLANE, 1, 1, 6, ">");
    else
        PrintString(SCR_1_PLANE, 1, 1, 12, ">");

    if (pad_press & J_A)
    {
        if (mode_cursor == 0)
        {
            game_mode = MODE_STORY;
            game_state = STATE_CHARSEL;
            charsel_init();
        }
        else
        {
            game_mode = MODE_ENDLESS;
            game_state = STATE_CHARSEL1P;
            charsel1p_init();
        }
    }

    if (pad_press & J_B)
    {
        game_state = STATE_TITLE;
        title_init();
    }
}

/* ============================================================
 * 1P Character select — pick individual fighter for Endless
 * ============================================================ */
static u8 charsel1p_cursor;
static u8 charsel1p_max;

static const char * const all_fighter_names[11] = {
    "SAKURA  ", "FELICIA ", "MORRIGAN", "CHUN-LI ",
    "MAI     ", "YURI    ", "LEONA   ", "ATHENA  ",
    "COTTON  ", "APPLI   ", "WOOL    "
};

static void charsel1p_init(void)
{
    u8 i;
    ClearScreen(SCR_1_PLANE);
    ClearScreen(SCR_2_PLANE);
    SetBackgroundColour(RGB(4, 6, 12));
    for (i = 0; i < 64; i++) UnsetSprite(i);

    SetPalette(SCR_1_PLANE, 0, 0, RGB(15,15,15), RGB(10,10,10), RGB(6,6,6));
    SetPalette(SCR_1_PLANE, 1, 0, RGB(15,14,4), RGB(12,10,2), RGB(8,6,0));
    SetPalette(SCR_1_PLANE, 3, 0, RGB(4,14,15), RGB(2,10,12), RGB(0,6,8));

    PrintString(SCR_1_PLANE, 1, 2, 0, "SELECT FIGHTER");

    /* Show all available fighters */
    PrintString(SCR_1_PLANE, 3, 1, 2, "CAPCOM");
    PrintString(SCR_1_PLANE, 0, 1, 3, "SAKURA");
    PrintString(SCR_1_PLANE, 0, 1, 4, "FELICIA");
    PrintString(SCR_1_PLANE, 0, 1, 5, "MORRIGAN");
    PrintString(SCR_1_PLANE, 0, 1, 6, "CHUN-LI");

    PrintString(SCR_1_PLANE, 3, 11, 2, "SNK");
    PrintString(SCR_1_PLANE, 0, 11, 3, "MAI");
    PrintString(SCR_1_PLANE, 0, 11, 4, "YURI");
    PrintString(SCR_1_PLANE, 0, 11, 5, "LEONA");
    PrintString(SCR_1_PLANE, 0, 11, 6, "ATHENA");

    /* Show Cotton team if unlocked */
    charsel1p_max = 7;
    if (save_is_cotton_unlocked())
    {
        charsel1p_max = 10;
        PrintString(SCR_1_PLANE, 1, 4, 8, "SECRET");
        PrintString(SCR_1_PLANE, 0, 1, 9, "COTTON");
        PrintString(SCR_1_PLANE, 0, 1, 10, "APPLI");
        PrintString(SCR_1_PLANE, 0, 11, 9, "WOOL");
    }

    PrintString(SCR_1_PLANE, 0, 2, 14, "ENDLESS MODE");
    PrintString(SCR_1_PLANE, 0, 2, 15, "PLAY UNTIL KO!");
    PrintString(SCR_1_PLANE, 0, 4, 18, "A:OK  B:BACK");

    charsel1p_cursor = 0;

    /* Show first fighter sprite */
    SetPalette(SPRITE_PLANE, SPAL_P1, 0, RGB(15,15,15), RGB(8,8,12), RGB(4,4,8));
    tiles_install_fighter(0, TILE_FIGHTER_BASE);
    {
        u8 tx;
        u8 ty;
        u8 idx;
        u8 spr;
        spr = 0;
        for (ty = 0; ty < CHAR_TILES_H; ty++)
        {
            for (tx = 0; tx < CHAR_TILES_W; tx++)
            {
                idx = ty * CHAR_TILES_W + tx;
                if (fighter_tile_used[0][idx])
                {
                    SetSprite(spr, TILE_FIGHTER_BASE + idx, 0,
                        68 + tx * 8, 80 + ty * 8, SPAL_P1);
                    SpriteControl(spr, SPR_FRONT, 0);
                    spr++;
                }
            }
        }
    }
}

static void charsel1p_show_fighter(u8 char_id)
{
    u8 i;
    u8 tx;
    u8 ty;
    u8 idx;
    u8 spr;

    for (i = 0; i < 32; i++) UnsetSprite(i);

    tiles_install_fighter(char_id, TILE_FIGHTER_BASE);
    spr = 0;
    for (ty = 0; ty < CHAR_TILES_H; ty++)
    {
        for (tx = 0; tx < CHAR_TILES_W; tx++)
        {
            idx = ty * CHAR_TILES_W + tx;
            if (fighter_tile_used[char_id][idx])
            {
                SetSprite(spr, TILE_FIGHTER_BASE + idx, 0,
                    68 + tx * 8, 80 + ty * 8, SPAL_P1);
                SpriteControl(spr, SPR_FRONT, 0);
                spr++;
            }
        }
    }

    /* Show name */
    PrintString(SCR_1_PLANE, 1, 5, 13, "          ");
    PrintString(SCR_1_PLANE, 1, 5, 13, all_fighter_names[char_id]);
}

static void charsel1p_update(void)
{
    u8 changed;
    changed = 0;

    if (pad_press & (J_RIGHT | J_DOWN))
    {
        if (charsel1p_cursor < charsel1p_max)
        {
            charsel1p_cursor++;
            changed = 1;
        }
    }
    if (pad_press & (J_LEFT | J_UP))
    {
        if (charsel1p_cursor > 0)
        {
            charsel1p_cursor--;
            changed = 1;
        }
    }

    if (changed)
    {
        charsel1p_show_fighter(charsel1p_cursor);
    }

    if (pad_press & J_A)
    {
        u8 i;
        for (i = 0; i < 64; i++) UnsetSprite(i);

        /* Start endless mode: P1 = selected, VS = random opponent */
        selected_team = 255;
        current_round = 0;
        current_level = 1;
        max_rounds = 255;  /* endless */
        game_state = STATE_GAME;
        /* Pick an opponent that's not the same as P1 */
        {
            u8 vs;
            vs = (charsel1p_cursor + 1) % 8;
            game_init(charsel1p_cursor, vs, current_level);
        }
    }

    if (pad_press & J_B)
    {
        u8 i;
        for (i = 0; i < 64; i++) UnsetSprite(i);
        game_state = STATE_MODESEL;
        modesel_init();
    }
}

/* ============================================================
 * Game over
 * ============================================================ */
static void gameover_init(void)
{
    PrintString(SCR_1_PLANE, 0, 4, 7, "GAME  OVER");
    sound_play(SFX_KO);

    if (game_mode == MODE_ENDLESS)
    {
        PrintString(SCR_1_PLANE, 0, 4, 9, "ROUND:");
        put_number(11, 9, (u16)(current_round + 1), 3);
        save_set_highscore(score);
    }

    PrintString(SCR_1_PLANE, 0, 3, 12, "A:RETRY B:QUIT");
    chars_set_state(CHAR_HURT);
    chars_set_vs_state(CHAR_WIN);
}

static void gameover_update(void)
{
    if (pad_press & J_A)
    {
        game_state = STATE_GAME;
        game_init(get_p1_char(), get_vs_char(), current_level);
    }
    if (pad_press & J_B)
    {
        game_state = STATE_TITLE;
        title_init();
    }
}

/* ============================================================
 * Level clear — advance to next opponent
 * ============================================================ */
static u8 levelclear_timer;

static void levelclear_init(void)
{
    levelclear_timer = 0;
    hud_show_ko();
    PrintString(SCR_1_PLANE, 0, 5, 8, "YOU  WIN!");
    PrintString(SCR_1_PLANE, 0, 4, 10, "PRESS  A");
    chars_set_state(CHAR_WIN);
    chars_set_vs_state(CHAR_HURT);
    sound_play(SFX_WIN);
}

static void levelclear_update(void)
{
    levelclear_timer++;

    if (pad_press & J_A)
    {
        current_round++;

        if (game_mode == MODE_ENDLESS)
        {
            /* Endless: next random opponent, level up, keep going */
            u8 p1;
            u8 vs;
            save_set_highscore(score);
            current_level++;
            if (current_level > 10) current_level = 10;
            p1 = player_char;
            vs = (player_char + current_round) % 8;
            if (vs == p1) vs = (vs + 1) % 8;
            game_state = STATE_GAME;
            game_init(p1, vs, current_level);
        }
        else if (current_round >= max_rounds)
        {
            /* Story: beat all opponents — victory! */
            save_set_team_cleared(selected_team);
            save_set_highscore(score);

            game_state = STATE_WIN;
            ClearScreen(SCR_1_PLANE);
            PrintString(SCR_1_PLANE, 0, 2, 3, "CONGRATULATIONS!");
            PrintString(SCR_1_PLANE, 0, 2, 6, "YOU ARE THE");
            PrintString(SCR_1_PLANE, 0, 2, 8, "PUZZLE CHAMPION!");

            if (save_is_cotton_unlocked())
            {
                PrintString(SCR_1_PLANE, 0, 1, 11, "SECRET TEAM");
                PrintString(SCR_1_PLANE, 0, 1, 12, "UNLOCKED!");
            }

            PrintString(SCR_1_PLANE, 0, 3, 16, "PRESS A BUTTON");
            frame_count = 0;
        }
        else
        {
            /* Story: next opponent */
            current_level = current_round + 1;
            game_state = STATE_GAME;
            game_init(get_p1_char(), get_vs_char(), current_level);
        }
    }
}

/* ============================================================
 * Victory screen
 * ============================================================ */
static void win_update(void)
{
    frame_count++;
    if (frame_count >= 60) frame_count = 0;

    if (frame_count == 0)
        PrintString(SCR_1_PLANE, 0, 3, 14, "PRESS A BUTTON");
    else if (frame_count == 30)
        PrintString(SCR_1_PLANE, 0, 3, 14, "              ");

    if (pad_press & J_A)
    {
        game_state = STATE_TITLE;
        title_init();
    }
}

/* ============================================================
 * Main entry point
 * ============================================================ */
void main(void)
{
    /* Hardware init */
    InitNGPC();
    SysSetSystemFont();
    SetBackgroundColour(RGB(0, 0, 0));

    /* Enable BG colour */
    *((u8*)0x8118) = 0x80;

    /* Install sound driver and effects */
    InstallSoundDriver();
    sound_init();

    /* Install custom tiles */
    tiles_install();

    /* Load save data (high scores, unlock flags) */
    save_init();

    /* Install palettes */
    hud_install_palettes();

    /* Start at title */
    game_state = STATE_TITLE;
    title_init();

    pad_prev = 0;

    /* Main loop */
    for (;;)
    {
        WaitVsync();

        /* Read input */
        pad_cur = JOYPAD & 0x7F;
        pad_press = pad_cur & ~pad_prev;
        pad_prev = pad_cur;

        /* State machine */
        switch (game_state)
        {
        case STATE_TITLE:
            title_update();
            break;

        case STATE_MODESEL:
            modesel_update();
            break;

        case STATE_CHARSEL:
            charsel_update();
            break;

        case STATE_CHARSEL1P:
            charsel1p_update();
            break;

        case STATE_GAME:
            game_update(pad_press);
            if (game_is_level_clear())
            {
                game_state = STATE_LEVELCLEAR;
                levelclear_init();
            }
            else if (game_is_over())
            {
                game_state = STATE_GAMEOVER;
                gameover_init();
            }
            else if (pad_press & J_OPTION)
            {
                game_state = STATE_PAUSE;
                pause_init();
            }
            break;

        case STATE_PAUSE:
            pause_update();
            break;

        case STATE_GAMEOVER:
            gameover_update();
            break;

        case STATE_LEVELCLEAR:
            levelclear_update();
            break;

        case STATE_WIN:
            win_update();
            break;

        default:
            game_state = STATE_TITLE;
            title_init();
            break;
        }
    }
}
