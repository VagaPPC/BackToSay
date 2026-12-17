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
    if (req->sex < BTS_SEX_MALE || req->sex > BTS_SEX_FEMALE)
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
    voice->factory = req->rate == BTS_DEFAULT_RATE &&
                     req->pitch == BTS_DEFAULT_PITCH &&
                     req->sex == BTS_SEX_MALE;
    voice->female = req->sex == BTS_SEX_FEMALE;

    convert_rate(req->rate, voice);

    /* Most programs never touch the pitch, not even for a female voice: the
     * factory value means the voice's own pitch, or it would sound male. */
    voice->pitch_hz = req->pitch == BTS_DEFAULT_PITCH ? 0 : req->pitch;
    voice->flat = req->mode == BTS_MODE_ROBOTIC;
    voice->volume_percent = (req->volume * 100 + FULL_VOLUME / 2) /
                            FULL_VOLUME;
}
