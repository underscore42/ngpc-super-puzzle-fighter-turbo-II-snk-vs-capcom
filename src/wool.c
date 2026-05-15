/* wool.c — Boss logic (placeholder)
 * Wool appears between levels to taunt, and as boss at levels 5/10
 */

#include "wool.h"

static u8 boss_hp;
static u8 taunt_timer;

void wool_init(u8 boss_level)
{
    boss_hp = 20 + (boss_level * 5);
    taunt_timer = 0;
}

void wool_taunt(void)
{
    /* TODO: show Wool sprite + taunt text
     * "My crystals will bury you!"
     * Uses sprites 16-27 for large bat animation
     */
    taunt_timer = 120;  /* 2 seconds at 60fps */
}

void wool_update(void)
{
    if (taunt_timer > 0) taunt_timer--;
}

u8 wool_is_defeated(void)
{
    return (boss_hp == 0) ? 1 : 0;
}
