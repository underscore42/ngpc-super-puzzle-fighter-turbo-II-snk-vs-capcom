/* game.h — Core puzzle game logic */

#ifndef GAME_H
#define GAME_H

#include "ngpc.h"

/* ============================================================
 * Playfield constants
 * ============================================================ */
#define GRID_COLS     6       /* columns */
#define GRID_ROWS     12      /* rows */
#define GRID_X     1       /* tile X origin on scroll plane */
#define GRID_Y     2       /* tile Y origin on scroll plane */

/* ============================================================
 * Gem types (stored in grid cells)
 * ============================================================ */
#define GEM_EMPTY   0
#define GEM_FIRE    1   /* red/orange */
#define GEM_ICE     2   /* blue */
#define GEM_WIND    3   /* green */
#define GEM_STAR    4   /* yellow */
#define GEM_CRASH   5   /* crash gem (colour stored separately) */
#define GEM_GARBAGE 6   /* grey garbage from Wool */
#define GEM_LOCKED  7   /* locked garbage (boss) */

#define GEM_COLOUR_MASK 0x0F
#define GEM_POWER_BIT   0x10    /* set if part of a power gem */
#define GEM_CRASH_BIT   0x20    /* set if this is a crash gem */

/* ============================================================
 * Game state
 * ============================================================ */
/* Grid: each cell is a u8
 * Low 4 bits = gem type (GEM_FIRE..GEM_LOCKED)
 * Bit 4 = power gem flag
 * Bit 5 = crash gem flag
 */
extern u8 grid[GRID_ROWS][GRID_COLS];

extern u16 score;
extern u8  level;
extern u8  chain_count;
extern u8  gems_cleared;
extern u8  gems_target;
extern u8  drop_speed;        /* frames per row */
extern u8  drop_timer;
extern u8  player_char;       /* 0=Cotton, 1=Appli */

/* ============================================================
 * Functions
 * ============================================================ */
void game_init(u8 character, u8 start_level);
void game_update(u8 pad_press);
u8   game_is_over(void);

/* Grid operations */
void grid_clear(void);
u8   grid_apply_gravity(void);     /* returns 1 if anything moved */
u8   grid_check_crash(void);       /* returns count of gems cleared */
u8   grid_check_power_gems(void);  /* returns 1 if new power gem formed */
void grid_add_garbage(u8 count);

#endif
