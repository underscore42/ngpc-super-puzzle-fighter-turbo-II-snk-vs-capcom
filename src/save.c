/* save.c — Save data using NGPC battery-backed RAM
 * Save area: 0x00006000-0x00006FFF (4KB available)
 * 
 * Layout:
 *   0x6000: magic byte 0xC5 (indicates valid save)
 *   0x6001: team_capcom_cleared (0 or 1)
 *   0x6002: team_snk_cleared (0 or 1)
 *   0x6004-0x6005: high score (u16)
 */

#include "save.h"

#define SAVE_BASE     0x6000
#define SAVE_MAGIC    0xC5

static u8  *save_ptr;
static u16 highscore;
static u8  capcom_cleared;
static u8  snk_cleared;

void save_init(void)
{
    save_ptr = (u8 *)SAVE_BASE;

    if (save_ptr[0] == SAVE_MAGIC)
    {
        /* Valid save exists */
        capcom_cleared = save_ptr[1];
        snk_cleared = save_ptr[2];
        highscore = (u16)save_ptr[4] | ((u16)save_ptr[5] << 8);
    }
    else
    {
        /* No save — initialise */
        capcom_cleared = 0;
        snk_cleared = 0;
        highscore = 0;
    }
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
        save_ptr[0] = SAVE_MAGIC;
        save_ptr[4] = (u8)(highscore & 0xFF);
        save_ptr[5] = (u8)(highscore >> 8);
    }
}

u8 save_is_team_cleared(u8 team)
{
    if (team == 0) return capcom_cleared;
    if (team == 1) return snk_cleared;
    return 0;
}

void save_set_team_cleared(u8 team)
{
    if (team == 0) { capcom_cleared = 1; save_ptr[1] = 1; }
    if (team == 1) { snk_cleared = 1; save_ptr[2] = 1; }
    save_ptr[0] = SAVE_MAGIC;
}

u8 save_is_cotton_unlocked(void)
{
    return (capcom_cleared && snk_cleared) ? 1 : 0;
}
