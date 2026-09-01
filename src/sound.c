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
static const SOUNDEFFECT sfx_table[] = {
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

#define SFX_COUNT 17

static u8 sounds_installed;

void sound_init(void)
{
    InstallSoundDriver();
    InstallSounds((SOUNDEFFECT *)sfx_table, SFX_COUNT);
    sounds_installed = 1;
}

void sound_play(u8 sfx_id)
{
    if (!sounds_installed) return;

    switch (sfx_id)
    {
    case SFX_DROP:
        PlaySound(1);   /* 1-indexed */
        break;
    case SFX_ROTATE:
        PlaySound(2);
        break;
    case SFX_CRASH:
        PlaySound(3);
        PlaySound(4);   /* crash + noise together */
        break;
    case SFX_CHAIN:
        PlaySound(5);
        break;
    case SFX_GARBAGE:
        PlaySound(6);
        break;
    case SFX_POWER_GEM:
        PlaySound(7);
        break;
    case SFX_ATTACK:
        PlaySound(8);
        break;
    case SFX_HURT:
        PlaySound(9);
        PlaySound(10);  /* hurt + noise */
        break;
    case SFX_KO:
        PlaySound(11);
        break;
    case SFX_WIN:
        PlaySound(12);
        PlaySound(13);  /* harmony */
        break;
    case SFX_GAMEOVER:
        PlaySound(14);
        break;
    case SFX_MENU_BLIP:
        PlaySound(15);
        break;
    }
}

void sound_start_bgm(void)
{
    if (!sounds_installed) return;
    PlaySound(16);   /* melody loop */
    PlaySound(17);   /* bass loop */
}

void sound_stop_bgm(void)
{
    /* Stop by playing a silent sound or let it expire */
    /* T6W28 doesn't have a stop command — sounds end naturally */
    /* For looping sounds, we'd need to write 0 volume directly */
}
