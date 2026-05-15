/* game.c — Core puzzle game logic
 * Grid management, gravity, crash resolution, power gems
 */

#include "game.h"
#include "field.h"
#include "gems.h"
#include "hud.h"
#include "chars.h"

/* ============================================================
 * State
 * ============================================================ */
u8 grid[GRID_ROWS][GRID_COLS];

u16 score;
u8  level;
u8  chain_count;
u8  gems_cleared;
u8  gems_target;
u8  drop_speed;
u8  drop_timer;
u8  player_char;

/* Phase within a turn */
#define PHASE_DROP     0    /* pair is falling */
#define PHASE_LOCK     1    /* pair just locked, apply gravity */
#define PHASE_RESOLVE  2    /* check crashes + chains */
#define PHASE_SPAWN    3    /* spawn next pair */

static u8 phase;
static u8 resolve_timer;

/* Drop speed table per level */
static const u8 speed_table[11] = {
    40, 40, 35, 30, 25, 20, 18, 15, 12, 10, 8
};

/* ============================================================
 * Init
 * ============================================================ */
void game_init(u8 character, u8 start_level)
{
    u8 r;
    u8 c;

    player_char = character;
    level = start_level;
    score = 0;
    chain_count = 0;
    gems_cleared = 0;

    /* Set target and speed from level */
    if (level > 10) level = 10;
    drop_speed = speed_table[level];
    gems_target = 20 + (level * 10);

    drop_timer = 0;
    phase = PHASE_SPAWN;
    resolve_timer = 0;

    /* Clear grid */
    grid_clear();

    /* Set up display */
    field_init();
    hud_init(level, player_char);
    gems_init();
    chars_init(player_char);
}

/* ============================================================
 * Main update (called once per frame)
 * ============================================================ */
void game_update(u8 pad_press)
{
    u8 moved;
    u8 cleared;

    switch (phase)
    {
    case PHASE_DROP:
        /* Player controls the falling pair */
        gems_handle_input(pad_press);

        /* Gravity tick */
        drop_timer++;
        if (drop_timer >= drop_speed)
        {
            drop_timer = 0;
            if (!gems_drop_one_row())
            {
                /* Can't drop further — lock */
                gems_lock_to_grid();
                phase = PHASE_LOCK;
                chain_count = 0;
            }
        }

        /* Render the falling pair as sprites */
        gems_draw_sprites();
        break;

    case PHASE_LOCK:
        /* Apply gravity to the whole grid */
        moved = grid_apply_gravity();
        if (moved)
        {
            /* Redraw field, wait a beat */
            field_draw_grid();
            resolve_timer = 4;
            phase = PHASE_RESOLVE;
        }
        else
        {
            /* No gravity needed, go straight to resolve */
            resolve_timer = 0;
            phase = PHASE_RESOLVE;
        }
        break;

    case PHASE_RESOLVE:
        if (resolve_timer > 0)
        {
            resolve_timer--;
            break;
        }

        /* Check for crashes (flood-fill shatter) */
        cleared = grid_check_crash();
        if (cleared > 0)
        {
            chain_count++;
            score = score + (cleared * 10 * chain_count);
            gems_cleared = gems_cleared + cleared;
            hud_update_score(score);
            hud_show_chain(chain_count);
            chars_set_state(CHAR_ATTACK);

            /* After clearing, apply gravity again */
            field_draw_grid();
            resolve_timer = 8;  /* pause to show the clear */

            /* Check gravity, then re-resolve */
            phase = PHASE_LOCK;
            break;
        }

        /* No more crashes — check for power gem formation */
        grid_check_power_gems();
        field_draw_grid();

        /* Check level target */
        if (gems_cleared >= gems_target)
        {
            /* Level clear — handled by main state machine */
            /* TODO: signal level clear */
        }

        /* Spawn next pair */
        phase = PHASE_SPAWN;
        break;

    case PHASE_SPAWN:
        gems_spawn_pair();
        if (game_is_over())
        {
            /* Grid full — game over signalled to main */
            return;
        }
        drop_timer = 0;
        phase = PHASE_DROP;
        field_draw_grid();
        hud_update_score(score);
        break;
    }

    /* Update character animation every frame */
    chars_update();
}

/* ============================================================
 * Game over check
 * ============================================================ */
u8 game_is_over(void)
{
    /* If the spawn position (row 0, columns 2-3) is occupied */
    if (grid[0][2] != GEM_EMPTY || grid[0][3] != GEM_EMPTY)
    {
        return 1;
    }
    return 0;
}

/* ============================================================
 * Grid clear
 * ============================================================ */
void grid_clear(void)
{
    u8 r;
    u8 c;
    for (r = 0; r < GRID_ROWS; r++)
    {
        for (c = 0; c < GRID_COLS; c++)
        {
            grid[r][c] = GEM_EMPTY;
        }
    }
}

/* ============================================================
 * Gravity — drop gems down to fill gaps
 * Returns 1 if anything moved
 * ============================================================ */
u8 grid_apply_gravity(void)
{
    u8 moved;
    u8 r;
    u8 c;

    moved = 0;

    /* Bottom-up scan: for each column, slide gems down */
    for (c = 0; c < GRID_COLS; c++)
    {
        u8 write_row;
        write_row = GRID_ROWS - 1;

        for (r = GRID_ROWS; r > 0; r--)
        {
            u8 row;
            row = r - 1;
            if (grid[row][c] != GEM_EMPTY)
            {
                if (row != write_row)
                {
                    grid[write_row][c] = grid[row][c];
                    grid[row][c] = GEM_EMPTY;
                    moved = 1;
                }
                if (write_row > 0) write_row--;
            }
        }
    }

    return moved;
}

/* ============================================================
 * Crash resolution — flood-fill shatter
 * When a crash gem is adjacent to same-colour gems, shatter all
 * connected gems of that colour.
 * Returns total gems cleared.
 * ============================================================ */

/* Flood-fill helper: mark connected gems of target colour */
static u8 fill_mark[GRID_ROWS][GRID_COLS];
static u16 fill_count;

static void flood_fill(u8 r, u8 c, u8 target_colour)
{
    u8 cell;

    if (r >= GRID_ROWS || c >= GRID_COLS) return;
    if (fill_mark[r][c]) return;

    cell = grid[r][c] & GEM_COLOUR_MASK;
    if (cell != target_colour) return;

    fill_mark[r][c] = 1;
    fill_count++;

    /* Recursion depth limited by grid size (6×12 = 72 max) */
    if (r > 0)          flood_fill(r - 1, c, target_colour);
    if (r < GRID_ROWS - 1) flood_fill(r + 1, c, target_colour);
    if (c > 0)          flood_fill(r, c - 1, target_colour);
    if (c < GRID_COLS - 1) flood_fill(r, c + 1, target_colour);
}

u8 grid_check_crash(void)
{
    u8 r;
    u8 c;
    u8 total_cleared;
    u8 crash_colour;
    u8 nr;
    u8 nc;
    u8 adj_colour;

    total_cleared = 0;

    /* Scan for crash gems that are adjacent to same-colour normal gems */
    for (r = 0; r < GRID_ROWS; r++)
    {
        for (c = 0; c < GRID_COLS; c++)
        {
            if (!(grid[r][c] & GEM_CRASH_BIT)) continue;

            crash_colour = grid[r][c] & GEM_COLOUR_MASK;

            /* Check 4 neighbours for same colour */
            /* Up */
            if (r > 0)
            {
                adj_colour = grid[r-1][c] & GEM_COLOUR_MASK;
                if (adj_colour == crash_colour && !(grid[r-1][c] & GEM_CRASH_BIT) && grid[r-1][c] != GEM_EMPTY)
                {
                    goto do_crash;
                }
            }
            /* Down */
            if (r < GRID_ROWS - 1)
            {
                adj_colour = grid[r+1][c] & GEM_COLOUR_MASK;
                if (adj_colour == crash_colour && !(grid[r+1][c] & GEM_CRASH_BIT) && grid[r+1][c] != GEM_EMPTY)
                {
                    goto do_crash;
                }
            }
            /* Left */
            if (c > 0)
            {
                adj_colour = grid[r][c-1] & GEM_COLOUR_MASK;
                if (adj_colour == crash_colour && !(grid[r][c-1] & GEM_CRASH_BIT) && grid[r][c-1] != GEM_EMPTY)
                {
                    goto do_crash;
                }
            }
            /* Right */
            if (c < GRID_COLS - 1)
            {
                adj_colour = grid[r][c+1] & GEM_COLOUR_MASK;
                if (adj_colour == crash_colour && !(grid[r][c+1] & GEM_CRASH_BIT) && grid[r][c+1] != GEM_EMPTY)
                {
                    goto do_crash;
                }
            }

            continue;

        do_crash:
            /* Clear the fill marks */
            for (nr = 0; nr < GRID_ROWS; nr++)
                for (nc = 0; nc < GRID_COLS; nc++)
                    fill_mark[nr][nc] = 0;
            fill_count = 0;

            /* Flood fill from crash gem position */
            flood_fill(r, c, crash_colour);

            /* Remove all marked cells */
            for (nr = 0; nr < GRID_ROWS; nr++)
            {
                for (nc = 0; nc < GRID_COLS; nc++)
                {
                    if (fill_mark[nr][nc])
                    {
                        grid[nr][nc] = GEM_EMPTY;
                    }
                }
            }

            /* Also remove the crash gem itself */
            grid[r][c] = GEM_EMPTY;

            /* Also free adjacent garbage */
            if (r > 0 && (grid[r-1][c] & GEM_COLOUR_MASK) == GEM_GARBAGE)
                grid[r-1][c] = GEM_EMPTY;
            if (r < GRID_ROWS - 1 && (grid[r+1][c] & GEM_COLOUR_MASK) == GEM_GARBAGE)
                grid[r+1][c] = GEM_EMPTY;
            if (c > 0 && (grid[r][c-1] & GEM_COLOUR_MASK) == GEM_GARBAGE)
                grid[r][c-1] = GEM_EMPTY;
            if (c < GRID_COLS - 1 && (grid[r][c+1] & GEM_COLOUR_MASK) == GEM_GARBAGE)
                grid[r][c+1] = GEM_EMPTY;

            total_cleared = total_cleared + (u8)fill_count + 1;
        }
    }

    return total_cleared;
}

/* ============================================================
 * Power gem detection
 * Scans for rectangles of 2×2+ same-colour gems and marks them.
 * Returns 1 if any new power gem was formed.
 * ============================================================ */
u8 grid_check_power_gems(void)
{
    /* Simplified: check for 2×2 blocks of same colour */
    u8 r;
    u8 c;
    u8 found;
    u8 colour;

    found = 0;

    for (r = 0; r < GRID_ROWS - 1; r++)
    {
        for (c = 0; c < GRID_COLS - 1; c++)
        {
            colour = grid[r][c] & GEM_COLOUR_MASK;
            if (colour == GEM_EMPTY || colour >= GEM_GARBAGE) continue;
            if (grid[r][c] & GEM_CRASH_BIT) continue;

            /* Check 2×2 block */
            if ((grid[r][c+1] & GEM_COLOUR_MASK) == colour &&
                (grid[r+1][c] & GEM_COLOUR_MASK) == colour &&
                (grid[r+1][c+1] & GEM_COLOUR_MASK) == colour &&
                !(grid[r][c+1] & GEM_CRASH_BIT) &&
                !(grid[r+1][c] & GEM_CRASH_BIT) &&
                !(grid[r+1][c+1] & GEM_CRASH_BIT))
            {
                /* Mark as power gem */
                grid[r][c]     = grid[r][c]     | GEM_POWER_BIT;
                grid[r][c+1]   = grid[r][c+1]   | GEM_POWER_BIT;
                grid[r+1][c]   = grid[r+1][c]   | GEM_POWER_BIT;
                grid[r+1][c+1] = grid[r+1][c+1] | GEM_POWER_BIT;
                found = 1;
            }
        }
    }

    return found;
}

/* ============================================================
 * Add garbage gems (from Wool / boss)
 * ============================================================ */
void grid_add_garbage(u8 count)
{
    u8 c;
    u8 r;
    u8 placed;

    placed = 0;
    /* Add garbage to top rows */
    for (r = 0; r < GRID_ROWS && placed < count; r++)
    {
        for (c = 0; c < GRID_COLS && placed < count; c++)
        {
            if (grid[r][c] == GEM_EMPTY)
            {
                grid[r][c] = GEM_GARBAGE;
                placed++;
            }
        }
    }
}
