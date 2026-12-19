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

#include "effects.h"
#include "phoneme.h"
#include "voice.h"
#include "synthesize.h"

/* Pitches inside espeak-ng are in Hz, 12 bits of fraction. */
#define HZ(x) ((x) * 4096L)

/* The values of the voice file, before our changes. */
static struct {
    int pitch_base, pitch_range, flutter;
    int speedf1, speedf2, speedf3;
    int freq[N_PEAKS], height[3]; /* every formant; heights of F1-F3 */
    int voicing, consonant_amp, consonant_ampv;
    int echo_delay, echo_amp, roughness;
    int klattv[8], breath[N_PEAKS];
} own;

int bts_load_voice(const char *name)
{
    int i;

    if (espeak_SetVoiceByName(name) != EE_OK)
        return 0;
    own.pitch_base = voice->pitch_base;
    own.pitch_range = voice->pitch_range;
    own.flutter = voice->flutter;
    own.speedf1 = voice->speedf1;
    own.speedf2 = voice->speedf2;
    own.speedf3 = voice->speedf3;
    for (i = 0; i < N_PEAKS; i++)
        own.freq[i] = voice->freq[i];
    for (i = 0; i < 3; i++)
        own.height[i] = voice->height[i + 1];
    own.voicing = voice->voicing;
    own.consonant_amp = voice->consonant_amp;
    own.consonant_ampv = voice->consonant_ampv;
    own.echo_delay = voice->echo_delay;
    own.echo_amp = voice->echo_amp;
    own.roughness = voice->roughness;
    for (i = 0; i < 8; i++)
        own.klattv[i] = voice->klattv[i];
    for (i = 0; i < N_PEAKS; i++)
        own.breath[i] = voice->breath[i];
    return 1;
}

/* Middle of the natural pitch: a voice file says "pitch LOW HIGH", stored as
 * (LOW - 9) << 12 and (HIGH - LOW) * 108. */
static long own_hz(void)
{
    return own.pitch_base / 4096 + 9 + own.pitch_range / 216;
}

/* The pitch the voice speaks around: the one asked for, or its own, higher
 * for a child (NAR-084), never above the highest of the narrator. */
static long asked_hz(const struct bts_voice *params)
{
    long hz;

    if (params->pitch_hz)
        return params->pitch_hz;
    hz = own_hz() * params->pitch_permille / 1000;
    return hz > 320 ? 320 : hz < 20 ? 20 : hz;
}

/* NAR-080: espeak-ng adds to the pitch, in Hz << 12, its flutter table times
 * the flutter. The table has a standard deviation of 53.4, and a semitone is
 * 1/17.31 of the pitch for each 100 cents: */
static int perturb_flutter(const struct bts_voice *params)
{
    const long hz = asked_hz(params);

    return (int)(hz * params->perturb_cents * 4096L / (1731L * 534 / 10));
}

/* NAR-081 to NAR-084. freq2 and height2 are the values that espeak-ng goes
 * back to after an embedded command: they must change too. */
static void v37_sound(const struct bts_voice *params)
{
    int i;

    for (i = 0; i < N_PEAKS; i++) {
        long f = own.freq[i] * (long)params->throat_permille / 1000;

        if (i >= 1 && i <= 3)
            f = f * params->formant_permille[i - 1] / 1000;
        voice->freq[i] = voice->freq2[i] = (short)f;
    }
    for (i = 0; i < 3; i++) {
        voice->height[i + 1] = voice->height2[i + 1] =
            (short)(own.height[i] * params->amplitude_gain[i] / 256);
    }
    voice->voicing = own.voicing * params->voicing_gain / 256;
    voice->consonant_amp = own.consonant_amp * params->frication_gain / 256;
    voice->consonant_ampv = own.consonant_ampv * params->frication_gain / 256;
}

/* The voice half of an effect (effects.h), on what the request made. */
static void apply_effect(const struct bts_voice *params)
{
    /* the noise of the whisper voice of espeak-ng, F1 to F6 */
    static const short whisper[6] = { 75, 75, 50, 40, 15, 10 };
    const struct bts_effect *e =
        &bts_effects[params->effect > 0 && params->effect < BTS_EFFECTS
                         ? params->effect : BTS_EFFECT_NONE];
    long range;
    int i;

    voice->echo_delay = own.echo_delay;
    voice->echo_amp = own.echo_amp;
    voice->roughness = own.roughness;
    for (i = 0; i < 8; i++)
        voice->klattv[i] = own.klattv[i];
    for (i = 0; i < N_PEAKS; i++)
        voice->breath[i] = own.breath[i];
    if (e == &bts_effects[BTS_EFFECT_NONE])
        return;
    if (!params->flat) { /* robotic mode keeps the pitch it asked for */
        voice->pitch_base = voice->pitch_base / 100 * e->pitch_permille / 10;
        voice->pitch_range = voice->pitch_range * e->pitch_permille / 1000;
        /* around the same middle: base + range / 216 Hz (own_hz()) */
        range = voice->pitch_range * (long)e->range_permille / 1000;
        voice->pitch_base += (voice->pitch_range - range) * 4096 / 216;
        voice->pitch_range = range;
        voice->flutter += e->flutter;
    }
    voice->speedf1 = voice->speedf1 * e->stretch_percent / 100;
    voice->speedf2 = voice->speedf2 * e->stretch_percent / 100;
    voice->speedf3 = voice->speedf3 * e->stretch_percent / 100;
    for (i = 0; i < N_PEAKS; i++)
        voice->freq[i] = voice->freq2[i] =
            (short)(voice->freq[i] * (long)e->throat_permille / 1000);
    if (e->echo_ms) {
        voice->echo_delay = e->echo_ms;
        voice->echo_amp = e->echo_amp;
    }
    if (e->roughness >= 0)
        voice->roughness = e->roughness;
    if (!params->heavy)
        return;
    if (e->klatt) { /* as the "klatt" line of a voice file */
        for (i = 0; i < 8; i++)
            voice->klattv[i] = 0;
        voice->klattv[0] = e->klatt;
        voice->klattv[KLATT_Kopen] = -40;
    }
    if (e->breath) {
        voice->breath[0] = 1;
        for (i = 0; i < 6 && i + 1 < N_PEAKS; i++)
            voice->breath[i + 1] = whisper[i] * e->breath / 100;
    }
}

void bts_apply_voice(const struct bts_voice *params)
{
    voice->pitch_base = own.pitch_base;
    voice->pitch_range = own.pitch_range;
    voice->flutter = own.flutter;
    if (params->flat) {
        const long hz = asked_hz(params);
        /* NAR-079: the range of the voice at this pitch, part of it; around
         * the pitch asked for, which a range of 0 gives exactly (NAR-073).
         * pitch_range / 216 is half of the range in Hz. */
        const long range = own.pitch_range * hz / own_hz() *
                           params->robotic_permille / 1000;
        voice->pitch_base = HZ(hz) - range * 4096 / 216;
        voice->pitch_range = range;
        voice->flutter = 0;
    } else if (params->pitch_hz) {
        /* The original speaks, on average, 7% above the pitch it is given. */
        long permille = 1070L * params->pitch_hz / own_hz();
        voice->pitch_base = own.pitch_base / 100 * permille / 10;
        voice->pitch_range = own.pitch_range * permille / 1000;
    } else if (params->pitch_permille != 1000) { /* NAR-084, NAR-085 */
        long permille = 1000L * asked_hz(params) / own_hz();
        voice->pitch_base = own.pitch_base / 100 * permille / 10;
        voice->pitch_range = own.pitch_range * permille / 1000;
    }
    if (!params->flat) /* NAR-079 */
        voice->pitch_range = voice->pitch_range * params->range_permille /
                             1000;
    if (params->perturb_cents > 0) /* NAR-080, robotic too as in 37.7 */
        voice->flutter += perturb_flutter(params);
    v37_sound(params);
    voice->speedf1 = own.speedf1 * params->stretch_percent / 100;
    voice->speedf2 = own.speedf2 * params->stretch_percent / 100;
    voice->speedf3 = own.speedf3 * params->stretch_percent / 100;
    apply_effect(params);

    espeak_SetParameter(espeakRATE, params->wpm, 0); /* reads speedf1-3 */
    espeak_SetParameter(espeakVOLUME, params->volume_percent, 0);
    DoVoiceChange(voice); /* wavegen works on its own copy */
}
