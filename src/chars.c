/* chars.c — P1 and VS character sprites
 * P1: left side (sprites 8-19), VS: right side (sprites 20-31)
 * Each character: 24x32 = 3x4 grid, up to 12 HW sprites
 */

#include "ngpc.h"
#include "library.h"
#include "chars.h"
#include "tiles.h"

#define SPR_P1_BASE     8
#define SPR_VS_BASE     20

/* P1 on left side, VS on right side */
/* Vertical: slot 5 of 6 (~y=80, fighters sit on ground level) */
#define P1_X    8
#define P1_Y    80
#define VS_X    128
#define VS_Y    80

/* P1 state */
static u8 p1_char;
static u8 p1_state;
static u8 p1_timer;
static u8 p1_bob;
static u8 p1_frame;
static u8 p1_spr_id[12];
static u8 p1_spr_tx[12];
static u8 p1_spr_ty[12];
static u8 p1_count;

/* VS state */
static u8 vs_char;
static u8 vs_state;
static u8 vs_timer;
static u8 vs_bob;
static u8 vs_frame;
static u8 vs_spr_id[12];
static u8 vs_spr_tx[12];
static u8 vs_spr_ty[12];
static u8 vs_count;

static void setup_fighter_sprites(u8 char_id, u16 tile_base, u8 spr_base,
    u8 pal, u8 px, u8 py, u8 flip,
    u8 *ids, u8 *txs, u8 *tys, u8 *count)
{
    u8 i;
    u8 tx;
    u8 ty;
    u8 spr;
    u8 idx;
    u8 draw_tx;

    spr = spr_base;
    i = 0;
    for (ty = 0; ty < CHAR_TILES_H; ty++)
    {
        for (tx = 0; tx < CHAR_TILES_W; tx++)
        {
            idx = ty * CHAR_TILES_W + tx;
            if (fighter_tile_used[char_id][idx])
            {
                /* When flipped, mirror tile column order */
                draw_tx = flip ? (CHAR_TILES_W - 1 - tx) : tx;
                SetSprite(spr, tile_base + idx, 0,
                          px + (draw_tx * 8), py + (ty * 8), pal);
                SpriteControl(spr, SPR_FRONT, flip ? SPR_HFLIP : 0);
                ids[i] = spr;
                txs[i] = draw_tx;
                tys[i] = ty;
                i++;
                spr++;
            }
        }
    }
    *count = i;
}

static void update_sprites(u8 *ids, u8 *txs, u8 *tys, u8 cnt,
    u8 base_x, u8 base_y, u8 bob)
{
    u8 i;
    for (i = 0; i < cnt; i++)
    {
        SetSpritePosition(ids[i],
            base_x + (txs[i] * 8),
            base_y + (tys[i] * 8) + bob);
    }
}

/* ============================================================ */
/* Character palettes — matched to each fighter's colour scheme  */
/* png2sprite 2bpp: 1=brightest, 2=mid, 3=darkest               */
/* ============================================================ */
static void set_fighter_palette(u8 pal_slot, u8 char_id)
{
    switch (char_id)
    {
    case CHAR_SAKURA:
        SetPalette(SPRITE_PLANE, pal_slot, 0,
            RGB(15,15,15), RGB(5,5,15), RGB(3,3,10));
        break;
    case CHAR_FELICIA:
        SetPalette(SPRITE_PLANE, pal_slot, 0,
            RGB(15,15,15), RGB(4,12,15), RGB(2,6,10));
        break;
    case CHAR_MORRIGAN:
        SetPalette(SPRITE_PLANE, pal_slot, 0,
            RGB(15,12,15), RGB(12,4,10), RGB(3,2,3));
        break;
    case CHAR_CHUNLI:
        SetPalette(SPRITE_PLANE, pal_slot, 0,
            RGB(15,15,15), RGB(4,6,15), RGB(2,3,8));
        break;
    case CHAR_MAI:
        SetPalette(SPRITE_PLANE, pal_slot, 0,
            RGB(15,15,15), RGB(15,4,4), RGB(8,2,2));
        break;
    case CHAR_YURI:
        SetPalette(SPRITE_PLANE, pal_slot, 0,
            RGB(15,15,15), RGB(10,4,12), RGB(5,2,6));
        break;
    case CHAR_LEONA:
        SetPalette(SPRITE_PLANE, pal_slot, 0,
            RGB(15,15,15), RGB(4,12,4), RGB(2,6,2));
        break;
    case CHAR_ATHENA:
        SetPalette(SPRITE_PLANE, pal_slot, 0,
            RGB(15,15,15), RGB(8,4,8), RGB(3,2,3));
        break;
    }
}

void chars_init(u8 character)
{
    /* P1 setup */
    p1_char = character;
    p1_state = CHAR_IDLE;
    p1_timer = 0;
    p1_bob = 0;
    p1_frame = 255;

    /* Install P1 tiles at 300 */
    tiles_install_fighter(p1_char, TILE_FIGHTER_BASE);
    set_fighter_palette(SPAL_P1, p1_char);
    setup_fighter_sprites(p1_char, TILE_FIGHTER_BASE, SPR_P1_BASE,
        SPAL_P1, P1_X, P1_Y, 0,
        p1_spr_id, p1_spr_tx, p1_spr_ty, &p1_count);
}

void chars_init_vs(u8 character)
{
    /* VS setup */
    vs_char = character;
    vs_state = CHAR_IDLE;
    vs_timer = 0;
    vs_bob = 0;
    vs_frame = 255;

    /* Install VS tiles at 300 + 12 = 312 */
    tiles_install_fighter(vs_char, TILE_FIGHTER_BASE + TILES_PER_FIGHTER);
    set_fighter_palette(SPAL_VS, vs_char);
    setup_fighter_sprites(vs_char, TILE_FIGHTER_BASE + TILES_PER_FIGHTER,
        SPR_VS_BASE, SPAL_VS, VS_X, VS_Y, SPR_HFLIP,
        vs_spr_id, vs_spr_tx, vs_spr_ty, &vs_count);
}

void chars_set_state(u8 state)
{
    if (state != p1_state)
    {
        p1_state = state;
        p1_timer = 0;
    }
}

void chars_set_vs_state(u8 state)
{
    if (state != vs_state)
    {
        vs_state = state;
        vs_timer = 0;
    }
}

static void animate_fighter(u8 char_id, u16 tile_offset,
    u8 *state, u8 *timer, u8 *bob, u8 *cur_frame)
{
    u8 new_frame;
    u8 max_frames;
    u8 anim_state;

    (*timer)++;

    /* Map CHAR_ states to ANIM_ indices */
    switch (*state)
    {
    case CHAR_IDLE:    anim_state = ANIM_IDLE; break;
    case CHAR_ATTACK:  anim_state = ANIM_ATTACK; break;
    case CHAR_SPECIAL: anim_state = ANIM_SPECIAL; break;
    case CHAR_HURT:    anim_state = ANIM_HURT; break;
    case CHAR_WIN:     anim_state = ANIM_WIN; break;
    default:           anim_state = ANIM_IDLE; break;
    }

    max_frames = fighter_frame_count[char_id][anim_state];
    if (max_frames == 0) max_frames = 1;

    switch (*state)
    {
    case CHAR_IDLE:
        /* Cycle through idle frames every 20 ticks (~3 fps) */
        new_frame = (*timer / 20) % max_frames;
        if (*timer >= (u8)(max_frames * 20)) *timer = 0;
        *bob = (*timer % 40 < 20) ? 0 : 1;
        break;

    case CHAR_ATTACK:
        new_frame = (*timer / 12) % max_frames;
        *bob = (*timer < 10) ? 0 : ((*timer & 0x02) ? 0 : 2);
        if (*timer > (u8)(max_frames * 12 + 8))
        {
            *state = CHAR_IDLE;
            *timer = 0;
            new_frame = 0;
            anim_state = ANIM_IDLE;
        }
        break;

    case CHAR_HURT:
        new_frame = (*timer / 16) % max_frames;
        *bob = (*timer & 0x04) ? 1 : 0;  /* gentle 1px shake */
        if (*timer > 40)
        {
            *state = CHAR_IDLE;
            *timer = 0;
            new_frame = 0;
            anim_state = ANIM_IDLE;
        }
        break;

    case CHAR_SPECIAL:
        new_frame = (*timer / 10) % max_frames;
        if (*timer < 8) *bob = 0;
        else if (*timer < 16) *bob = 2;
        else if (*timer < 24) *bob = 0;
        else *bob = (*timer & 0x04) ? 1 : 0;
        if (*timer > (u8)(max_frames * 10 + 16))
        {
            *state = CHAR_IDLE;
            *timer = 0;
            new_frame = 0;
            anim_state = ANIM_IDLE;
        }
        break;

    case CHAR_WIN:
        new_frame = (*timer / 20) % max_frames;
        if ((*timer % 40) < 20) *bob = 0; else *bob = 1;  /* gentle 1px bob */
        if (*timer >= (u8)(max_frames * 20)) *timer = 0;
        break;

    default:
        new_frame = 0;
        *bob = 0;
        break;
    }

    /* Swap tile data in VRAM when frame changes */
    if (new_frame != *cur_frame)
    {
        *cur_frame = new_frame;
        tiles_install_fighter_frame(char_id, anim_state, new_frame, tile_offset);
    }
}

void chars_update(void)
{
    animate_fighter(p1_char, TILE_FIGHTER_BASE,
        &p1_state, &p1_timer, &p1_bob, &p1_frame);
    animate_fighter(vs_char, TILE_FIGHTER_BASE + TILES_PER_FIGHTER,
        &vs_state, &vs_timer, &vs_bob, &vs_frame);

    update_sprites(p1_spr_id, p1_spr_tx, p1_spr_ty, p1_count, P1_X, P1_Y, p1_bob);
    update_sprites(vs_spr_id, vs_spr_tx, vs_spr_ty, vs_count, VS_X, VS_Y, vs_bob);
}
