/* chars.c — Character sprite animations
 * Cotton/Appli: 24x32 = 3x4 grid = 12 tiles, up to 12 HW sprites
 * Silk/Needle:  16x16 = 2x2 grid =  4 tiles, up to 4 HW sprites
 * Only non-empty tiles get sprites (fixes black bar bug)
 */

#include "ngpc.h"
#include "library.h"
#include "chars.h"
#include "tiles.h"

/* Sprite assignments: 8-19 for character, 20-23 for cheerleader */
#define SPR_CHAR_BASE   8
#define SPR_CHEER_BASE  20

/* Screen position (right side of playfield) */
#define CHAR_X    112
#define CHAR_Y    40
#define CHEER_X   128
#define CHEER_Y   80

static u8 current_char;
static u8 current_state;
static u8 anim_timer;
static u8 bob_offset;

/* Track which sprite slots are active (for position updates) */
static u8 char_spr_id[12];   /* HW sprite number for each grid slot */
static u8 char_spr_tx[12];   /* tile-x for each active sprite */
static u8 char_spr_ty[12];   /* tile-y for each active sprite */
static u8 char_spr_count;

static u8 cheer_spr_id[4];
static u8 cheer_spr_tx[4];
static u8 cheer_spr_ty[4];
static u8 cheer_spr_count;

void chars_init(u8 character)
{
    u8 i;
    u8 tx;
    u8 ty;
    u8 spr;
    u16 tile_base;
    u16 cheer_base;
    u8 char_pal;
    u8 cheer_pal;
    const u8 *char_used;
    const u8 *cheer_used;

    current_char = character;
    current_state = CHAR_IDLE;
    anim_timer = 0;
    bob_offset = 0;
    char_spr_count = 0;
    cheer_spr_count = 0;

    /* Install tiles */
    tiles_install_character(character);

    /* Select palettes (Appli reuses Cotton tiles with different palette) */
    if (character == 0)
    {
        char_pal = SPAL_COTTON;
        cheer_pal = SPAL_SILK;
    }
    else
    {
        char_pal = SPAL_APPLI;
        cheer_pal = SPAL_NEEDLE;
    }

    tile_base = TILE_COTTON_BASE;
    cheer_base = TILE_SILK_BASE;
    char_used = cotton_tile_used;
    cheer_used = silk_tile_used;

    /* Create sprites ONLY for non-empty tiles */
    spr = SPR_CHAR_BASE;
    i = 0;
    for (ty = 0; ty < CHAR_TILES_H; ty++)
    {
        for (tx = 0; tx < CHAR_TILES_W; tx++)
        {
            u8 idx;
            idx = ty * CHAR_TILES_W + tx;
            if (char_used[idx])
            {
                SetSprite(spr, tile_base + idx, 0,
                          CHAR_X + (tx * 8),
                          CHAR_Y + (ty * 8),
                          char_pal);
                SpriteControl(spr, SPR_FRONT, 0);
                char_spr_id[i] = spr;
                char_spr_tx[i] = tx;
                char_spr_ty[i] = ty;
                i++;
                spr++;
            }
        }
    }
    char_spr_count = i;

    /* Cheerleader sprites */
    i = 0;
    for (ty = 0; ty < CHEER_TILES_H; ty++)
    {
        for (tx = 0; tx < CHEER_TILES_W; tx++)
        {
            u8 idx;
            idx = ty * CHEER_TILES_W + tx;
            if (cheer_used[idx])
            {
                SetSprite(spr, cheer_base + idx, 0,
                          CHEER_X + (tx * 8),
                          CHEER_Y + (ty * 8),
                          cheer_pal);
                SpriteControl(spr, SPR_FRONT, 0);
                cheer_spr_id[i] = spr;
                cheer_spr_tx[i] = tx;
                cheer_spr_ty[i] = ty;
                i++;
                spr++;
            }
        }
    }
    cheer_spr_count = i;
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
    u8 i;

    anim_timer++;

    if (current_state == CHAR_IDLE)
    {
        if (anim_timer >= 32) anim_timer = 0;
        bob_offset = (anim_timer < 16) ? 0 : 1;
    }
    else if (current_state == CHAR_ATTACK)
    {
        bob_offset = (anim_timer & 0x02) ? 1 : 0;
        if (anim_timer > 20)
        {
            current_state = CHAR_IDLE;
            anim_timer = 0;
        }
    }
    else if (current_state == CHAR_HURT)
    {
        bob_offset = (anim_timer & 0x01) ? 2 : 0;
        if (anim_timer > 30)
        {
            current_state = CHAR_IDLE;
            anim_timer = 0;
        }
    }

    /* Update character sprite positions */
    for (i = 0; i < char_spr_count; i++)
    {
        SetSpritePosition(char_spr_id[i],
            CHAR_X + (char_spr_tx[i] * 8),
            CHAR_Y + (char_spr_ty[i] * 8) + bob_offset);
    }

    /* Cheerleader bobs opposite */
    for (i = 0; i < cheer_spr_count; i++)
    {
        SetSpritePosition(cheer_spr_id[i],
            CHEER_X + (cheer_spr_tx[i] * 8),
            CHEER_Y + (cheer_spr_ty[i] * 8) + (1 - bob_offset));
    }
}
