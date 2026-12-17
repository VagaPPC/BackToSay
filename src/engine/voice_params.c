/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The public functions of espeak-ng cannot go below 80 words per minute or
 * above about 200 Hz, so this file changes the loaded voice itself. */
#include "voice_params.h"

#include <stdbool.h>
#include <stdio.h>
#include <espeak-ng/espeak_ng.h>
#include <espeak-ng/speak_lib.h>

#include "phoneme.h"
#include "voice.h"
#include "synthesize.h"

/* Pitches inside espeak-ng are in Hz, 12 bits of fraction. */
#define HZ(x) ((x) * 4096L)

/* The values of the voice file, before our changes. */
static struct {
    int pitch_base, pitch_range, flutter;
    int speedf1, speedf2, speedf3;
} own;

int bts_load_voice(const char *name)
{
    if (espeak_SetVoiceByName(name) != EE_OK)
        return 0;
    own.pitch_base = voice->pitch_base;
    own.pitch_range = voice->pitch_range;
    own.flutter = voice->flutter;
    own.speedf1 = voice->speedf1;
    own.speedf2 = voice->speedf2;
    own.speedf3 = voice->speedf3;
    return 1;
}

/* Middle of the natural pitch: a voice file says "pitch LOW HIGH", stored as
 * (LOW - 9) << 12 and (HIGH - LOW) * 108. */
static long own_hz(void)
{
    return own.pitch_base / 4096 + 9 + own.pitch_range / 216;
}

void bts_apply_voice(const struct bts_voice *params)
{
    voice->pitch_base = own.pitch_base;
    voice->pitch_range = own.pitch_range;
    voice->flutter = own.flutter;
    if (params->flat) {
        voice->pitch_base = HZ(params->pitch_hz ? params->pitch_hz : own_hz());
        voice->pitch_range = 0;
        voice->flutter = 0;
    } else if (params->pitch_hz) {
        /* The original speaks, on average, 7% above the pitch it is given. */
        long permille = 1070L * params->pitch_hz / own_hz();
        voice->pitch_base = own.pitch_base / 100 * permille / 10;
        voice->pitch_range = own.pitch_range * permille / 1000;
    }
    voice->speedf1 = own.speedf1 * params->stretch_percent / 100;
    voice->speedf2 = own.speedf2 * params->stretch_percent / 100;
    voice->speedf3 = own.speedf3 * params->stretch_percent / 100;

    espeak_SetParameter(espeakRATE, params->wpm, 0); /* reads speedf1-3 */
    espeak_SetParameter(espeakVOLUME, params->volume_percent, 0);
    DoVoiceChange(voice); /* wavegen works on its own copy */
}
