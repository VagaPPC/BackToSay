/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

#include "narrator_params.h"
#include "effects.h"

#include <stddef.h>

/* From this rate up, the same number gives the same speed. */
#define SAME_SPEED 150
/* Below this one espeak-ng, at its slowest, must also be stretched. */
#define STRETCH_BELOW 83
#define ESPEAK_SLOWEST 80 /* words per minute */
#define FULL_VOLUME 64

/* Only the first two letters count, as in the original (NAR-049). */
static int is_central_vowel(const char *name)
{
    static const char vowels[][3] = { "AA", "AE", "AH", "AO", "EH", "ER",
                                      "IH", "IY", "OW", "UH", "UW" };
    size_t i;

    if (name == NULL || name[0] == 0)
        return 0;
    for (i = 0; i < sizeof(vowels) / sizeof(vowels[0]); i++)
        if (name[0] == vowels[i][0] && name[1] == vowels[i][1])
            return 1;
    return 0;
}

/* The pauses of espeak-ng do not grow as much as the original's when it slows
 * down, so slow rates need lower numbers. The figures are the best fit on a
 * sentence and on a long text, where they stay within 8% of the original:
 * tests/host/test_voice_params.c checks both. */
static void convert_rate(int rate, struct bts_voice *voice)
{
    voice->stretch_percent = 100;
    if (rate >= SAME_SPEED) {
        voice->wpm = rate;
    } else if (rate >= STRETCH_BELOW) {
        voice->wpm = ESPEAK_SLOWEST + (rate - STRETCH_BELOW) *
                     (SAME_SPEED - ESPEAK_SLOWEST) /
                     (SAME_SPEED - STRETCH_BELOW);
    } else {
        voice->wpm = ESPEAK_SLOWEST;
        voice->stretch_percent = 10900 / rate - 31;
    }
}

int bts_db_gain(int db)
{
    static const short gain[] = {
        3, 3, 3, 4, 4, 5, 5, 6, 6, 7, 8, 9, 10, 11, 13, 14, 16, 18, 20, 23,
        26, 29, 32, 36, 41, 46, 51, 57, 64, 72, 81, 91, 102, 114, 128, 144,
        162, 181, 203, 228, 256, 287, 322, 362, 406, 455, 511, 573, 643, 722,
        810 };

    if (db < BTS_GAIN_MIN_DB)
        db = BTS_GAIN_MIN_DB;
    if (db > BTS_GAIN_MAX_DB)
        db = BTS_GAIN_MAX_DB;
    return gain[db - BTS_GAIN_MIN_DB];
}

/* NAR-080: standard deviation of the pitch of 37.7, in cents, for
 * F0perturb 0, 32, 64, 128 and 255; measured on robotic speech, where no
 * intonation hides it. In between: a straight line. */
static int perturb_cents(int perturb)
{
    static const short at[] = { 0, 32, 64, 128, 255 };
    static const short cents[] = { 0, 54, 108, 332, 504 };
    int i;

    for (i = 1; i < 4 && perturb > at[i]; i++)
        ;
    return cents[i - 1] + (perturb - at[i - 1]) * (cents[i] - cents[i - 1]) /
                          (at[i] - at[i - 1]);
}

/* The V37 fields, with the steps measured on the sound of 37.7
 * (tests/compat/narrator_sound.c and tools/v37_measure.py, 2026-12-18). */
static void convert_v37(const struct bts_request *req, struct bts_voice *voice)
{
    const int enthusiasm = req->new_fields ? req->enthusiasm : 32;
    int i;

    /* NAR-079: above 32 the accents of 37.7 rise by about half a semitone
     * for each 32, below 32 they fall a little. In espeak-ng a wider range
     * raises the whole contour, so the factor is small: measured with the
     * same tool on our sound. */
    if (enthusiasm >= 32)
        voice->range_permille = 1000 + (enthusiasm - 32) * 1000 / 420;
    else
        voice->range_permille = 1000 - (32 - enthusiasm) * 40 / 32;
    /* Our decision: in robotic mode, where 37.7 ignores F0enthusiasm, it
     * brings back some intonation above 32, all of the voice's at 255. */
    voice->robotic_permille =
        enthusiasm > 32 ? (enthusiasm - 32) * 1000 / (255 - 32) : 0;
    voice->perturb_cents = req->new_fields ? perturb_cents(req->perturb) : 0;
    for (i = 0; i < 3; i++) {
        /* NAR-081: 5% for each step, kept inside what still speaks */
        int permille = 1000 + 50 * (req->new_fields ? req->formant[i] : 0);
        voice->formant_permille[i] = permille < 300 ? 300 :
                                     permille > 2500 ? 2500 : permille;
        /* NAR-082 */
        voice->amplitude_gain[i] =
            bts_db_gain(req->new_fields ? req->amplitude[i] : 0);
    }
    /* NAR-083 */
    voice->voicing_gain = bts_db_gain(req->new_fields ? req->voicing : 0);
    voice->frication_gain = bts_db_gain(req->new_fields ? req->frication : 0);
}

int bts_check_request(const struct bts_request *req)
{
    /* The order is part of the contract: NAR-051. */
    if (req->nm_masks == 0)
        return BTS_ERR_CANT_ALLOC;
    if (req->rate < 40 || req->rate > 400)
        return BTS_ERR_RATE;
    if (req->pitch < 65 || req->pitch > 320)
        return BTS_ERR_PITCH;
    if (req->mode < BTS_MODE_NATURAL || req->mode > BTS_MODE_MANUAL)
        return BTS_ERR_MODE;
    if (req->sex < BTS_SEX_MALE || req->sex > BTS_SEX_GIRL) /* NAR-084 */
        return BTS_ERR_SEX;
    if (req->sampfreq < 5000 || req->sampfreq > 28000)
        return BTS_ERR_FREQ;
    if (req->volume < 0 || req->volume > FULL_VOLUME)
        return BTS_ERR_VOLUME;
    if (req->new_fields) {
        if (req->centralize < 0 || req->centralize > 100)
            return BTS_ERR_CENTRALIZE;
        if (req->centralize > 0 && !is_central_vowel(req->centphon))
            return BTS_ERR_CENTPHON;
    }
    return 0;
}

void bts_convert_request(const struct bts_request *req,
                         struct bts_voice *voice)
{
    voice->language = 0; /* the narrator phonemes are English */
    voice->factory = req->rate == BTS_DEFAULT_RATE &&
                     req->pitch == BTS_DEFAULT_PITCH &&
                     req->sex == BTS_SEX_MALE;
    /* NAR-084: before the voice breaks, boys and girls speak alike, both
     * from the female voice; the boy's formants are a little lower. */
    const int child = req->sex == BTS_SEX_BOY || req->sex == BTS_SEX_GIRL;

    /* NAR-085: 37.7 makes its samples at sampfreq, played at that rate:
     * the same length, but pitch and formants move with it. */
    const long freq = (long)req->sampfreq * 1000 / BTS_DEFAULT_SAMPFREQ;
    long hz;

    voice->female = req->sex == BTS_SEX_FEMALE || child;
    voice->throat_permille = (int)((req->sex == BTS_SEX_GIRL ? 1180 :
                                    req->sex == BTS_SEX_BOY ? 1120 : 1000) *
                                   freq / 1000);

    convert_rate(req->rate, voice);

    /* Most programs never touch the pitch, not even for a female voice: the
     * factory value means the voice's own pitch, or it would sound male. */
    /* NAR-084: a child always half as high again; never above 320 Hz. */
    voice->pitch_permille = (int)((child ? 1500 : 1000) * freq / 1000);
    hz = req->pitch == BTS_DEFAULT_PITCH ? 0 :
         req->pitch * (long)voice->pitch_permille / 1000;
    voice->pitch_hz = (int)(hz > 320 ? 320 : hz == 0 ? 0 : hz < 20 ? 20 : hz);
    voice->flat = req->mode == BTS_MODE_ROBOTIC;
    /* NAR-088: robotic mode is the Robot effect; the preferences may give
     * another effect to the factory requests (bts_prefs_convert) */
    voice->effect = voice->flat ? BTS_EFFECT_ROBOT : BTS_EFFECT_NONE;
    voice->heavy = 0;
    voice->volume_percent = (req->volume * 100 + FULL_VOLUME / 2) /
                            FULL_VOLUME;
    convert_v37(req, voice);
}
