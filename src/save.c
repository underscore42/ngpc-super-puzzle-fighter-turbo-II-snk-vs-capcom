/* save.c — Flash save (placeholder)
 * Uses NGPC flash save area at 0x00200000
 */

#include "save.h"

static u16 highscore;

void save_init(void)
{
    /* TODO: read from flash */
    highscore = 0;
}

u16 save_get_highscore(void)
{
    return highscore;
}

void save_set_highscore(u16 sc)
{
    if (sc > highscore)
    {
        highscore = sc;
        /* TODO: write to flash */
    }
}
