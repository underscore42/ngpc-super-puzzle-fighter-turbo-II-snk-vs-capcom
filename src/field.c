/* field.c — Playfield rendering
 * Draws the grid contents onto scroll plane 1 using PutTile
 */

#include "ngpc.h"
#include "library.h"
#include "field.h"
#include "game.h"
#include "tiles.h"

/* ============================================================
 * Init — draw the border frame and clear the field area
 * ============================================================ */
void field_init(void)
{
    u8 x;
    u8 y;

    ClearScreen(SCR_1_PLANE);
    ClearScreen(SCR_2_PLANE);

    /* Light blue background everywhere */
    SetBackgroundColour(RGB(4, 6, 12));

    /* Light band on scroll plane 1 behind fighters (rows 8-15) */
    /* Palette 7 (unused on scroll plane): light blue-white */
    SetPalette(SCR_1_PLANE, 7, RGB(12,13,15), RGB(12,13,15), RGB(12,13,15), RGB(12,13,15));
    {
        for (y = 8; y <= 15; y++)
        {
            for (x = 0; x < 6; x++)
            {
                /* Left side (P1 fighter area) */
                PutTile(SCR_1_PLANE, 7, x, y, 0);
            }
            for (x = 13; x < 20; x++)
            {
                /* Right side (VS fighter area) */
                PutTile(SCR_1_PLANE, 7, x, y, 0);
            }
        }
    }

    field_draw_border();
    field_draw_grid();
}

/* ============================================================
 * Draw the border around the playfield
 * ============================================================ */
void field_draw_border(void)
{
    u8 r;
    u8 c;

    /* Left border column (x=0) */
    for (r = GRID_Y; r < GRID_Y + GRID_ROWS; r++)
    {
        PutTile(SCR_1_PLANE, PAL_BORDER, GRID_X - 1, r, TILE_BORDER_V);
    }

    /* Right border column (x=GRID_X+GRID_COLS) */
    for (r = GRID_Y; r < GRID_Y + GRID_ROWS; r++)
    {
        PutTile(SCR_1_PLANE, PAL_BORDER, GRID_X + GRID_COLS, r, TILE_BORDER_V);
    }

    /* Top border row (y=GRID_Y-1) */
    for (c = GRID_X - 1; c <= GRID_X + GRID_COLS; c++)
    {
        PutTile(SCR_1_PLANE, PAL_BORDER, c, GRID_Y - 1, TILE_BORDER_H);
    }

    /* Bottom border row (y=GRID_Y+GRID_ROWS) */
    for (c = GRID_X - 1; c <= GRID_X + GRID_COLS; c++)
    {
        PutTile(SCR_1_PLANE, PAL_BORDER, c, GRID_Y + GRID_ROWS, TILE_BORDER_H);
    }

    /* Corners */
    PutTile(SCR_1_PLANE, PAL_BORDER, GRID_X - 1, GRID_Y - 1, TILE_BORDER_TL);
    PutTile(SCR_1_PLANE, PAL_BORDER, GRID_X + GRID_COLS, GRID_Y - 1, TILE_BORDER_TR);
    PutTile(SCR_1_PLANE, PAL_BORDER, GRID_X - 1, GRID_Y + GRID_ROWS, TILE_BORDER_BL);
    PutTile(SCR_1_PLANE, PAL_BORDER, GRID_X + GRID_COLS, GRID_Y + GRID_ROWS, TILE_BORDER_BR);
}

/* ============================================================
 * Draw grid contents onto scroll plane 1
 * ============================================================ */
void field_draw_grid(void)
{
    u8 r;
    u8 c;
    u8 cell;
    u8 colour;
    u8 tile;
    u8 pal;

    for (r = 0; r < GRID_ROWS; r++)
    {
        for (c = 0; c < GRID_COLS; c++)
        {
            cell = grid[r][c];

            if (cell == GEM_EMPTY)
            {
                /* Clear tile — use tile 0 (space) with palette 0 */
                PutTile(SCR_1_PLANE, 0, GRID_X + c, GRID_Y + r, 0);
                continue;
            }

            colour = cell & GEM_COLOUR_MASK;

            /* Select tile based on state */
            if (cell & GEM_CRASH_BIT)
            {
                tile = TILE_GEM_CRASH;
            }
            else if (cell & GEM_POWER_BIT)
            {
                tile = TILE_GEM_POWER;
            }
            else if (colour == GEM_GARBAGE)
            {
                tile = TILE_GEM_GARBAGE;
                colour = PAL_GARBAGE;  /* force grey palette */
            }
            else if (colour == GEM_LOCKED)
            {
                tile = TILE_GEM_LOCKED;
                colour = PAL_GARBAGE;
            }
            else
            {
                tile = TILE_GEM_NORMAL;
            }

            /* Palette = gem colour (1=fire, 2=ice, 3=wind, 4=star) */
            pal = colour;

            PutTile(SCR_1_PLANE, pal, GRID_X + c, GRID_Y + r, tile);
        }
    }
}
