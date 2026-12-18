/* sound.c — Sound effects and background music
 * T6W28: 2 square wave channels + 1 noise
 *
 * SOUNDEFFECT struct controls tone sweeps and volume envelopes.
 * InstallSounds loads the array, PlaySound(N) plays 1-indexed.
 *
 * ToneOWB / VolOWB bits:
 *   bit 0 = oscillate (reverse direction at limit)
 *   bit 1 = wrap (wrap around at limit)
 *   bit 2 = bounce (not commonly used)
 *
 * Tone values: lower = higher pitch. ~0x0040 = very high, ~0x03FF = very low
 * Volume: 0-15, 15 = loudest
 *
 * 2026-12 fix: PlaySound() hands the Z80 driver ONE request through a
 * mailbox; two calls in the same frame overwrite each other, so the first
 * of every pair (crash + noise, hurt + noise, win + harmony, melody + bass)
 * never played. Requests now go into a small queue and sound_update()
 * sends one a frame. The table is also non-const and sized: a const table
 * sits in ROM, which the driver install is not happy with.
 */

#include "ngpc.h"
#include "library.h"
#include "sound.h"

/* ============================================================
 * Sound effect definitions
 * Each effect: {Channel, Length, Repeat, InitTone, ToneStep,
 *               ToneSpeed, ToneOWB, ToneLower, ToneUpper,
 *               InitVol, VolStep, VolSpeed, VolOWB,
 *               VolLower, VolUpper}
 * ============================================================ */
#define SFX_COUNT 17

static const SOUNDEFFECT sfx_table[SFX_COUNT] = {
    /* 0: SFX_DROP — gem lands: short descending plop */
    { 0, 8, 0, 0x0100, 0x0020, 2, 0, 0x0080, 0x0300,
      12, 2, 1, 0, 0, 12 },

    /* 1: SFX_ROTATE — quick blip */
    { 0, 4, 0, 0x0060, 0x0010, 1, 0, 0x0040, 0x0100,
      10, 3, 1, 0, 0, 10 },

    /* 2: SFX_CRASH — crack/shatter: tone burst + fast decay */
    { 0, 12, 0, 0x0050, 0x0008, 1, 0, 0x0030, 0x0200,
      15, 1, 1, 0, 0, 15 },

    /* 3: SFX_CRASH_NOISE — noise channel for crack texture */
    { 2, 10, 0, 0x0004, 0x0002, 1, 0, 0x0001, 0x0007,
      14, 2, 1, 0, 0, 14 },

    /* 4: SFX_CHAIN — rising arpeggio for combos */
    { 0, 16, 0, 0x0180, 0x0018, 1, 0, 0x0060, 0x0200,
      13, 1, 2, 0, 0, 13 },

    /* 5: SFX_GARBAGE — low thud (garbage arrives) */
    { 1, 8, 0, 0x0300, 0x0010, 2, 0, 0x0200, 0x03FF,
      12, 2, 1, 0, 0, 12 },

    /* 6: SFX_POWER — ascending tone (power gem formed) */
    { 0, 10, 0, 0x0160, 0x0018, 1, 0, 0x0060, 0x0200,
      12, 1, 2, 0, 0, 12 },

    /* 7: SFX_ATTACK — "hi-ya!" rising sharp tone */
    { 0, 6, 0, 0x00C0, 0x0020, 1, 0, 0x0040, 0x0180,
      15, 2, 1, 0, 0, 15 },

    /* 8: SFX_HURT — "oof" descending tone + noise */
    { 0, 10, 0, 0x0080, 0x0010, 1, 0, 0x0060, 0x0200,
      14, 2, 1, 0, 0, 14 },

    /* 9: SFX_HURT_NOISE — noise component of hurt */
    { 2, 8, 0, 0x0005, 0x0002, 1, 0, 0x0003, 0x0007,
      10, 2, 1, 0, 0, 10 },

    /* 10: SFX_KO — dramatic descending with punch */
    { 0, 20, 0, 0x0060, 0x0010, 1, 0, 0x0040, 0x0300,
      15, 1, 1, 0, 0, 15 },

    /* 11: SFX_WIN — victory jingle: ascending major chord feel */
    { 0, 24, 0, 0x0140, 0x0010, 2, 1, 0x0080, 0x0180,
      14, 1, 1, 0, 0, 14 },

    /* 12: SFX_WIN2 — harmony on channel 1 */
    { 1, 24, 0, 0x00A0, 0x0010, 2, 1, 0x0060, 0x0120,
      12, 1, 1, 0, 0, 12 },

    /* 13: SFX_GAMEOVER — sad descending minor */
    { 0, 30, 0, 0x00A0, 0x0008, 2, 0, 0x0080, 0x0300,
      13, 1, 2, 0, 0, 13 },

    /* 14: SFX_MENU — menu blip */
    { 0, 3, 0, 0x0080, 0x0008, 1, 0, 0x0070, 0x0090,
      10, 4, 1, 0, 0, 10 },

    /* 15: SFX_BGM1 — background melody loop: bouncing tone on ch0 */
    { 0, 120, 1, 0x0100, 0x0010, 3, 1, 0x0080, 0x0180,
      8, 0, 1, 0, 8, 8 },

    /* 16: SFX_BGM2 — background bass loop on ch1 */
    { 1, 120, 1, 0x0200, 0x0008, 4, 1, 0x0180, 0x0280,
      6, 0, 1, 0, 6, 6 },
};

static u8 sounds_installed;

/* ---- one request a frame ---------------------------------------------- */
#define SQ_LEN 4
static u8 sq[SQ_LEN];      /* 1-based PlaySound numbers waiting */
static u8 sq_n;

static void queue(u8 n)
{
    u8 i;
    for (i = 0; i < sq_n; i++) if (sq[i] == n) return;     /* already waiting */
    if (sq_n < SQ_LEN) sq[sq_n++] = n;
    else sq[SQ_LEN - 1] = n;                               /* full: newest wins */
}

void sound_update(void)
{
    u8 i;
    if (!sounds_installed || sq_n == 0) return;
    PlaySound(sq[0]);
    for (i = 1; i < sq_n; i++) sq[i - 1] = sq[i];
    sq_n--;
}

void sound_init(void)
{
    InstallSoundDriver();
    InstallSounds(sfx_table, SFX_COUNT);
    sounds_installed = 1;
    sq_n = 0;
}

void sound_play(u8 sfx_id)
{
    if (!sounds_installed) return;

    switch (sfx_id)
    {
    case SFX_DROP:      queue(1); break;           /* 1-indexed */
    case SFX_ROTATE:    queue(2); break;
    case SFX_CRASH:     queue(3); queue(4); break; /* crash, then its noise a frame later */
    case SFX_CHAIN:     queue(5); break;
    case SFX_GARBAGE:   queue(6); break;
    case SFX_POWER_GEM: queue(7); break;
    case SFX_ATTACK:    queue(8); break;
    case SFX_HURT:      queue(9); queue(10); break;
    case SFX_KO:        queue(11); break;
    case SFX_WIN:       queue(12); queue(13); break;
    case SFX_GAMEOVER:  queue(14); break;
    case SFX_MENU_BLIP: queue(15); break;
    }
}

void sound_start_bgm(void)
{
    if (!sounds_installed) return;
    queue(16);   /* melody loop */
    queue(17);   /* bass loop, a frame later */
}

void sound_stop_bgm(void)
{
    /* Stop by playing a silent sound or let it expire */
    /* T6W28 doesn't have a stop command — sounds end naturally */
    /* For looping sounds, we'd need to write 0 volume directly */
}
