/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Speaks with espeak-ng and checks that speed, pitch and volume come out as
 * the original's do. Run in the directory of the voice data. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <espeak-ng/espeak_ng.h>
#include <espeak-ng/speak_lib.h>

#include "check.h"
#include "voice.h" /* to read the formants of the loaded voice */
#include "voice_params.h"

#define MAX_SAMPLES (22050 * 180)
#define MEDIUM TESTS_DIR "/texts/en-medium.txt"
#define LONG TESTS_DIR "/texts/en-long.txt"

static short store[MAX_SAMPLES];
static int samples, rate_hz, failed;
static char text[2000];

static int on_audio(short *wav, int n, espeak_EVENT *events)
{
    (void)events;
    if (wav != NULL && samples + n <= MAX_SAMPLES) {
        /* low byte first, on 68k too */
        const unsigned char *byte = (const unsigned char *)wav;
        for (; n > 0; n--, byte += 2)
            store[samples++] = (short)(byte[0] | byte[1] << 8);
    }
    return 0;
}

static struct bts_request factory(void)
{
    struct bts_request r = { .rate = 150, .pitch = 110, .volume = 64,
                             .sampfreq = 22200, .nm_masks = 4 };
    return r;
}

static void read_text(const char *name)
{
    FILE *f = fopen(name, "r");
    size_t n = f ? fread(text, 1, sizeof(text) - 1, f) : 0;

    if (n == 0) {
        printf("cannot read %s\n", name);
        exit(1);
    }
    text[n] = 0;
    fclose(f);
}

/* How strong the high sounds are, at any volume. */
static double sharpness(void)
{
    long long steps = 0, all = 1;
    int i;

    for (i = 1; i < samples; i++) {
        long step = store[i] - store[i - 1];
        steps += (long long)step * step;
        all += (long)store[i] * store[i];
    }
    /* no long long to double: see "FPU and compiler" in espeak-libc.md */
    return (long)(steps * 100000 / all);
}

/* Milliseconds of speech. */
static int speak(const struct bts_request *r)
{
    struct bts_voice v;

    samples = 0;
    bts_convert_request(r, &v);
    bts_apply_voice(&v);
    espeak_ng_SetRandSeed(1);
    if (bts_check_request(r) != 0 ||
        espeak_Synth(text, strlen(text) + 1, 0, POS_CHARACTER, 0,
                     espeakCHARS_UTF8, NULL, NULL) != EE_OK) {
        printf("cannot speak\n");
        exit(1);
    }
    return (int)(samples * 1000LL / rate_hz);
}

static double loudness(void)
{
    long long sum = 0;
    double square, root = 1;
    int i;

    for (i = 0; i < samples; i++)
        sum += (long)store[i] * store[i];
    square = samples ? (long)(sum / samples) : 0;
    for (i = 0; i < 40; i++) /* our C library has no sqrt() */
        root = (root + square / root) / 2;
    return root;
}

static int by_value(const void *a, const void *b)
{
    double d = *(const double *)a - *(const double *)b;
    return d < 0 ? -1 : d > 0;
}

/* Twelve bits of a sample, so that the sums below fit in 32 bits: this must
 * not take minutes on a 68k without FPU. */
static long small(int i)
{
    return store[i] >> 4;
}

/* Median pitch of the voiced parts, by autocorrelation on 40 ms frames;
 * spread receives the distance between the 10th and 90th percentile. */
static double pitch(double *spread)
{
    static double found[3000];
    const int frame = rate_hz / 25, longest = rate_hz / 50;
    const double floor = loudness() * 0.5 / 16;
    int start, n = 0;

    for (start = 0; start + frame + longest + 2 < samples && n < 3000;
         start += frame) {
        static double like[2000];
        const int shortest = rate_hz / 500;
        double best = 0;
        long xx = 0, yy[2] = { 0, 0 }; /* of the even and odd lags */
        int lag, i;
        for (i = 0; i < frame; i += 2) {
            xx += small(start + i) * small(start + i);
            for (lag = shortest; lag < shortest + 2; lag++)
                yy[lag & 1] += small(start + i + lag) * small(start + i + lag);
        }
        if (xx < floor * floor * frame / 2)
            continue;
        for (lag = shortest; lag <= longest; lag++) {
            const short *x = store + start, *y = x + lag, *end = x + frame;
            long xy = 0, out = small(start + lag),
                 in = small(start + lag + ((frame + 1) & ~1));
            for (; x < end; x += 2, y += 2)
                xy += (long)(*x >> 4) * (*y >> 4);
            /* squared */
            like[lag] = xy <= 0 ? 0 : (double)xy * xy /
                                      ((double)xx * yy[lag & 1] + 1);
            /* the same sum two samples later */
            yy[lag & 1] += in * in - out * out;
            if (like[lag] > best)
                best = like[lag];
        }
        if (best < 0.85 * 0.85)
            continue;
        /* the first peak almost as good as the best, not its double */
        for (lag = shortest; like[lag] < best * 0.95 * 0.95; lag++)
            ;
        while (lag < longest && like[lag + 1] > like[lag])
            lag++;
        found[n++] = (double)rate_hz / lag;
    }
    if (n < 10) {
        printf("no pitch found\n");
        exit(1);
    }
    qsort(found, n, sizeof(found[0]), by_value);
    *spread = found[n * 9 / 10] - found[n / 10];
    return found[n / 2];
}

/* printf rounds 220.5 down on Linux and up with libnix. */
static long nearest(double x)
{
    return (long)(x < 0 ? x - 0.5 : x + 0.5);
}

static void within(const char *what, double got, double expected, double pct)
{
    const double off = got < expected ? expected - got : got - expected;
    int bad = off > expected * pct / 100;

    printf("%-24s %7ld, expected %7ld (%+ld%%)%s\n", what, nearest(got),
           nearest(expected), nearest((got - expected) * 100 / expected),
           bad ? " FAILED" : "");
    failed |= bad;
}

static void above(const char *what, double got, double floor)
{
    int bad = got <= floor;

    printf("%-24s %7ld, more than %7ld%s\n", what, nearest(got),
           nearest(floor), bad ? " FAILED" : "");
    failed |= bad;
}

static void below(const char *what, double got, double ceiling)
{
    int bad = got >= ceiling;

    printf("%-24s %7ld, less than %7ld%s\n", what, nearest(got),
           nearest(ceiling), bad ? " FAILED" : "");
    failed |= bad;
}

/* NAR-079 to NAR-083, on the sound or on the voice that makes it. */
static void v37(double full, double spread)
{
    struct bts_request r = factory();
    double wide, plain;
    int f1, h3, flutter;

    r.new_fields = 1;
    r.enthusiasm = 32;
    speak(&r);
    plain = sharpness();
    f1 = voice->freq[1];
    h3 = voice->height[3];
    flutter = voice->flutter;
    r.enthusiasm = 128;
    speak(&r);
    pitch(&wide);
    above("enthusiasm 128, spread", wide, spread * 1.15);
    /* robotic: one tone at 32 (NAR-073), some intonation above */
    r.mode = BTS_MODE_ROBOTIC;
    r.enthusiasm = 255;
    speak(&r);
    pitch(&wide);
    above("robotic, enthusiasm 255", wide, spread * 0.5);
    r.mode = BTS_MODE_NATURAL;
    r.enthusiasm = 32;
    /* the pitch wanders too fast for pitch() to follow */
    r.perturb = 128;
    speak(&r);
    above("perturb 128, flutter", voice->flutter, flutter * 10);
    r.perturb = 0;
    r.formant[0] = 6;
    r.amplitude[2] = -6;
    speak(&r);
    within("F1 +6, freq", voice->freq[1], f1 * 1.3, 1);
    within("A3 -6 dB, height", voice->height[3], h3 * 0.5, 1);
    r.formant[0] = r.amplitude[2] = 0;
    r.voicing = -10;
    speak(&r);
    below("voicing -10 dB, loudness", loudness(), full * 0.5);
    r.voicing = 0;
    r.frication = 10;
    speak(&r);
    above("frication +10, sharpness", sharpness(), plain * 1.2);
}

int main(void)
{
    /* Milliseconds of narrator.device 37.7 for the same words, in the
     * phonemes of translator.library 37.1. */
    static const struct { int rate, ms; } speed[] = {
        { 40, 22009 }, { 60, 14688 }, { 80, 11016 }, { 110, 8018 },
        { 150, 5856 }, { 200, 4392 }, { 250, 3486 }, { 300, 2928 },
        { 350, 2487 }, { 400, 2161 } };
    static const struct { int rate, ms; } speed_long[] = {
        { 40, 109509 }, { 60, 73045 }, { 80, 54708 }, { 100, 43669 },
        { 125, 35116 }, { 150, 29074 }, { 200, 21822 }, { 300, 14502 },
        { 400, 10713 } };
    /* Median Hz of the same device. */
    static const struct { int pitch, hz; } tone[] = {
        { 65, 70 }, { 160, 172 }, { 220, 234 }, { 320, 333 } };
    struct bts_request r;
    double hz, spread, full, own_pitch, plain;
    char what[40];
    int i, ms, length, own_f2 = 0;

    rate_hz = espeak_Initialize(AUDIO_OUTPUT_SYNCHRONOUS, 0, DATA_DIR,
                                espeakINITIALIZE_DONT_EXIT);
    if (rate_hz <= 0 || !bts_load_voice("gmw/en")) { /* the plain voice */
        printf("cannot load the voice\n");
        return 1;
    }
    espeak_SetSynthCallback(on_audio);
    read_text(MEDIUM);

    r = factory();
    speak(&r);
    plain = sharpness();
    /* espeak-ng does not complain when the file of a variant is missing */
    if (!bts_load_voice(BTS_VOICE_MALE) || speak(&r) == 0 ||
        sharpness() > plain * 0.8) {
        printf("our male voice is not softer than the plain one FAILED\n");
        failed = 1;
    }
    full = loudness();
    own_pitch = pitch(&spread);
    length = samples;
    v37(full, spread);

    for (i = 0; i < (int)(sizeof(speed) / sizeof(speed[0])); i++) {
        r = factory();
        r.rate = speed[i].rate;
        ms = speak(&r);
        sprintf(what, "rate %d, ms", r.rate);
        within(what, ms, speed[i].ms, 9);
    }
    read_text(LONG);
    for (i = 0; i < (int)(sizeof(speed_long) / sizeof(speed_long[0])); i++) {
        r = factory();
        r.rate = speed_long[i].rate;
        ms = speak(&r);
        sprintf(what, "long, rate %d, ms", r.rate);
        within(what, ms, speed_long[i].ms, 9);
    }
    read_text(MEDIUM);
    for (i = 0; i < (int)(sizeof(tone) / sizeof(tone[0])); i++) {
        r = factory();
        r.pitch = tone[i].pitch;
        speak(&r);
        hz = pitch(&spread);
        sprintf(what, "pitch %d, Hz", r.pitch);
        within(what, hz, tone[i].hz, 10);
        r.mode = BTS_MODE_ROBOTIC;
        speak(&r);
        hz = pitch(&spread);
        sprintf(what, "robotic %d, Hz", r.pitch);
        within(what, hz, r.pitch, 3);
        if (spread > r.pitch * 0.04) {
            printf("robotic %d: the pitch moves by %ld Hz FAILED\n", r.pitch,
                   nearest(spread));
            failed = 1;
        }
    }
    r = factory();
    r.volume = 32;
    speak(&r);
    within("volume 32, loudness", loudness(), full / 2, 5);
    r.volume = 0;
    speak(&r);
    if (loudness() > 1) {
        printf("volume 0 is not silent FAILED\n");
        failed = 1;
    }
    within("volume 0, samples", samples, length, 1);

    /* Nothing of the requests above may remain. Not compared sample by sample:
     * espeak-ng keeps the phase of its wave from one text to the next. */
    r = factory();
    speak(&r);
    within("factory again, samples", samples, length, 1);
    within("factory again, Hz", pitch(&spread), own_pitch, 3);
    within("factory again, loudness", loudness(), full, 3);

    /* The female voice: as long as the male one, at her own pitch if the
     * program does not ask for another. */
    if (!bts_load_voice("gmw/en+f2") || speak(&r) == 0)
        failed = 1;
    plain = sharpness();
    r.sex = BTS_SEX_FEMALE;
    if (bts_load_voice(BTS_VOICE_FEMALE))
        own_f2 = voice->freq[2];
    if (!bts_load_voice(BTS_VOICE_FEMALE) || speak(&r) == 0 ||
        sharpness() > plain * 0.8) {
        printf("our female voice is not softer than f2 FAILED\n");
        failed = 1;
    }
    within("female, samples", samples, length, 5);
    within("female, Hz", pitch(&spread), 181, 10);
    r.pitch = 220;
    speak(&r);
    within("female 220, Hz", pitch(&spread), 234, 10);

    /* NAR-084: a girl is the female voice half as high again, with formants
     * 18% higher, as long as the woman. */
    r = factory();
    r.sex = BTS_SEX_GIRL;
    speak(&r);
    within("girl, samples", samples, length, 5);
    within("girl, Hz", pitch(&spread), 181 * 3 / 2, 10);
    within("girl, F2", voice->freq[2], own_f2 * 118 / 100, 1);
    r.pitch = 200;
    speak(&r);
    within("girl 200, Hz", pitch(&spread), 321, 10);

    /* NAR-085: at half the sampfreq of 37.7, an octave lower, as long. */
    r = factory();
    r.sex = BTS_SEX_FEMALE;
    r.sampfreq = 11100;
    speak(&r);
    within("sampfreq 11100, samples", samples, length, 5);
    within("sampfreq 11100, Hz", pitch(&spread), 181 / 2, 10);
    within("sampfreq 11100, F2", voice->freq[2], own_f2 / 2, 1);
    espeak_Terminate();
    printf("voice params: %s\n", failed ? "FAILED" : "passed");
    return failed;
}
