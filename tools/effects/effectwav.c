/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Linux only: one text with one effect into a WAV file, through the same
 * voice code and filter as the worker, to tune the effects by ear. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <espeak-ng/espeak_ng.h>
#include <espeak-ng/speak_lib.h>

#include "effects.h"
#include "voice_params.h"

#define MOST (22050L * 60) /* one minute */

static short *store;
static long stored;
static struct bts_filter filter;

static int on_audio(short *wav, int n, espeak_EVENT *events)
{
    (void)events;
    if (wav == NULL || n <= 0)
        return 0;
    if (stored + n > MOST)
        n = (int)(MOST - stored);
    memcpy(store + stored, wav, (size_t)n * sizeof(short));
    bts_filter_run(&filter, store + stored, n); /* the host is little-endian */
    stored += n;
    return 0;
}

static void put_le(FILE *f, unsigned long v, int bytes)
{
    while (bytes-- > 0) {
        fputc((int)(v & 255), f);
        v >>= 8;
    }
}

static int write_wav(const char *name, long rate)
{
    FILE *f = fopen(name, "wb");
    int bad;

    if (f == NULL)
        return 0;
    fputs("RIFF", f);
    put_le(f, 36 + (unsigned long)stored * 2, 4);
    fputs("WAVEfmt ", f);
    put_le(f, 16, 4);
    put_le(f, 1, 2);
    put_le(f, 1, 2);
    put_le(f, (unsigned long)rate, 4);
    put_le(f, (unsigned long)rate * 2, 4);
    put_le(f, 2, 2);
    put_le(f, 16, 2);
    fputs("data", f);
    put_le(f, (unsigned long)stored * 2, 4);
    bad = fwrite(store, 2, (size_t)stored, f) != (size_t)stored || ferror(f);
    return fclose(f) == 0 && !bad;
}

int main(int argc, char **argv)
{
    struct bts_request r;
    struct bts_voice v;
    const char *dir, *voice, *effect, *text, *out;
    long rate;
    int e, child_sex = BTS_SEX_MALE;

    if (argc != 6) {
        fputs("effectwav DATADIR VOICE EFFECT TEXT WAVFILE\n"
              "VOICE: such as gmw/en+bts-male\n", stderr);
        return 20;
    }
    dir = argv[1];
    voice = argv[2];
    effect = argv[3];
    text = argv[4];
    out = argv[5];
    e = bts_effect_find(effect);
    if (e == BTS_EFFECT_NONE && strcmp(effect, "none") != 0) {
        fprintf(stderr, "effectwav: no effect %s\n", effect);
        return 20;
    }
    store = malloc(MOST * sizeof(short));
    rate = espeak_Initialize(AUDIO_OUTPUT_SYNCHRONOUS, 60, dir,
                             espeakINITIALIZE_DONT_EXIT);
    if (e == BTS_EFFECT_CHILD && strstr(voice, "+bts-male") != NULL) {
        /* NAR-084: boys and girls both speak from the female voice */
        static char female[64];

        snprintf(female, sizeof(female), "%.*s+bts-female",
                 (int)(strstr(voice, "+bts-male") - voice), voice);
        child_sex = BTS_SEX_BOY;
        voice = female;
    } else if (e == BTS_EFFECT_CHILD) {
        child_sex = BTS_SEX_GIRL;
    }
    if (store == NULL || rate <= 0 || !bts_load_voice(voice)) {
        fprintf(stderr, "effectwav: cannot load %s from %s\n", voice, dir);
        return 20;
    }
    espeak_SetSynthCallback(on_audio);
    /* what OpenDevice puts in a request, as the factory requests have */
    memset(&r, 0, sizeof(r));
    r.rate = BTS_DEFAULT_RATE;
    r.pitch = BTS_DEFAULT_PITCH;
    r.volume = 64;
    r.sampfreq = BTS_DEFAULT_SAMPFREQ;
    r.sex = child_sex;
    bts_convert_request(&r, &v);
    v.effect = e;
    v.heavy = 1;
    bts_apply_voice(&v);
    bts_filter_start(&filter, &bts_effects[e], rate);
    espeak_ng_SetRandSeed(1);
    if (espeak_Synth(text, strlen(text) + 1, 0, POS_CHARACTER, 0,
                     espeakCHARS_UTF8, NULL, NULL) != EE_OK ||
        !write_wav(out, rate)) {
        fprintf(stderr, "effectwav: cannot write %s\n", out);
        return 10;
    }
    espeak_Terminate();
    free(store);
    return 0;
}
