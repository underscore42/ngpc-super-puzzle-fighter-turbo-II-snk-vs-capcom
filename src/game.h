/* game.h — Core puzzle game logic */

#ifndef GAME_H
#define GAME_H

#include "ngpc.h"

/* Playfield: centered layout, deeper field */
#define GRID_COLS   6
#define GRID_ROWS   15
#define GRID_X      7       /* tile X origin (centered: 7-12) */
#define GRID_Y      3       /* tile Y origin (row 3, below HUD) */

/* Gem types */
#define GEM_EMPTY   0
#define GEM_FIRE    1
#define GEM_ICE     2
#define GEM_WIND    3
#define GEM_STAR    4
#define GEM_CRASH   5
#define GEM_GARBAGE 6
#define GEM_LOCKED  7

#define GEM_COLOUR_MASK 0x0F
#define GEM_POWER_BIT   0x10
#define GEM_CRASH_BIT   0x20

extern u8 grid[GRID_ROWS][GRID_COLS];
extern u16 score;
extern u8  level;
extern u8  chain_count;
extern u8  gems_cleared;
extern u8  gems_target;
extern u8  drop_speed;
extern u8  drop_timer;
extern u8  player_char;
extern u8  vs_char;
extern u8  vs_health;
extern u8  gem_colour_count;

void game_init(u8 p1_character, u8 vs_character, u8 start_level);
void game_update(u8 pad_press);
u8   game_is_over(void);
u8   game_is_level_clear(void);

void grid_clear(void);
u8   grid_apply_gravity(void);
u8   grid_check_crash(void);
u8   grid_check_power_gems(void);
void grid_add_garbage(u8 count);

#endif
