/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Asks our check the questions that were asked to the original, and compares
 * with its recorded answers. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "narrator_params.h"

#define ANSWERS TESTS_DIR "/compat/expected/narrator-37.7.txt"

static int failed, asked;

static struct bts_request factory(void)
{
    struct bts_request r = { 150, 110, 0, 0, 64, 22200, 4, 1, 0, NULL };
    return r;
}

static void check(const char *what, const struct bts_request *r, int expected)
{
    int got = bts_check_request(r);

    asked++;
    if (got != expected) {
        printf("%s: error %d, the original says %d\n", what, got, expected);
        failed = 1;
    }
}

static void same(const char *what, long got, long expected)
{
    if (got != expected) {
        printf("%s: %ld, expected %ld\n", what, got, expected);
        failed = 1;
    }
}

/* "wrong together" lines: every field wrong, minus one more each time. */
static int wrong_together(const char *left, struct bts_request *r)
{
    static const char *names[] = { "all", "-rate", "-pitch", "-mode", "-sex",
                                   "-sampfreq", "-volume" };
    int i;

    for (i = 0; i < 7 && strcmp(left, names[i]) != 0; i++)
        ;
    if (i == 7)
        return 0;
    if (i < 1) r->rate = 1;
    if (i < 2) r->pitch = 1;
    if (i < 3) r->mode = 9;
    if (i < 4) r->sex = 9;
    if (i < 5) r->sampfreq = 1;
    if (i < 6) r->volume = 99;
    return 1;
}

/* Builds the request of a recorded question; 0 if it is not about fields. */
static int question(const char *what, struct bts_request *r)
{
    static char phon[20];
    char name[20], left[20];
    int v;

    *r = factory();
    if (sscanf(what, "wrong together %19s", left) == 1)
        return wrong_together(left, r);
    if (sscanf(what, "centralize %d, centphon %19s", &v, phon) == 2) {
        r->centralize = v;
        r->centphon = strcmp(phon, "null") == 0 ? NULL : phon;
        return 1;
    }
    if (strncmp(what, "centphon [", 10) == 0) {
        snprintf(phon, sizeof(phon), "%.*s", (int)strcspn(what + 10, "]"),
                 what + 10);
        r->centralize = 50;
        r->centphon = phon;
        return 1;
    }
    if (strcmp(what, "centralize 101 without NEWIORB") == 0) {
        r->new_fields = 0;
        r->centralize = 101;
        return 1;
    }
    if (strcmp(what, "wrong volume and no masks") == 0 ||
        strcmp(what, "wrong rate and no masks") == 0 ||
        strcmp(what, "wrong centralize and no masks") == 0) {
        r->rate = r->volume = r->centralize = 999;
        r->nm_masks = 0;
        return 1;
    }
    if (strcmp(what, "wrong volume and centralize") == 0) {
        r->volume = 99;
        r->centralize = 101;
        return 1;
    }
    if (sscanf(what, "%19s %d", name, &v) != 2 ||
        strchr(strchr(what, ' ') + 1, ' ') != NULL)
        return 0;
    if (strcmp(name, "rate") == 0) r->rate = v;
    else if (strcmp(name, "pitch") == 0) r->pitch = v;
    else if (strcmp(name, "mode") == 0) r->mode = v;
    else if (strcmp(name, "sex") == 0) r->sex = v;
    else if (strcmp(name, "volume") == 0) r->volume = v;
    else if (strcmp(name, "sampfreq") == 0) r->sampfreq = v;
    else if (strcmp(name, "nm_masks") == 0) r->nm_masks = v;
    else if (strcmp(name, "centralize") == 0) r->centralize = v;
    else return 0;
    return 1;
}

static void central_vowels(char *list)
{
    char name[3] = "AA", find[5];
    int i;

    for (i = 0; i < 26 * 26; i++) {
        struct bts_request r = factory();
        name[0] = 'A' + i / 26;
        name[1] = 'A' + i % 26;
        snprintf(find, sizeof(find), " %s ", name);
        r.centralize = 50;
        r.centphon = name;
        check(name, &r, strstr(list, find) ? 0 : BTS_ERR_CENTPHON);
    }
}

static void replay(void)
{
    char line[300];
    int vowels = 0;
    FILE *f = fopen(ANSWERS, "r");

    if (f == NULL) {
        printf("cannot read %s\n", ANSWERS);
        exit(1);
    }
    while (fgets(line, sizeof(line), f)) {
        struct bts_request r;
        char *answer = strstr(line, ": error ");
        line[strcspn(line, "\n")] = 0;
        if (strncmp(line, "centphon accepted:", 18) == 0) {
            strcat(line, " ");
            central_vowels(line + 18);
            vowels = 1;
        } else if (answer != NULL) {
            int code = atoi(answer + 8);
            *answer = 0;
            /* phonemes are checked elsewhere */
            if (code != BTS_ERR_PHONEME && question(line, &r))
                check(line, &r, code);
        }
    }
    fclose(f);
    same("vowel list found", vowels, 1);
    if (asked < 26 * 26 + 40) {
        printf("only %d questions recognised\n", asked);
        failed = 1;
    }
}

static void convert(void)
{
    struct bts_request r = factory();
    struct bts_voice v;
    int rate, slower = 0;

    bts_convert_request(&r, &v);
    same("factory", v.factory, 1);
    same("factory wpm", v.wpm, 150);
    same("factory pitch", v.pitch_hz, 0);
    same("factory volume", v.volume_percent, 100);
    r.volume = 32;
    bts_convert_request(&r, &v);
    same("factory with another volume", v.factory, 1);
    same("half volume", v.volume_percent, 50);
    r.volume = 0;
    bts_convert_request(&r, &v);
    same("no volume", v.volume_percent, 0);
    r.volume = 1;
    bts_convert_request(&r, &v);
    same("lowest volume is not silence", v.volume_percent, 2);
    r = factory();
    r.mode = 1;
    bts_convert_request(&r, &v);
    same("factory with another mode", v.factory, 1);
    r = factory();
    r.rate = 151;
    bts_convert_request(&r, &v);
    same("another rate is not factory", v.factory, 0);
    r = factory();
    r.sex = 1;
    bts_convert_request(&r, &v);
    same("female", v.female, 1);
    same("female is not factory", v.factory, 0);
    same("female keeps her own pitch", v.pitch_hz, 0);
    r.pitch = 200;
    r.mode = 1;
    bts_convert_request(&r, &v);
    same("pitch", v.pitch_hz, 200);
    same("flat", v.flat, 1);
    r.mode = 2; /* NAR-077 */
    bts_convert_request(&r, &v);
    same("manual is as natural", v.flat, 0);
    r = factory();
    for (rate = 40; rate <= 400; rate++) {
        r.rate = rate;
        bts_convert_request(&r, &v);
        /* a higher rate is never slower */
        if (v.wpm < 80 || v.wpm > 450 || v.stretch_percent < 100 ||
            v.wpm * 1000 / v.stretch_percent < slower) {
            printf("rate %d: wpm %d stretch %d\n", rate, v.wpm,
                   v.stretch_percent);
            failed = 1;
        }
        slower = v.wpm * 1000 / v.stretch_percent;
    }
}

int main(void)
{
    replay();
    convert();
    printf("narrator params: %d questions, %s\n", asked,
           failed ? "FAILED" : "passed");
    return failed;
}
