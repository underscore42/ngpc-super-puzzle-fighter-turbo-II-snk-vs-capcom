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
 * Title screen
 * ============================================================ */
static void title_init(void)
{
    ClearScreen(SCR_1_PLANE);
    ClearScreen(SCR_2_PLANE);

    /* Set HUD palette: white text on black */
    SetPalette(SCR_1_PLANE, 0, 0,
        RGB(15, 15, 15),
        RGB(10, 10, 10),
        RGB(6, 6, 6));

    /* Title text */
    PrintString(SCR_1_PLANE, 0, 1, 2, "SUPER  PUZZLE");
    PrintString(SCR_1_PLANE, 0, 3, 4, "FIGHTER!!");

    /* Subtitle */
    PrintString(SCR_1_PLANE, 0, 1, 7, "CAPCOM  VS  SNK");

    /* Prompt */
    PrintString(SCR_1_PLANE, 0, 3, 14, "PRESS A BUTTON");

    /* Version */
    PrintString(SCR_1_PLANE, 0, 6, 17, "V0.2");

    frame_count = 0;
}

static void title_update(void)
{
    /* Blink the prompt every 30 frames */
    frame_count++;
    if (frame_count == 30)
    {
        PrintString(SCR_1_PLANE, 0, 3, 14, "              ");
    }
    else if (frame_count >= 60)
    {
        PrintString(SCR_1_PLANE, 0, 3, 14, "PRESS A BUTTON");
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

static void charsel_init(void)
{
    ClearScreen(SCR_1_PLANE);

    PrintString(SCR_1_PLANE, 0, 2, 1, "SELECT  TEAM");

    PrintString(SCR_1_PLANE, 0, 0, 4, "> TEAM CAPCOM");
    PrintString(SCR_1_PLANE, 0, 2, 6, "SAKURA");
    PrintString(SCR_1_PLANE, 0, 2, 7, "FELICIA");
    PrintString(SCR_1_PLANE, 0, 2, 8, "MORRIGAN");
    PrintString(SCR_1_PLANE, 0, 2, 9, "CHUN-LI");

    PrintString(SCR_1_PLANE, 0, 0, 11, "  TEAM SNK");
    PrintString(SCR_1_PLANE, 0, 2, 13, "MAI");
    PrintString(SCR_1_PLANE, 0, 2, 14, "YURI");
    PrintString(SCR_1_PLANE, 0, 2, 15, "LEONA");
    PrintString(SCR_1_PLANE, 0, 2, 16, "ATHENA");

    selected_team = 0;
}

static void charsel_update(void)
{
    if (pad_press & J_UP)   selected_team = 0;
    if (pad_press & J_DOWN) selected_team = 1;

    /* Draw cursor */
    PrintString(SCR_1_PLANE, 0, 0, 4,  "  ");
    PrintString(SCR_1_PLANE, 0, 0, 11, "  ");
    if (selected_team == 0)
        PrintString(SCR_1_PLANE, 0, 0, 4,  "> ");
    else
        PrintString(SCR_1_PLANE, 0, 0, 11, "> ");

    /* Confirm team */
    if (pad_press & J_A)
    {
        current_round = 0;
        current_level = 1;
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
            chars_update();
            break;

        case STATE_LEVELCLEAR:
            levelclear_update();
            chars_update();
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
