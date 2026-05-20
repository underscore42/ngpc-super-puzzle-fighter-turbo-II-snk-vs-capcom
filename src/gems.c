/* gems.c — Falling gem pair control */

#include "ngpc.h"
#include "library.h"
#include "gems.h"
#include "game.h"
#include "tiles.h"
#include "sound.h"

/* ============================================================
 * State
 * ============================================================ */
u8 pair_col;
u8 pair_row;
u8 pair_orient;
u8 pair_gem1;
u8 pair_gem2;
u8 pair_active;

u8 next_gem1;
u8 next_gem2;

/* Simple RNG state */
static u16 rng_state;

static u8 rand_gem(void)
{
    /* LFSR-based RNG — returns 1..gem_colour_count */
    u8 result;
    rng_state = rng_state ^ (rng_state << 7);
    rng_state = rng_state ^ (rng_state >> 9);
    rng_state = rng_state ^ (rng_state << 8);
    /* Use modulo for correct range: 1 to gem_colour_count */
    result = (u8)((rng_state % gem_colour_count) + 1);
    return result;
}

static u8 rand_is_crash(void)
{
    /* ~1 in 4 chance of crash gem */
    rng_state = rng_state ^ (rng_state << 5);
    rng_state = rng_state ^ (rng_state >> 3);
    return ((rng_state & 0x03) == 0) ? 1 : 0;
}

/* ============================================================
 * Init
 * ============================================================ */
void gems_init(void)
{
    rng_state = 0xACE1;  /* seed — will vary with frame count */
    pair_active = 0;

    /* Pre-roll next piece */
    next_gem1 = rand_gem();
    next_gem2 = rand_gem();
}

/* ============================================================
 * Secondary gem position from orientation
 * ============================================================ */
static void get_secondary_pos(u8 orient, u8 pr, u8 pc, u8 *sr, u8 *sc)
{
    switch (orient)
    {
    case ORIENT_UP:
        *sr = pr - 1;
        *sc = pc;
        break;
    case ORIENT_RIGHT:
        *sr = pr;
        *sc = pc + 1;
        break;
    case ORIENT_DOWN:
        *sr = pr + 1;
        *sc = pc;
        break;
    case ORIENT_LEFT:
        *sr = pr;
        *sc = pc - 1;
        break;
    default:
        *sr = pr;
        *sc = pc;
        break;
    }
}

/* Check if a position is valid (in bounds and empty) */
static u8 cell_free(u8 r, u8 c)
{
    if (r >= GRID_ROWS) return 0;
    if (c >= GRID_COLS) return 0;
    return (grid[r][c] == GEM_EMPTY) ? 1 : 0;
}

/* ============================================================
 * Spawn
 * ============================================================ */
void gems_spawn_pair(void)
{
    /* Move next → current */
    pair_gem1 = next_gem1;
    pair_gem2 = next_gem2;

    /* Roll new next */
    next_gem1 = rand_gem();
    next_gem2 = rand_gem();

    /* Occasional crash gem */
    if (rand_is_crash())
    {
        pair_gem1 = pair_gem1 | GEM_CRASH_BIT;
    }

    /* Spawn at top centre */
    pair_col = 2;
    pair_row = 0;
    pair_orient = ORIENT_DOWN;
    pair_active = 1;
}

/* ============================================================
 * Input handling
 * ============================================================ */
void gems_handle_input(u8 pad_press)
{
    u8 sr;
    u8 sc;
    u8 new_col;
    u8 new_orient;

    if (!pair_active) return;

    /* Move left */
    if (pad_press & J_LEFT)
    {
        if (pair_col > 0)
        {
            new_col = pair_col - 1;
            get_secondary_pos(pair_orient, pair_row, new_col, &sr, &sc);
            if (cell_free(pair_row, new_col) && cell_free(sr, sc))
            {
                pair_col = new_col;
            }
        }
    }

    /* Move right */
    if (pad_press & J_RIGHT)
    {
        new_col = pair_col + 1;
        if (new_col < GRID_COLS)
        {
            get_secondary_pos(pair_orient, pair_row, new_col, &sr, &sc);
            if (cell_free(pair_row, new_col) && cell_free(sr, sc))
            {
                pair_col = new_col;
            }
        }
    }

    /* Rotate clockwise (A) */
    if (pad_press & J_A)
    {
        new_orient = (pair_orient + 1) & 0x03;
        get_secondary_pos(new_orient, pair_row, pair_col, &sr, &sc);
        if (cell_free(sr, sc))
        {
            pair_orient = new_orient;
            sound_play(SFX_ROTATE);
        }
        else
        {
            /* Wall kick: try shifting primary */
            if (sc >= GRID_COLS && pair_col > 0)
            {
                /* Kick left */
                get_secondary_pos(new_orient, pair_row, pair_col - 1, &sr, &sc);
                if (cell_free(pair_row, pair_col - 1) && cell_free(sr, sc))
                {
                    pair_col = pair_col - 1;
                    pair_orient = new_orient;
                }
            }
            else if (pair_col == 0 && new_orient == ORIENT_LEFT)
            {
                /* Kick right */
                get_secondary_pos(new_orient, pair_row, pair_col + 1, &sr, &sc);
                if (cell_free(pair_row, pair_col + 1) && cell_free(sr, sc))
                {
                    pair_col = pair_col + 1;
                    pair_orient = new_orient;
                }
            }
        }
    }

    /* Rotate counter-clockwise (B) */
    if (pad_press & J_B)
    {
        new_orient = (pair_orient + 3) & 0x03;
        get_secondary_pos(new_orient, pair_row, pair_col, &sr, &sc);
        if (cell_free(sr, sc))
        {
            pair_orient = new_orient;
        }
    }

    /* Hard drop (Up) */
    if (pad_press & J_UP)
    {
        while (gems_drop_one_row()) { }
        gems_lock_to_grid();
        pair_active = 0;
    }

    /* Soft drop (Down) — handled by reducing drop timer in game.c */
    if (pad_press & J_DOWN)
    {
        /* Accelerate: try dropping immediately */
        if (gems_drop_one_row())
        {
            drop_timer = 0;  /* reset timer */
        }
    }
}

/* ============================================================
 * Drop one row
 * Returns 1 if successfully dropped, 0 if blocked
 * ============================================================ */
u8 gems_drop_one_row(void)
{
    u8 new_row;
    u8 sr;
    u8 sc;

    new_row = pair_row + 1;
    if (new_row >= GRID_ROWS) return 0;

    get_secondary_pos(pair_orient, new_row, pair_col, &sr, &sc);

    /* Check primary position */
    if (!cell_free(new_row, pair_col)) return 0;

    /* Check secondary position */
    if (!cell_free(sr, sc)) return 0;

    pair_row = new_row;
    return 1;
}

/* ============================================================
 * Lock pair into the grid
 * ============================================================ */
void gems_lock_to_grid(void)
{
    u8 sr;
    u8 sc;

    if (pair_row < GRID_ROWS && pair_col < GRID_COLS)
    {
        grid[pair_row][pair_col] = pair_gem1;
    }

    get_secondary_pos(pair_orient, pair_row, pair_col, &sr, &sc);
    if (sr < GRID_ROWS && sc < GRID_COLS)
    {
        grid[sr][sc] = pair_gem2;
    }

    pair_active = 0;

    /* Hide falling pair sprites */
    UnsetSprite(0);
    UnsetSprite(1);
}

/* ============================================================
 * Draw falling pair as sprites (0-1) and next piece preview (2-3)
 * ============================================================ */
void gems_draw_sprites(void)
{
    u8 sr;
    u8 sc;
    u8 px;
    u8 py;
    u8 tile1;
    u8 tile2;
    u8 pal1;
    u8 pal2;
    u8 next_pal1;
    u8 next_pal2;
    u8 next_tile1;
    u8 next_tile2;

    if (!pair_active)
    {
        UnsetSprite(0);
        UnsetSprite(1);
        return;
    }

    /* Primary gem pixel position */
    px = (GRID_X + pair_col) * 8;
    py = (GRID_Y + pair_row) * 8;

    /* Tile and palette from gem type */
    pal1 = pair_gem1 & GEM_COLOUR_MASK;
    tile1 = TILE_GEM_NORMAL;
    if (pair_gem1 & GEM_CRASH_BIT)
    {
        tile1 = TILE_GEM_CRASH;
    }

    SetSprite(0, tile1, 0, px, py, pal1);
    SpriteControl(0, SPR_FRONT, 0);

    /* Secondary gem */
    get_secondary_pos(pair_orient, pair_row, pair_col, &sr, &sc);
    px = (GRID_X + sc) * 8;
    py = (GRID_Y + sr) * 8;

    pal2 = pair_gem2 & GEM_COLOUR_MASK;
    tile2 = TILE_GEM_NORMAL;

    SetSprite(1, tile2, 0, px, py, pal2);
    SpriteControl(1, SPR_FRONT, 0);

    /* Next piece preview — sprites 2 and 3 */
    /* Right side under VS health bar: pixel (17*8, 2*8) and (17*8, 3*8) */
    next_pal1 = next_gem1 & GEM_COLOUR_MASK;
    next_tile1 = TILE_GEM_NORMAL;
    if (next_gem1 & GEM_CRASH_BIT)
    {
        next_tile1 = TILE_GEM_CRASH;
    }
    next_pal2 = next_gem2 & GEM_COLOUR_MASK;
    next_tile2 = TILE_GEM_NORMAL;

    SetSprite(2, next_tile1, 0, 19 * 8, 2 * 8, next_pal1);
    SpriteControl(2, SPR_FRONT, 0);
    SetSprite(3, next_tile2, 0, 19 * 8, 3 * 8, next_pal2);
    SpriteControl(3, SPR_FRONT, 0);
}
