/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Translate(): return values, buffers of every size, and the way back from
 * narrator phonemes to the phonemes of espeak-ng. With a file of words as
 * argument, it measures the way back on them. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <espeak-ng/espeak_ng.h>
#include <espeak-ng/speak_lib.h>

#include "check.h"
#include "espeak_phonemes.h"
#include "narrator_phonemes.h"
#include "translate_text.h"
#include "voice_params.h"

/* Translate() as translator.library 37 does it, on one English text: 0, or
 * minus the position of the first word that did not fit in out. The worker
 * calls bts_translate_more() itself, by runs (speak.c). */
static long bts_translate(const char *text, long length, char *out,
                          long room)
{
    struct bts_writer w;
    long i, stop;

    if (room <= 0)
        return 0;
    for (i = 0; i < length && text[i]; i++)
        ;
    bts_writer_start(&w, out, room);
    stop = bts_translate_more(&w, text, i);
    bts_writer_end(&w);
    return stop < 0 ? 0 : -stop;
}

#define RECORDED TESTS_DIR "/compat/expected/translator-37.1.txt"

static int failed, unknown;

static void fail(const char *what, const char *text)
{
    printf("%s [%s] FAILED\n", what, text);
    if (++failed > 20)
        exit(1);
}

/* In a buffer of exactly that size: the sanitizer sees any byte outside. */
static char *translate(const char *text, long length, long room, long *code)
{
    static char copy[20000];
    char *in = malloc(length ? length : 1), *out = malloc(room ? room : 1);
    struct bts_phonemes p;
    static char speech[2000];
    int r;

    memcpy(in, text, length);
    *code = bts_translate(in, length, out, room);
    free(in);
    copy[0] = 0;
    if (room > 0) {
        if (memchr(out, 0, room) == NULL)
            fail("no final 0", text);
        else
            strcpy(copy, out);
    }
    free(out);
    digest_text(copy);
    digest_number(*code);
    bts_phonemes_start(&p, copy, strlen(copy));
    while ((r = bts_phonemes_next(&p, speech, sizeof(speech))) == 1)
        ;
    if (r < 0)
        fail("the narrator refuses", copy);
    return copy;
}

static void gives(const char *text, const char *expected)
{
    long code;
    char *out = translate(text, strlen(text), 20000, &code);

    if (code != 0 || strcmp(out, expected) != 0) {
        printf("[%s] gives %ld [%s], expected [%s] FAILED\n", text, code, out,
               expected);
        failed++;
    }
}

/* Goes on from where it stopped, as programs do. */
static void in_steps(const char *text, long room)
{
    long length = strlen(text), at = 0, code, whole;
    static char all[20000], joined[20000];
    int calls = 0;

    strcpy(all, translate(text, length, sizeof(all), &whole));
    joined[0] = 0;
    do {
        strcat(joined, translate(text + at, length - at, room, &code));
        if (code > 0 || -code > length - at ||
            (code < 0 && text[at - code - 1] != ' '))
            fail("strange code for", text);
        at -= code;
    } while (code < 0 && ++calls < 1000);
    /* Numbers apart, a word does not change when the text is cut. */
    if (whole == 0 && strlen(joined) < strlen(all) * 9 / 10)
        fail("words lost in steps", text);
}

static void codes(void)
{
    static const char words[] = "one two three four";
    long code, room, last = 1;
    char stops[100] = "";
    static char big[1200];

    if (strcmp(translate("", 0, 900, &code), "") || code)
        fail("empty", "empty text");
    if (strcmp(translate("   ", 3, 900, &code), " ") || code)
        fail("one space", "only spaces");
    if (strcmp(translate(".", 1, 900, &code), " ") || code)
        fail("one space", "only a full stop");
    if (strcmp(translate(".", 1, 1, &code), "") || code)
        fail("no room for the space", "only a full stop");
    if (strcmp(translate("one\0two", 7, 900, &code), "WAA2N ") || code)
        fail("0 byte", words);
    translate(words, 7, 900, &code);
    if (code != 0) fail("code", "shorter length");
    for (room = 0; room < 60; room++) {
        char *out = translate(words, strlen(words), room, &code);
        if (code != last)
            sprintf(stops + strlen(stops), "%ld ", code);
        if (code == 0 && room < 20 && out[0] != 0)
            fail("0 but not all", out);
        last = code;
    }
    for (room = 0; room < 1199; room++)
        big[room] = words[room % 4 == 3 ? 3 : room % 3];
    translate(big, 1199, sizeof(big) * 4, &code);
    if (code != 0) fail("code", "1199 bytes of text");
    memset(big, 'a', 1199);
    translate(big, 1199, sizeof(big) * 4, &code);
    if (code != 0) fail("code", "one word of 1199 letters");
    /* the same positions as the original */
    if (strcmp(stops, "0 -4 -8 -14 0 ") != 0)
        fail("stops", stops);
}

static void recorded(void)
{
    static char line[4000];
    FILE *f = fopen(RECORDED, "r");
    long code;
    int n = 0;

    while (f && fgets(line, sizeof(line), f)) {
        char *end = strstr(line, "] -> 0 ["), *original;
        if (strncmp(line, "text [", 6) != 0 || end == NULL ||
            strchr(line, '\\') != NULL)
            continue;
        *end = 0;
        original = end + 8;
        original[strcspn(original, "\n") - 1] = 0;
        printf("[%s]\n   37.1 %s\n   ours %s\n", line + 6, original,
               translate(line + 6, strlen(line + 6), 20000, &code));
        if (code != 0)
            fail("code", line + 6);
        n++;
    }
    if (f)
        fclose(f);
    if (n < 10)
        fail("no texts in", RECORDED);
}

/* Writes phonemes in one form, so that those that sound the same match. */
static void simple(const char *from, char *to)
{
    static const char *const same[][2] = {
        { "A:", "A@" }, { "o@", "O@" }, { "i@", "i@3" }, { "a#", "@" },
        { "a#2", "@" }, { "@2", "@" }, { "@5", "@" }, { "0#", "@" },
        { "E#", "@" }, { "I2", "I" }, { "I#", "I" }, { "I2#", "I" },
        { "aa", "a" }, { "a2", "a" }, { "02", "0" }, { "O2", "0" },
        { "E2", "E" }, { "e#", "E" }, { "i", "i:" }, { "3", "3:" },
        { "u", "u:" }, { "aI3", "aI@" }, { "oU#", "oU" }, { "r-", "r" },
        { "z#", "z" }, { "z/2", "z" }, { "t2", "t" }, { "d#", "d" },
        { "w#", "w" }, { "IR", "3:" }, { "VR", "3:" }, { "t#", "t" } };
    to[0] = 0;
    while (*from) {
        size_t n = strcspn(from, " |\x1f"), i;
        char name[20];
        if (n > 0 && n < sizeof(name) && *from != '_' && *from != ';') {
            const char *p;
            memcpy(name, from, n);
            name[n] = 0;
            for (p = name; *p && strchr("\',%=", *p); p++) {
                char mark[2] = { *p, 0 };
                if (*p == '\'' || *p == ',')
                    strcat(to, mark);
            }
            for (i = 0; i < sizeof(same) / sizeof(same[0]); i++)
                if (strcmp(p, same[i][0]) == 0)
                    break;
            strcat(to, i < sizeof(same) / sizeof(same[0]) ? same[i][1] : p);
            strcat(to, "|");
        }
        from += n;
        if (*from)
            from++;
    }
}

/* 1 if the word comes back as espeak-ng itself would say it. */
static int way_back(const char *word, int show)
{
    static char direct[2000], back[4000], a[4000], b[4000], phonemes[2000];
    struct bts_phonemes p;
    struct bts_writer w;
    const void *text = word;
    char *s, *d;
    long code;

    strcpy(phonemes, translate(word, strlen(word), 2000, &code));
    direct[0] = 0;
    while (text != NULL) {
        const char *ph = espeak_TextToPhonemes(&text, espeakCHARS_8BIT,
                                               BTS_SEPARATOR << 8);
        if (ph != NULL && strlen(direct) + strlen(ph) < 1900)
            strcat(strcat(direct, ph), " ");
    }
    bts_writer_start(&w, back, sizeof(back));
    if (bts_write_phonemes(&w, direct) != 0) {
        unknown++;
        if (show)
            printf("unknown phoneme in %s: %s\n", word, direct);
    }
    bts_phonemes_start(&p, phonemes, strlen(phonemes));
    back[0] = 0;
    if (bts_phonemes_next(&p, back, sizeof(back)) != 1)
        return direct[0] == 0;
    for (s = d = back; *s; s++)
        if (*s != '[' && *s != ']' && *s != '.')
            *d++ = *s;
    *d = 0;
    simple(direct, a);
    simple(back, b);
    if (strcmp(a, b) != 0 && show)
        printf("%-16s %-28s %-28s %s\n", word, phonemes, a, b);
    return strcmp(a, b) == 0;
}

static void random_text(void)
{
    static char text[2000];
    long code;
    int i, n;

    for (i = 0; i < 3000; i++) {
        int length = pick(i % 10 ? 60 : 1500), kind = pick(3);
        for (n = 0; n < length; n++)
            text[n] = kind == 0 ? pick(256)
                    : kind == 1 ? "abcdeiou  .,?!'-0123[]<>&"[pick(25)]
                    : "the cat sat on 12 mats, "[(n + i) % 24];
        translate(text, length, pick(300), &code);
        if (code > 0 || -code > length)
            fail("strange code", "random text");
    }
}

static const char *const words[] = { "father", "hot", "water", "about", "never",
    "hours", "zero", "science", "button", "little", "measure", "church",
    "judge", "singing", "think", "this", "boy", "house", "poor", "where",
    "here", "car", "yellow", "quiet", "computer", "Amiga", "workbench",
    "library", "hello", "beautiful", "question", "bird", "before", "music" };

int main(int argc, char **argv)
{
    static char before[900];
    int i, ok = 0, all = 0;
    long code;

    if (espeak_Initialize(AUDIO_OUTPUT_SYNCHRONOUS, 0, DATA_DIR,
                          espeakINITIALIZE_DONT_EXIT) <= 0 ||
        !bts_load_voice(BTS_VOICE_MALE)) {
        printf("cannot load the voice\n");
        return 1;
    }
    if (argc > 1) {
        static char word[200];
        FILE *f = fopen(argv[1], "r");
        while (f && fgets(word, sizeof(word), f)) {
            word[strcspn(word, "\n")] = 0;
            ok += way_back(word, all - ok < 60);
            all++;
        }
        printf("%d words of %d come back the same, %d with unknown phonemes\n",
               ok, all, unknown);
        if (f)
            fclose(f);
        return 0;
    }
    codes();
    recorded();
    for (i = 20; i < 200; i += 7) {
        in_steps("The old harbour was quiet in the morning, and small boats "
                 "waited for the tide. Was it late? Nobody knew that.", i);
    }
    for (i = 0; i < (int)(sizeof(words) / sizeof(words[0])); i++)
        if (!way_back(words[i], 1))
            fail("does not come back", words[i]);
    if (unknown)
        fail("unknown phonemes", "");
    gives("This is Amiga speaking.", "DHIHS IHZ AXMIY4GAX SPIY4KIHNX. ");
    gives("(one) Dr. Smith", "WAA4N DAA4KTER SMIH4TH ");
    gives("two, two; two: two. two! two? 3.5",
          "TUW4, TUW4. TUW4. TUW4. TUW4. TUW4? THRIY4 POYNT FAY4V ");
    /* espeak-ng would join them: one narrator word for each word */
    gives("in the one of the", "IHN DHAX WAA4N AAV DHAX ");
    /* control characters are commands for espeak-ng */
    strcpy(before, translate("two  50s two", 12, 900, &code));
    gives("two \00150s two", before);
    /* what the narrator leaves on must not change a text */
    strcpy(before, translate("[[w'0n]]", 8, 900, &code));
    espeak_Synth("[[h@l'oU]]", 11, 0, POS_CHARACTER, 0,
                 espeakCHARS_UTF8 | espeakPHONEMES, NULL, NULL);
    gives("[[w'0n]]", before);
    random_text();
    espeak_Terminate();
    printf("translate: digest %08lx, %s\n", digest,
           failed ? "FAILED" : "passed");
    return failed != 0;
}
