/* chars.c — Character sprite animations (placeholder)
 * Will be populated when character tiles are converted
 */

#include "chars.h"

static u8 current_char;
static u8 current_state;
static u8 anim_timer;

void chars_init(u8 character)
{
    current_char = character;
    current_state = CHAR_IDLE;
    anim_timer = 0;
}

void chars_set_state(u8 state)
{
    if (state != current_state)
    {
        current_state = state;
        anim_timer = 0;
    }
}

void chars_update(void)
{
    /* TODO: animate character sprites on right side of screen
     * Sprites 8-11 for main character (16x16 = 4 sprites)
     * Sprites 12-13 for cheerleader (8x8 or 8x16)
     */
    anim_timer++;
}
