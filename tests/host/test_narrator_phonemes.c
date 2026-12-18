/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Reads the phonemes that were given to the original, compares the errors and
 * their positions, then speaks random phonemes with espeak-ng. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <espeak-ng/espeak_ng.h>
#include <espeak-ng/speak_lib.h>

#include "check.h"
#include "narrator_params.h"
#include "narrator_phonemes.h"
#include "voice_params.h"

#include "phoneme.h"
#include "voice.h"
#include "synthesize.h"
#include "dictionary.h"

#define ANSWERS TESTS_DIR "/compat/expected/narrator-37.7.txt"
#define TRANSLATED TESTS_DIR "/compat/expected/translator-37.1.txt"

static int failed, asked, samples, speaking;
static char out[2000];

static void fail(const char *what, const char *text)
{
    printf("%s [%s] FAILED\n", what, text);
    if (++failed > 20)
        exit(1);
}

static void check_output(int size)
{
    const char *s;
    int bad, open = 0;
    char word[500];
    char codes[500];

    if ((int)strlen(out) >= size)
        fail("output too long", out);
    for (s = out; *s; ) {
        if (s[0] == '[' && s[1] == '[') {
            open++;
            s += 2;
        } else if (s[0] == ']' && s[1] == ']') {
            open--;
            s += 2;
        } else if (open == 1 && *s != ' ') {
            size_t n = strcspn(s, " ]");
            if (n >= 400) {
                fail("word too long", out);
                return;
            }
            memcpy(word, s, n);
            word[n] = 0;
            EncodePhonemes(word, codes, sizeof(codes), &bad);
            if (bad)
                fail("espeak-ng does not know a phoneme of", word);
            if (strlen(codes) > 150)
                fail("too many phonemes in a word", word);
            s += n;
        } else {
            s++;
        }
    }
    if (open)
        fail("brackets", out);
}

/* Error and io_Actual as the device would give them. */
static int read_all(const char *text, long length, long *actual, int size)
{
    struct bts_phonemes p;
    int r;
    long before = -1;

    bts_phonemes_start(&p, text, length);
    while ((r = bts_phonemes_next(&p, out, size)) == 1) {
        if (p.pos <= before)
            fail("no progress", text);
        before = p.pos;
        check_output(size);
        digest_text(out);
        if (speaking &&
            espeak_Synth(out, strlen(out) + 1, 0, POS_CHARACTER, 0,
                         espeakCHARS_UTF8 | espeakPHONEMES | espeakENDPAUSE,
                         NULL, NULL) != EE_OK)
            fail("cannot speak", out);
    }
    *actual = r < 0 ? -p.pos : length;
    digest_number(*actual);
    return r < 0 ? r : 0;
}

/* A word longer than the buffer of espeak-ng: our fork checks the size. */
static void long_word(void)
{
    char text[620] = "[[";
    int i;

    for (i = 0; i < 300; i++)
        strcat(text, "s@");
    strcat(text, "]]");
    if (espeak_Synth(text, strlen(text) + 1, 0, POS_CHARACTER, 0,
                     espeakCHARS_UTF8 | espeakPHONEMES, NULL, NULL) != EE_OK)
        fail("cannot speak", text);
}

static void same(const char *text, long length, int error, long actual)
{
    long got;
    int r = read_all(text, length, &got, sizeof(out));

    asked++;
    if (r != error || got != actual) {
        printf("[%s]: error %d actual %ld, the original says %d %ld\n", text, r,
               got, error, actual);
        failed++;
    }
}

/* "family P accepted: A B C" or "family P refused at N: A B C" */
static void family(char *line)
{
    char pattern[12], text[12], *list = strchr(line, ':') + 1, *name;
    char *star;
    int at = -1;

    if (sscanf(line, "family %11s refused at %d:", pattern, &at) < 1)
        return;
    /* the character asked may be ':' itself, but only inside the list */
    star = strchr(pattern, '*');
    for (name = strtok(list, " "); name; name = strtok(NULL, " ")) {
        strcpy(text, pattern);
        text[star - pattern] = name[0];
        if (star[1] == '*')
            text[star - pattern + 1] = name[1];
        same(text, strlen(text), at < 0 ? 0 : BTS_ERR_PHONEME,
             at < 0 ? (long)strlen(text) : -at);
    }
}

static void odd(char *line)
{
    char text[100], *end = strstr(line, "]: error "), *s;
    int error, n = 0;
    long actual;

    if (end == NULL ||
        sscanf(end, "]: error %d actual %ld", &error, &actual) != 2)
        return;
    for (s = strchr(line, '[') + 1; s < end && n < 99; s++) {
        if (s[0] == '\\' && s[1] == '0') {
            text[n++] = 0;
            s++;
        } else if (s[0] == '\\' && s[1] == 't') {
            text[n++] = 9;
            s++;
        } else {
            text[n++] = *s;
        }
    }
    text[n] = 0;
    same(text, n, error, actual);
}

static void replay(void)
{
    static char line[4000];
    FILE *f = fopen(ANSWERS, "r");

    if (f == NULL) {
        printf("cannot read %s\n", ANSWERS);
        exit(1);
    }
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\n")] = 0;
        if (strncmp(line, "family ", 7) == 0)
            family(line);
        else if (strncmp(line, "odd [", 5) == 0 ||
                 strncmp(line, "phonemes [", 10) == 0)
            odd(line);
    }
    fclose(f);
    if (asked < 1700) {
        printf("only %d questions found FAILED\n", asked);
        failed++;
    }
}

static void translated(void)
{
    static char line[4000];
    FILE *f = fopen(TRANSLATED, "r");
    int n = 0;

    while (f && fgets(line, sizeof(line), f)) {
        char *text = strstr(line, "] -> 0 ["), *end = strrchr(line, ']');
        if (strncmp(line, "text ", 5) != 0 || text == NULL)
            continue;
        *end = 0;
        same(text + 8, strlen(text + 8), 0, strlen(text + 8));
        n++;
    }
    if (f)
        fclose(f);
    if (n < 10)
        fail("no translated texts in", TRANSLATED);
}

static void gives(const char *text, const char *expected)
{
    long actual;

    read_all(text, strlen(text), &actual, sizeof(out));
    (void)actual;
    struct bts_phonemes p;
    bts_phonemes_start(&p, text, strlen(text));
    bts_phonemes_next(&p, out, sizeof(out));
    if (strcmp(out, expected) != 0) {
        printf("[%s] gives %s, expected %s FAILED\n", text, out, expected);
        failed++;
    }
}

static int on_audio(short *wav, int n, espeak_EVENT *events)
{
    (void)events;
    if (wav != NULL)
        samples += n;
    return 0;
}

/* "voice: rate R lasts N ms": the original with the words of en-medium.txt. */
static void durations(void)
{
    static const char text[] =
        "DHIY OH4LD /HAA4RBOHR WAHZ KWAY4EHT IHN DHAX MOH4RNIHNX, AEND  TUW4  "
        "FAY4V  SMAO4L BOW4TS WEY3TIXD FOHR DHAX TAY4D. ";
    static char line[4000];
    FILE *f = fopen(ANSWERS, "r");
    int rate, n = 0;
    long ms, ours, actual;

    speaking = 1;
    while (f && fgets(line, sizeof(line), f)) {
        struct bts_request r = { .rate = 150, .pitch = 110, .volume = 64,
                                 .sampfreq = 22200, .nm_masks = 4 };
        struct bts_voice v;
        if (sscanf(line, "voice: rate %d lasts %ld ms", &rate, &ms) != 2)
            continue;
        r.rate = rate;
        bts_convert_request(&r, &v);
        bts_apply_voice(&v);
        samples = 0;
        read_all(text, sizeof(text) - 1, &actual, sizeof(out));
        ours = samples * 1000L / 22050;
        printf("phonemes at rate %d: %ld ms, original %ld (%+ld%%)\n", rate,
               ours, ms, (ours - ms) * 100 / ms);
        if (ours > ms * 109 / 100 || ours < ms * 91 / 100)
            fail("duration", line);
        n++;
    }
    if (f)
        fclose(f);
    if (n != 10)
        fail("no durations in", ANSWERS);
    speaking = 0;
}

static void random_text(void)
{
    static const char *const parts[] = { "AH4", "S", "T", "R", "IY", "/H", "NX",
        " ", " ", ".", ",", "-", "?", "#", "(", ")", "ER3", "OHR", "CH", "QX",
        "Q", "LX9", "UN", "AAR", "X", "4" };
    static char text[6000];
    long actual;
    int i, n;

    for (i = 0; i < 20000; i++) {
        int length = pick(300);
        for (n = 0; n < length; n++)
            text[n] = pick(256);
        read_all(text, n, &actual, 600 + pick(1400));
    }
    speaking = 1;
    for (i = 0; i < 300; i++) {
        int count = pick(120), wrong = pick(3) == 0;
        for (n = 0; count > 0; count--) {
            const char *s = parts[pick(wrong ? 26 : 24)];
            strcpy(text + n, s);
            n += strlen(s);
        }
        read_all(text, n, &actual, 600 + pick(1400));
    }
    /* one word of 6000 characters, and one clause */
    for (n = 0; n < 5997; n++)
        text[n] = "SAH4"[n % 4];
    if (read_all(text, 5996, &actual, sizeof(out)) != 0)
        fail("long word", "");
    for (n = 0; n < 5997; n++)
        text[n] = "AH4 "[n % 4];
    samples = 0;
    if (read_all(text, 5996, &actual, sizeof(out)) != 0 || samples < 22050 * 60)
        fail("long clause", "");
    speaking = 0;
}

int main(void)
{
    if (espeak_Initialize(AUDIO_OUTPUT_SYNCHRONOUS, 0, DATA_DIR,
                          espeakINITIALIZE_DONT_EXIT) <= 0 ||
        !bts_load_voice(BTS_VOICE_MALE)) {
        printf("cannot load the voice\n");
        return 1;
    }
    espeak_SetSynthCallback(on_audio);
    replay();
    translated();
    gives("DHIHS IHZ AHMIY3GAH SPIY4KIHNX.",
          "[[D|I|s| I|z| @|m|'i:|g|@| s|p|'i:|k|I|N|]].");
    gives("KAA4R, KEH4RIY - KAE1T?", "[[k|'A@|]], [[k|'E|r|i| _:| k|,a|t|]]?");
    gives("AH BAH9T", "[[@| b|''V|t|]].");
    gives("WAHZ", "[[w|V|z|]].");
    gives("CHAA4RCH TSHIH4P", "[[tS|'A@|tS| t|S|'I|p|]].");
    gives("...", "");
    durations();
    long_word();
    random_text();
    espeak_Terminate();
    printf("narrator phonemes: %d questions, digest %08lx, %s\n", asked, digest,
           failed ? "FAILED" : "passed");
    return failed != 0;
}
