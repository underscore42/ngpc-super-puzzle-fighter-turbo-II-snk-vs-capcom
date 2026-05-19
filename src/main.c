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

/* ============================================================
 * Globals
 * ============================================================ */
static u8 game_state;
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

/* ============================================================
 * Title screen — dark blue gradient, styled text
 * ============================================================ */
static void title_draw_gradient(void)
{
    /* Draw a dark blue gradient on scroll plane 2 using the arena tiles */
    /* Arena gradient already goes dark purple -> dark ground */
    /* Just install and draw it */
    tiles_install_arena();
    arena_draw();
}

static void title_init(void)
{
    u8 i;

    ClearScreen(SCR_1_PLANE);
    ClearScreen(SCR_2_PLANE);
    SetBackgroundColour(RGB(3, 5, 10));

    /* Clear all sprites */
    for (i = 0; i < 64; i++) UnsetSprite(i);

    /* Title text palettes */
    SetPalette(SCR_1_PLANE, 0, 0,
        RGB(15, 15, 15), RGB(10, 10, 10), RGB(6, 6, 6));
    SetPalette(SCR_1_PLANE, 1, 0,
        RGB(15, 14, 4), RGB(12, 10, 2), RGB(8, 6, 0));
    SetPalette(SCR_1_PLANE, 2, 0,
        RGB(15, 4, 8), RGB(12, 2, 5), RGB(8, 0, 3));
    SetPalette(SCR_1_PLANE, 3, 0,
        RGB(4, 14, 15), RGB(2, 10, 12), RGB(0, 6, 8));

    /* Title layout */
    PrintString(SCR_1_PLANE, 1, 6, 3, "SUPER");
    PrintString(SCR_1_PLANE, 2, 1, 5, "PUZZLE  FIGHTER");
    PrintString(SCR_1_PLANE, 3, 1, 8, "SNK");
    PrintString(SCR_1_PLANE, 1, 6, 8, "VS");
    PrintString(SCR_1_PLANE, 3, 11, 8, "CAPCOM");

    PrintString(SCR_1_PLANE, 0, 4, 12, "A:  START");
    PrintString(SCR_1_PLANE, 0, 4, 14, "B:  SCORES");
    PrintString(SCR_1_PLANE, 0, 2, 17, "PRESS  A  OR  B");
    PrintString(SCR_1_PLANE, 0, 8, 18, "V0.5");

    frame_count = 0;
}

static void title_update(void)
{
    /* Blink prompt */
    frame_count++;
    if (frame_count == 30)
    {
        PrintString(SCR_1_PLANE, 0, 2, 17, "               ");
    }
    else if (frame_count >= 60)
    {
        PrintString(SCR_1_PLANE, 0, 2, 17, "PRESS  A  OR  B");
        frame_count = 0;
    }

    if (pad_press & J_A)
    {
        game_state = STATE_CHARSEL;
        charsel_init();
    }
}

/* ============================================================
 * Team select — Capcom vs SNK
 * ============================================================ */
static u8 selected_team;    /* 0=Capcom, 1=SNK */
static u8 current_round;    /* 0-3, which opponent */

/* Opponent order: if you pick Capcom, fight SNK team in order */
static const u8 capcom_team[4] = { 0, 1, 2, 3 };   /* Sakura,Felicia,Morrigan,Chun-Li */
static const u8 snk_team[4]    = { 4, 5, 6, 7 };   /* Mai,Yuri,Leona,Athena */

static const char * const char_names[8] = {
    "SAKURA  ", "FELICIA ", "MORRIGAN", "CHUN-LI ",
    "MAI     ", "YURI    ", "LEONA   ", "ATHENA  "
};

static u8 get_p1_char(void)
{
    /* P1 is first character of their team */
    if (selected_team == 0)
        return capcom_team[current_round < 4 ? 0 : current_round];
    else
        return snk_team[current_round < 4 ? 0 : current_round];
}

static u8 get_vs_char(void)
{
    /* VS is the opponent from the other team */
    if (selected_team == 0)
        return snk_team[current_round];
    else
        return capcom_team[current_round];
}

static void charsel_hide_sprites(void)
{
    u8 i;
    for (i = 0; i < 64; i++)
    {
        UnsetSprite(i);
    }
}

static void charsel_show_team_sprites(void)
{
    u8 i;
    u8 spr;
    u8 tx;
    u8 ty;
    u8 idx;
    u8 char_id;
    u8 px;
    u8 py;

    /* Each fighter uses only 4 sprites (middle 2x2 = core body) */
    /* 8 fighters × 4 = 32 sprites, starting at sprite 8 = sprites 8-39 */

    /* Capcom team: left side */
    SetPalette(SPRITE_PLANE, SPAL_P1, 0,
        RGB(15,15,15), RGB(6,6,12), RGB(3,3,6));

    spr = 8;
    for (i = 0; i < 4; i++)
    {
        char_id = capcom_team[i];
        tiles_install_fighter(char_id, TILE_FIGHTER_BASE + (i * TILES_PER_FIGHTER));

        px = (i % 2) * 32 + 4;
        py = (i / 2) * 36 + 36;

        /* Show only tile rows 1-2, cols 0-1 (the body center) */
        for (ty = 1; ty <= 2; ty++)
        {
            for (tx = 0; tx < 2; tx++)
            {
                idx = ty * CHAR_TILES_W + tx;
                SetSprite(spr,
                    TILE_FIGHTER_BASE + (i * TILES_PER_FIGHTER) + idx,
                    0, px + tx * 8, py + (ty - 1) * 8, SPAL_P1);
                SpriteControl(spr, SPR_FRONT, 0);
                spr++;
            }
        }
    }

    /* SNK team: right side */
    SetPalette(SPRITE_PLANE, SPAL_VS, 0,
        RGB(15,15,15), RGB(12,6,6), RGB(6,3,3));

    for (i = 0; i < 4; i++)
    {
        char_id = snk_team[i];
        tiles_install_fighter(char_id, TILE_FIGHTER_BASE + ((i + 4) * TILES_PER_FIGHTER));

        px = (i % 2) * 32 + 100;
        py = (i / 2) * 36 + 36;

        for (ty = 1; ty <= 2; ty++)
        {
            for (tx = 0; tx < 2; tx++)
            {
                idx = ty * CHAR_TILES_W + tx;
                SetSprite(spr,
                    TILE_FIGHTER_BASE + ((i + 4) * TILES_PER_FIGHTER) + idx,
                    0, px + tx * 8, py + (ty - 1) * 8, SPAL_VS);
                SpriteControl(spr, SPR_FRONT, 0);
                spr++;
            }
        }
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

    /* Clear all sprites first */
    for (i = 0; i < 64; i++) UnsetSprite(i);

    team_list = (team == 0) ? capcom_team : snk_team;
    pal = (team == 0) ? SPAL_P1 : SPAL_VS;

    /* Set palette for the team */
    if (team == 0)
    {
        SetPalette(SPRITE_PLANE, pal, 0,
            RGB(15,15,15), RGB(7,7,14), RGB(3,3,8));
    }
    else
    {
        SetPalette(SPRITE_PLANE, pal, 0,
            RGB(15,15,15), RGB(14,7,7), RGB(8,3,3));
    }

    /* Show 4 fighters across the screen, full size */
    /* 4 fighters at x = 4, 44, 84, 124 (spaced 40px apart) */
    spr = 0;
    for (i = 0; i < 4; i++)
    {
        char_id = team_list[i];
        tiles_install_fighter(char_id, TILE_FIGHTER_BASE + (i * TILES_PER_FIGHTER));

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
    changed = 0;

    if ((pad_press & J_LEFT) && selected_team != 0)
    {
        selected_team = 0;
        changed = 1;
    }
    if ((pad_press & J_RIGHT) && selected_team != 1)
    {
        selected_team = 1;
        changed = 1;
    }
    if ((pad_press & J_UP) && selected_team != 0)
    {
        selected_team = 0;
        changed = 1;
    }
    if ((pad_press & J_DOWN) && selected_team != 1)
    {
        selected_team = 1;
        changed = 1;
    }

    if (changed)
    {
        /* Swap displayed team */
        charsel_show_team(selected_team);

        /* Update team label and names */
        if (selected_team == 0)
        {
            PrintString(SCR_1_PLANE, 3, 5, 3, "CAPCOM");
            PrintString(SCR_1_PLANE, 0, 0, 14, "SAKURA FELICIA");
            PrintString(SCR_1_PLANE, 0, 0, 15, "MORRIGN CHUNLI");
        }
        else
        {
            PrintString(SCR_1_PLANE, 2, 7, 3, "SNK   ");
            PrintString(SCR_1_PLANE, 0, 0, 14, "MAI    YURI   ");
            PrintString(SCR_1_PLANE, 0, 0, 15, "LEONA  ATHENA ");
        }
    }

    /* Confirm team */
    if (pad_press & J_A)
    {
        charsel_hide_sprites();
        current_round = 0;
        current_level = 1;
        game_state = STATE_GAME;
        game_init(get_p1_char(), get_vs_char(), current_level);
    }

    if (pad_press & J_B)
    {
        charsel_hide_sprites();
        game_state = STATE_TITLE;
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
 * Game over
 * ============================================================ */
static void gameover_init(void)
{
    PrintString(SCR_1_PLANE, 0, 4, 8, "GAME  OVER");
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
}

static void levelclear_update(void)
{
    levelclear_timer++;

    if (pad_press & J_A)
    {
        current_round++;
        if (current_round >= 4)
        {
            /* Beat all 4 opponents — victory! */
            game_state = STATE_WIN;
            ClearScreen(SCR_1_PLANE);
            PrintString(SCR_1_PLANE, 0, 3, 4, "CONGRATULATIONS!");
            PrintString(SCR_1_PLANE, 0, 2, 7, "YOU ARE THE");
            PrintString(SCR_1_PLANE, 0, 2, 9, "PUZZLE CHAMPION!");
            PrintString(SCR_1_PLANE, 0, 3, 14, "PRESS A BUTTON");
            frame_count = 0;
        }
        else
        {
            /* Next opponent */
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

    /* Install sound driver */
    InstallSoundDriver();

    /* Install custom tiles */
    tiles_install();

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

        case STATE_CHARSEL:
            charsel_update();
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
