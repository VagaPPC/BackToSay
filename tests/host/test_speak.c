/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* SPEAK: on Linux: the options of its name and text and the pieces it
 * speaks (SPK-002 to SPK-009). */
#include <stdio.h>
#include <string.h>

#include "languages.h"
#include "speak_stream.h"

static int failed;
static char heard[4096];

static void same(const char *what, long got, long expected)
{
    if (got != expected) {
        printf("%s: %ld, expected %ld FAILED\n", what, got, expected);
        failed = 1;
    }
}

/* What a handler would speak for these writes, then Close: "[piece]" for
 * each, with "f" before it if female, "r" if robot, "aN" if phonemes. */
static void take(struct bts_speak_stream *s, int all)
{
    const char *piece;
    long n;

    while (bts_speak_next(s, all, &piece, &n)) {
        char one[BTS_SPEAK_ROOM + 40];

        snprintf(one, sizeof(one), "%s%s%s%s%d[%.*s]",
                 s->options.female ? "f" : "", s->options.robot ? "r" : "",
                 s->options.phonemes ? "a" : "",
                 s->options.language >= 0
                     ? bts_languages[s->options.language].code : "",
                 s->options.rate, (int)n, piece);
        if (strlen(heard) + strlen(one) < sizeof(heard))
            strcat(heard, one);
    }
}

static void spoken(const char *what, const char *name, const char *const *writes,
                   const char *expected)
{
    static struct bts_speak_stream s;
    struct bts_speak_options o;
    int i;

    bts_speak_defaults(&o);
    bts_speak_name(&o, name, (long)strlen(name));
    bts_speak_start(&s, &o);
    heard[0] = 0;
    for (i = 0; writes[i] != NULL; i++) {
        long at = 0, length = (long)strlen(writes[i]);

        while (at < length) {
            at += bts_speak_add(&s, writes[i] + at, length - at);
            take(&s, 0);
        }
        if (length > 0 && writes[i][length - 1] == '\n')
            take(&s, 1); /* as the handler does */
    }
    take(&s, 1);
    if (strcmp(heard, expected) != 0) {
        printf("%s: %s, expected %s FAILED\n", what, heard, expected);
        failed = 1;
    }
}

#define W(...) ((const char *const[]){ __VA_ARGS__, NULL })

int main(void)
{
    struct bts_speak_options o;
    static char big[3000];
    int i;

    bts_speak_defaults(&o);
    bts_speak_name(&o, "SPEAK:opt/f/r/s200/p150", 23);
    same("f", o.female, 1);
    same("r", o.robot, 1);
    same("s", o.rate, 200);
    same("p", o.pitch, 150);
    bts_speak_name(&o, "speak:OPT/M/N/S1000/P10", 23);
    same("m", o.female, 0);
    same("n", o.robot, 0);
    same("s out of range", o.rate, 200);
    same("p out of range", o.pitch, 150);
    bts_speak_name(&o, "SPEAK:opt/s39/p321/s400/p65", 27);
    same("s 400", o.rate, 400);
    same("p 65", o.pitch, 65);
    bts_speak_defaults(&o);
    bts_speak_name(&o, "SPEAK:opt", 9);
    same("opt alone", o.female, 0);
    bts_speak_name(&o, "SPEAK:hello/f", 13);
    same("not opt", o.female, 0);
    bts_speak_name(&o, "SPEAK:optf", 10);
    same("optf", o.female, 0);
    bts_speak_name(&o, "SPEAK:opt/fr/o1/a1/d1", 21);
    same("fr", o.female + o.robot, 2);
    same("o1 a1 d1", o.in_text + o.phonemes + o.lines, 3);
    bts_speak_name(&o, "SPEAK:opt/o0a0d0", 16);
    same("o0 a0 d0", o.in_text + o.phonemes + o.lines, 0);
    bts_speak_name(&o, "SPEAK:opt/litaliano/f", 21);
    same("litaliano", o.language, bts_language_find("it"));
    same("after l", o.female, 1);
    bts_speak_name(&o, "SPEAK:opt/lklingon", 18);
    same("unknown language", o.language, bts_language_find("it"));
    bts_speak_name(&o, "SPEAK:opt/l/m", 13);
    same("l alone", o.language, -1);
    bts_speak_name(&o, "SPEAK:opt/lde", 13);
    same("lde", o.language, bts_language_find("de"));

    spoken("one line", "SPEAK:", W("hello world\n"), "150[hello world]");
    spoken("no line feed", "SPEAK:", W("hello world"), "150[hello world]");
    spoken("in pieces", "SPEAK:", W("hel", "lo world\n"), "150[hello world]");
    spoken("line by line", "SPEAK:", W("one\n", "two\n"), "150[one]150[two]");
    spoken("lines", "SPEAK:", W("one\ntwo\n"), "150[one two]");
    spoken("sentences", "SPEAK:", W("Hi. How are you? Fine! End\n"),
           "150[Hi.]150[How are you?]150[Fine!]150[End]");
    spoken("numbers", "SPEAK:", W("Pi is 3.5 ok.\n"), "150[Pi is 3.5 ok.]");
    spoken("number in pieces", "SPEAK:", W("Pi is 3.", "5 ok.\n"),
           "150[Pi is 3.5 ok.]");
    spoken("carriage returns", "SPEAK:", W("one\rtwo\r\n\n\nthree\n"),
           "150[one two    three]");
    spoken("empty", "SPEAK:", W(""), "");
    spoken("blank", "SPEAK:", W("\n \n"), "");
    spoken("d1", "SPEAK:opt/d1", W("one\ntwo\n"), "150[one]150[two]");
    spoken("d1 crlf", "SPEAK:opt/d1", W("one\r\ntwo"), "150[one]150[two]");
    spoken("o1", "SPEAK:opt/o1", W("opt/f\nhello\n"), "f150[hello]");
    spoken("o0", "SPEAK:opt/o0", W("opt/f\nhello\n"), "150[opt/f hello]");
    spoken("o1 later", "SPEAK:opt/o1", W("hello\nOPT/s200/f\nthere\n"),
           "150[hello]f200[there]");
    spoken("o1 mid line", "SPEAK:opt/o1", W("hello opt/f there\n"),
           "150[hello opt/f there]");
    spoken("o1 pieces", "SPEAK:opt/o1", W("op", "t/f\nhello\n"),
           "f150[hello]");
    spoken("o1 pieces later", "SPEAK:opt/o1", W("hi\nop", "t/", "r\nyo"),
           "150[hi]r150[yo]");
    spoken("o1 words after", "SPEAK:opt/o1", W("opt/f hello\nthere"),
           "f150[there]");
    spoken("o1 option line last", "SPEAK:opt/o1", W("hi\nopt/f"), "150[hi]");
    spoken("o1 short line", "SPEAK:opt/o1", W("op\n"), "150[op]");
    spoken("a1", "SPEAK:opt/o1", W("opt/a1\n/HEH4LOW.\nopt/a0\nhello\n"),
           "a150[/HEH4LOW.]150[hello]");
    spoken("language", "SPEAK:opt/lit", W("ciao\n"), "it150[ciao]");
    spoken("language in text", "SPEAK:opt/o1", W("hi\nopt/lde\nhallo"),
           "150[hi]de150[hallo]");

    /* SPK-005: a sentence longer than the room, cut after a word */
    for (i = 0; i < (int)sizeof(big) - 1; i++)
        big[i] = "words "[i % 6];
    big[sizeof(big) - 1] = 0;
    {
        static struct bts_speak_stream s;
        const char *piece;
        long at = 0, n, total = 0, length = (long)strlen(big);

        bts_speak_defaults(&o);
        bts_speak_start(&s, &o);
        while (at < length) {
            at += bts_speak_add(&s, big + at, length - at);
            while (bts_speak_next(&s, 0, &piece, &n)) {
                same("cut after a word", piece[n - 1], 's');
                total += n + 1;
            }
        }
        while (bts_speak_next(&s, 1, &piece, &n))
            total += n + 1;
        same("nothing lost", total, length + 1);
    }

    /* SPK-005, SPK-007: the room full, with a line feed and the start of
     * "opt/" at its very end: the handler must still get a piece, or its
     * ACTION_WRITE goes round for ever */
    {
        static struct bts_speak_stream s;
        static char text[BTS_SPEAK_ROOM + 40];
        const char *piece;
        long at = 0, n, length, rounds = 0;
        int got = 0;

        for (i = 0; i < BTS_SPEAK_ROOM - 2; i++)
            text[i] = "words "[i % 6];
        memcpy(text + BTS_SPEAK_ROOM - 2, "\nopen and more", 15);
        length = (long)strlen(text);
        bts_speak_defaults(&o);
        bts_speak_name(&o, "SPEAK:opt/o1", 12);
        bts_speak_start(&s, &o);
        while (at < length && rounds++ < 100) {
            at += bts_speak_add(&s, text + at, length - at);
            while (bts_speak_next(&s, 0, &piece, &n))
                got = 1;
        }
        same("full room with opt/ at its end: no endless write", at, length);
        same("full room with opt/ at its end: a piece", got, 1);
    }

    printf("speak: %s\n", failed ? "FAILED" : "passed");
    return failed;
}
