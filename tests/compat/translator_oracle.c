/*
 * translator_oracle - asks a translator.library how it behaves
 *
 * Copyright (C) 2026 BackToSay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 *
 * Usage: translator_oracle [FILE]
 *   without FILE: opens translator.library as every program does;
 *   with FILE: loads that library itself, for vamos (see start_module.h), and
 *   calls its Open and Close as exec would: ours needs them.
 * Lines starting with "text" show the phonemes, where our library may differ
 * from the original. Lines starting with "bug" show writing outside the
 * buffer, which our library must never do. The other lines are rules: they
 * must be the same.
 */
#include <stdio.h>
#include <string.h>

#include <clib/translator_protos.h>
#include <exec/execbase.h>
#include <exec/libraries.h>
#include <inline/translator.h>
#include <proto/exec.h>

#include "start_module.h"

#define ROOM 900
#define MARK 0x7e
#define FRONT 64
#define SPACE 20

/* With a value, or libnix opens the library by itself before main. */
struct Library *TranslatorBase = NULL;
/* When not even one word fits, the originals look backwards for a space, go
 * past the start of the buffer and write there. A space shortly before the
 * buffer keeps that inside our own memory, where we can see it. */
static char area[FRONT + ROOM + 100];
static char *const out = area + FRONT;
#define OUT_SIZE (ROOM + 100)

/* The vectors of the library: Open at -6, Close at -12. */
static struct Library *vector(struct Library *base, int lvo)
{
    register struct Library *a6 __asm("a6") = base;
    register APTR a0 __asm("a0") = (APTR)((char *)base + lvo);
    register struct Library *d0 __asm("d0") = NULL;

    __asm volatile("jsr (%1)" : "+r"(d0), "+a"(a0) : "a"(a6)
                   : "d1", "a1", "cc", "memory");
    return d0;
}

static LONG translate(const char *in, LONG length, LONG room)
{
    memset(area, MARK, sizeof(area));
    out[-SPACE] = ' ';
    return Translate((STRPTR)in, length, (STRPTR)out, room);
}

/* Bytes written, up to the last one that is not the mark. */
static int touched(void)
{
    int n = OUT_SIZE;

    while (n > 0 && out[n - 1] == MARK)
        n--;
    return n;
}

static int before(void)
{
    int i;

    for (i = -FRONT; i < 0; i++)
        if (out[i] != (i == -SPACE ? ' ' : MARK))
            return 1;
    return 0;
}

static int terminated(void)
{
    return memchr(out, 0, OUT_SIZE) != NULL;
}

static void show(const char *s)
{
    for (; *s; s++)
        if ((unsigned char)*s < 32 || (unsigned char)*s > 126)
            printf("\\x%02x", (unsigned char)*s);
        else
            putchar(*s);
}

static void text_length(const char *in, LONG length)
{
    LONG code = translate(in, length, ROOM);

    out[OUT_SIZE - 1] = 0;
    printf("text [");
    show(in);
    printf("] -> %ld [", (long)code);
    show(out);
    printf("]\n");
}

static void text(const char *in)
{
    text_length(in, strlen(in));
}

static void rule(const char *what, const char *in, LONG length, LONG room)
{
    LONG code;
    int n;

    printf("%s: ", what);
    fflush(stdout);
    code = translate(in, length, room);
    n = touched();
    printf("code %ld, ends with 0 %s, past the buffer %s, empty %s\n",
           (long)code, terminated() ? "yes" : "no",
           n > room ? "yes" : "no", n == 0 || out[0] == 0 ? "yes" : "no");
}

int main(int argc, char **argv)
{
    static const char words[] = "one two three four";
    static char big[1200], page[3000];
    LONG room, last = 1;
    unsigned i;

    setvbuf(stdout, NULL, _IOLBF, 0); /* keep the answers if it crashes */
    if (argc > 1 && !start_module(argv[1])) {
        fprintf(stderr, "translator_oracle: cannot load %s\n", argv[1]);
        return 20;
    }
    if (argc > 1) {
        TranslatorBase = (struct Library *)
            FindName(&SysBase->LibList, (STRPTR)"translator.library");
        if (TranslatorBase)
            TranslatorBase = vector(TranslatorBase, -6);
    } else
        TranslatorBase = OpenLibrary((STRPTR)"translator.library", 0);
    if (!TranslatorBase) {
        fputs("translator_oracle: no translator.library\n", stderr);
        return 20;
    }
    printf("version %d\n", TranslatorBase->lib_Version);

    rule("plain", words, strlen(words), ROOM);
    rule("empty text", "", 0, ROOM);
    rule("only spaces", "   ", 3, ROOM);
    rule("only a full stop", ".", 1, ROOM);
    rule("length shorter than the text", words, 7, ROOM);
    rule("length past the end of the text", "one\0two", 7, ROOM);

    /* Where it stops, for every size of the buffer. */
    for (room = 0; room < 60; room++) {
        LONG code = translate(words, strlen(words), room);
        if (code != last)
            printf("text stops: room %ld code %ld\n", (long)room, (long)code);
        if (touched() > room || before())
            printf("bug: room %ld, wrote before the buffer %s, past it %s\n",
                   (long)room, before() ? "yes" : "no",
                   touched() > room ? "yes" : "no");
        last = code;
    }
    /* Going on from where it stopped, as its documentation says. */
    {
        LONG done = 0, code;
        int calls = 0;
        do {
            code = translate(words + done, strlen(words) - done, 14);
            calls++;
            printf("text continue at %ld: code %ld [%s]\n", (long)done,
                   (long)code, terminated() ? out : "?");
            if (code < 0)
                done += -code;
        } while (code < 0 && calls < 10);
    }

    printf("text cut at 5: ");
    text_length(words, 5);
    printf("text with a 0 after 3: ");
    text_length("one\0two", 7);
    text("Hello, how are you?");
    text("hello HELLO Hello");
    text("This is Amiga speaking.");
    text("The old harbour was quiet in the morning!");
    text("0 7 10 25 140 1987 3.5 -2");
    text("Dr. Smith paid $3.50 at 10:30.");
    text("a-b a_b a/b a+b a=b a%b a&b a@b a#b a*b");
    text("(one) [two] {three} <four> \"five\" 'six'");
    text("one; two: three, four. five? six! seven");
    text("don't it's I'm");
    text("line\nbreak\ttab");
    text("caf\xe9 na\xefve \xfc\xdf");
    text("xyzzy qwrt bcdf");
    text("DH EH4 /HEH4LOW.");

    for (i = 0; i < sizeof(big) - 1; i++)
        big[i] = "word "[i % 5];
    big[sizeof(big) - 1] = 0;
    {
        LONG code = Translate((STRPTR)big, sizeof(big) - 1, (STRPTR)page,
                              sizeof(page));
        printf("1199 bytes of text: code %ld\n", (long)code);
    }
    memset(big, 'a', sizeof(big) - 1);
    {
        LONG code = Translate((STRPTR)big, sizeof(big) - 1, (STRPTR)page,
                              sizeof(page));
        printf("one word of 1199 letters: code %s\n",
               code == 0 ? "0" : code < 0 ? "negative" : "positive");
    }
    if (argc <= 1)
        CloseLibrary(TranslatorBase);
    else
        vector(TranslatorBase, -12);
    printf("end\n");
    return 0;
}
