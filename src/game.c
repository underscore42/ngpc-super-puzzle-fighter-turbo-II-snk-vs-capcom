/* game.c — Core puzzle game logic
 * Grid management, gravity, crash resolution, power gems
 */

#include "game.h"
#include "field.h"
#include "gems.h"
#include "hud.h"
#include "chars.h"
#include "sound.h"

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
static u8 level_cleared;

/* Drop speed table per level (frames per row drop) — gentler curve */
static const u8 speed_table[11] = {
    40, 38, 36, 34, 30, 26, 22, 18, 15, 12, 10
};

/* Number of gem colours per level (3 at start, 4 from level 3) */
static const u8 gem_colours_table[11] = {
    3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4
};

/* CPU garbage attack count per event (0 = no attacks that level) */
static const u8 cpu_garbage_count[11] = {
    0, 0, 1, 1, 1, 1, 2, 2, 2, 3, 3
};

/* CPU attack interval (frames between garbage attacks — higher = easier) */
/* ~60fps: 255=~4sec, 200=~3sec, 180=~3sec */
static const u8 cpu_attack_table[11] = {
    0, 0, 0, 255, 240, 220, 200, 180, 160, 140, 120
};

static u8 cpu_attack_timer;
u8 gem_colour_count;

/* ============================================================
 * Init
 * ============================================================ */
u8  vs_char;
u8  vs_health;

void game_init(u8 p1_character, u8 vs_character, u8 start_level)
{
    u8 r;
    u8 c;

    player_char = p1_character;
    vs_char = vs_character;
    level = start_level;
    score = 0;
    chain_count = 0;
    gems_cleared = 0;
    vs_health = 100;

    /* Set target and speed from level */
    if (level > 10) level = 10;
    drop_speed = speed_table[level];
    gems_target = 20 + (level * 10);
    gem_colour_count = gem_colours_table[level];
    cpu_attack_timer = 0;

    drop_timer = 0;
    phase = PHASE_SPAWN;
    resolve_timer = 0;
    level_cleared = 0;

    /* Clear grid */
    grid_clear();

    /* Set up display — restore all palettes and light blue background */
    SetBackgroundColour(RGB(4, 6, 12));
    hud_install_palettes();
    field_init();
    hud_init(level, player_char);
    hud_set_names(player_char, vs_char);
    hud_update_vs_health(vs_health);
    hud_hide_ko();
    gems_init();
    chars_init(player_char);
    chars_init_vs(vs_char);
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
                sound_play(SFX_DROP);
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
            u8 damage;

            chain_count++;
            score = score + (cleared * 10 * chain_count);
            gems_cleared = gems_cleared + cleared;
            hud_update_score(score);
            hud_show_chain(chain_count);

            /* Sound: crash on first clear, chain arpeggio on combos */
            if (chain_count == 1)
                sound_play(SFX_CRASH);
            else
                sound_play(SFX_CHAIN);

            /* Deal damage to VS: more chains = more damage */
            damage = cleared * chain_count;
            if (damage > vs_health)
                vs_health = 0;
            else
                vs_health = vs_health - damage;
            hud_update_vs_health(vs_health);

            /* Reset CPU attack timer — player earns breathing room */
            cpu_attack_timer = 0;

            /* P1 attacks, VS gets hurt */
            if (chain_count >= 3)
            {
                chars_set_state(CHAR_SPECIAL);
                chars_set_vs_state(CHAR_HURT);
                sound_play(SFX_ATTACK);
            }
            else
            {
                chars_set_state(CHAR_ATTACK);
                chars_set_vs_state(CHAR_HURT);
                sound_play(SFX_ATTACK);
            }

            /* Check if VS is KO'd */
            if (vs_health == 0)
            {
                level_cleared = 1;
                return;
            }

            /* After clearing, apply gravity again */
            field_draw_grid();
            resolve_timer = 8;

            phase = PHASE_LOCK;
            break;
        }

        /* No more crashes — check for power gem formation */
        if (grid_check_power_gems())
        {
            chars_set_state(CHAR_ATTACK);
            sound_play(SFX_POWER_GEM);
        }
        field_draw_grid();

        /* Check if grid is getting dangerously high (VS taunts) */
        {
            u8 danger;
            danger = 0;
            if (grid[2][0] != GEM_EMPTY || grid[2][1] != GEM_EMPTY ||
                grid[2][2] != GEM_EMPTY || grid[2][3] != GEM_EMPTY ||
                grid[2][4] != GEM_EMPTY || grid[2][5] != GEM_EMPTY)
            {
                danger = 1;
            }
            if (danger)
            {
                chars_set_state(CHAR_HURT);
                chars_set_vs_state(CHAR_ATTACK);
            }
        }

        /* Check level target */
        if (gems_cleared >= gems_target)
        {
            level_cleared = 1;
            return;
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

    /* CPU attack — periodically sends garbage to player */
    if (cpu_attack_table[level] > 0)
    {
        cpu_attack_timer++;
        if (cpu_attack_timer >= cpu_attack_table[level])
        {
            cpu_attack_timer = 0;
            grid_add_garbage(cpu_garbage_count[level]);
            field_draw_grid();
            chars_set_vs_state(CHAR_ATTACK);
            chars_set_state(CHAR_HURT);
            sound_play(SFX_GARBAGE);
            sound_play(SFX_HURT);
        }
    }

    /* Update character animation every frame */
    chars_update();
}

/* ============================================================
 * Game over check
 * ============================================================ */
u8 game_is_over(void)
{
    if (grid[0][2] != GEM_EMPTY || grid[0][3] != GEM_EMPTY)
    {
        return 1;
    }
    return 0;
}

u8 game_is_level_clear(void)
{
    return level_cleared;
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
    /* Power gems (GEM_POWER_BIT set) are skipped — they stay as a unit */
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
                /* Power gem tiles are anchored — don't move individually */
                if (grid[row][c] & GEM_POWER_BIT)
                {
                    if (write_row > 0) write_row = row - 1;
                    continue;
                }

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

            total_cleared = total_cleared + (u8)fill_count + 1;
        }
    }

    /* Second pass: clear all garbage adjacent to any empty cell that was just cleared */
    /* (Garbage breaks when anything next to it is destroyed) */
    if (total_cleared > 0)
    {
        u8 gr;
        u8 gc;
        u8 found;

        /* Repeat until no more garbage is freed (chain reaction) */
        do
        {
            found = 0;
            for (gr = 0; gr < GRID_ROWS; gr++)
            {
                for (gc = 0; gc < GRID_COLS; gc++)
                {
                    if ((grid[gr][gc] & GEM_COLOUR_MASK) != GEM_GARBAGE) continue;
                    /* Check if any neighbour is empty */
                    if ((gr > 0 && grid[gr-1][gc] == GEM_EMPTY) ||
                        (gr < GRID_ROWS-1 && grid[gr+1][gc] == GEM_EMPTY) ||
                        (gc > 0 && grid[gr][gc-1] == GEM_EMPTY) ||
                        (gc < GRID_COLS-1 && grid[gr][gc+1] == GEM_EMPTY))
                    {
                        grid[gr][gc] = GEM_EMPTY;
                        total_cleared++;
                        found = 1;
                    }
                }
            }
        } while (found);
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
    u8 i;
    static u16 garb_rng = 0x1234;

    for (i = 0; i < count; i++)
    {
        /* Shift everything up by 1 row */
        for (r = 0; r < GRID_ROWS - 1; r++)
        {
            for (c = 0; c < GRID_COLS; c++)
            {
                grid[r][c] = grid[r + 1][c];
            }
        }

        /* Fill bottom row with garbage, leaving 1-2 random gaps */
        for (c = 0; c < GRID_COLS; c++)
        {
            grid[GRID_ROWS - 1][c] = GEM_GARBAGE;
        }

        /* Poke a hole so it's not impossible */
        garb_rng = garb_rng ^ (garb_rng << 5);
        garb_rng = garb_rng ^ (garb_rng >> 3);
        grid[GRID_ROWS - 1][(u8)(garb_rng % GRID_COLS)] = GEM_EMPTY;
    }
}
