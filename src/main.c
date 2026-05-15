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
static u8 selected_char;   /* 0 = Cotton+Silk, 1 = Appli+Needle */
static u8 current_level;
static u16 frame_count;

/* Forward declarations */
static void title_init(void);
static void charsel_init(void);
static void gameover_init(void);
static void pause_init(void);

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
    PrintString(SCR_1_PLANE, 0, 2, 3, "MAGICAL NIGHT");
    PrintString(SCR_1_PLANE, 0, 2, 5, "COTTON & SILK");

    /* Subtitle */
    PrintString(SCR_1_PLANE, 0, 3, 8, "PUZZLE FIGHTER");

    /* Prompt */
    PrintString(SCR_1_PLANE, 0, 3, 14, "PRESS A BUTTON");

    /* Version */
    PrintString(SCR_1_PLANE, 0, 6, 17, "V0.1");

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
 * Character select (placeholder)
 * ============================================================ */
static void charsel_init(void)
{
    ClearScreen(SCR_1_PLANE);

    PrintString(SCR_1_PLANE, 0, 2, 2, "SELECT PLAYER");
    PrintString(SCR_1_PLANE, 0, 1, 6, "> COTTON + SILK");
    PrintString(SCR_1_PLANE, 0, 1, 8, "  APPLI + NEEDLE");

    selected_char = 0;
}

static void charsel_update(void)
{
    /* Move cursor */
    if (pad_press & J_UP)
    {
        selected_char = 0;
    }
    if (pad_press & J_DOWN)
    {
        selected_char = 1;
    }

    /* Draw cursor */
    PrintString(SCR_1_PLANE, 0, 1, 6, "  ");
    PrintString(SCR_1_PLANE, 0, 1, 8, "  ");
    if (selected_char == 0)
    {
        PrintString(SCR_1_PLANE, 0, 1, 6, "> ");
    }
    else
    {
        PrintString(SCR_1_PLANE, 0, 1, 8, "> ");
    }

    /* Confirm */
    if (pad_press & J_A)
    {
        current_level = 1;
        game_state = STATE_GAME;
        game_init(selected_char, current_level);
    }

    /* Back */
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
}

static void gameover_update(void)
{
    if (pad_press & J_A)
    {
        game_state = STATE_GAME;
        game_init(selected_char, current_level);
    }
    if (pad_press & J_B)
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
            if (game_is_over())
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
            /* TODO: transition to next level / wool taunt */
            break;

        case STATE_WIN:
            /* TODO: victory screen */
            break;

        default:
            game_state = STATE_TITLE;
            title_init();
            break;
        }
    }
}
