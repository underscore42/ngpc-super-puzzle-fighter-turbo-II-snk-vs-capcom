/* gems.h — Falling gem pair control */

#ifndef GEMS_H
#define GEMS_H

#include "ngpc.h"

/* Pair orientation: secondary gem relative to primary */
#define ORIENT_UP    0   /* secondary above primary */
#define ORIENT_RIGHT 1   /* secondary right of primary */
#define ORIENT_DOWN  2   /* secondary below primary */
#define ORIENT_LEFT  3   /* secondary left of primary */

/* Falling pair state */
extern u8 pair_col;        /* primary gem column (0..FIELD_W-1) */
extern u8 pair_row;        /* primary gem row (0..FIELD_H-1) */
extern u8 pair_orient;     /* ORIENT_UP..ORIENT_LEFT */
extern u8 pair_gem1;       /* primary gem type */
extern u8 pair_gem2;       /* secondary gem type */
extern u8 pair_active;     /* 1 if pair is falling */

/* Next piece preview */
extern u8 next_gem1;
extern u8 next_gem2;

void gems_init(void);
void gems_spawn_pair(void);
void gems_handle_input(u8 pad_press);
u8   gems_drop_one_row(void);   /* returns 0 if can't drop */
void gems_lock_to_grid(void);
void gems_draw_sprites(void);

#endif
