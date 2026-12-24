/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* test_accents DEVICE TRANSLATOR - Devitt's functions of translator.library
 * and the text it keeps for unit 0 (TRN-016 to TRN-021), the detection of
 * the language (TRN-022, U1-010) and the character sets of unit 1 (U1-009).
 * Only in vamos, with the AHI of fake_ahi.h, every language installed and
 * ENV:BackToSay/BackToSay.prefs free to write. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <devices/narrator.h>
#include <devices/narrator_bts.h>

#include "../compat/direct_device.h"
#include "../../src/backtosay/common/backtosay.h"

#define ROOM (40 * 22050L)

static int failed;

#define CHECK(what, ok) \
    do { \
        if (!(ok)) { \
            printf("%s FAILED\n", what); \
            failed = 1; \
        } \
    } while (0)

/* The vectors of a library base: Open -6, Close -12. */
static struct Library *vector(struct Library *base, int lvo)
{
    register struct Library *a6 __asm("a6") = base;
    register APTR a0 __asm("a0") = (APTR)((char *)base + lvo);
    register struct Library *d0 __asm("d0") = NULL;

    __asm volatile("jsr (%1)" : "+r"(d0), "+a"(a0) : "a"(a6)
                   : "d1", "a1", "cc", "memory");
    return d0;
}

static LONG translate_as(struct Library *base, const char *in, char *out,
                         LONG room, const char *accent)
{
    register struct Library *a6 __asm("a6") = base;
    register const char *a0 __asm("a0") = in;
    register LONG d0 __asm("d0") = (LONG)strlen(in);
    register char *a1 __asm("a1") = out;
    register LONG d1 __asm("d1") = room;
    register const char *a2 __asm("a2") = accent;

    if (accent == NULL)
        __asm volatile("jsr -30(%%a6)" : "+r"(d0), "+a"(a0), "+a"(a1),
                       "+r"(d1) : "a"(a6) : "cc", "memory");
    else
        __asm volatile("jsr -36(%%a6)" : "+r"(d0), "+a"(a0), "+a"(a1),
                       "+r"(d1), "+a"(a2) : "a"(a6) : "cc", "memory");
    return d0;
}

static LONG translate(struct Library *base, const char *in, char *out)
{
    return translate_as(base, in, out, 900, NULL);
}

static LONG accent_call(struct Library *base, int lvo, const char *name)
{
    register struct Library *a6 __asm("a6") = base;
    register const char *a0 __asm("a0") = name;
    register LONG d0 __asm("d0") = 0;
    register APTR a1 __asm("a1") = (APTR)((char *)base + lvo);

    __asm volatile("jsr (%1)" : "+r"(d0), "+a"(a1), "+a"(a0) : "a"(a6)
                   : "d1", "cc", "memory");
    return d0;
}

static struct narrator_rb opened0;
static struct bts_narrator_rb opened1;

/* The sound of one write: phonemes at unit 0, or text at unit 1. */
static long speak(struct narrator_rb *io, char *data)
{
    static UBYTE masks[4] = { 3, 5, 10, 12 };

    io->message.io_Command = CMD_WRITE;
    io->message.io_Data = data;
    io->message.io_Length = strlen(data);
    io->ch_masks = masks;
    io->nm_masks = sizeof(masks);
    io->mode = ROBOTICF0; /* natural intonation has some chance in it */
    ahi_samples = 0;
    dev_send((struct IORequest *)io);
    settle();
    while (io->message.io_Message.mn_Node.ln_Type != NT_REPLYMSG &&
           fake_pass(22050))
        settle();
    dev_take((struct IORequest *)io);
    CHECK("write answered with 0", io->message.io_Error == 0);
    return ahi_samples;
}

int main(int argc, char **argv)
{
    static char english[900], italian[900], out[900], copy[900];
    static char sample[] = "Ciao, sono BackToSay: perch\350 non parliamo?";
    struct MsgPort *port = CreateMsgPort();
    struct Library *list, *one, *two;
    WORD *heard_text;
    long n_text, n;

    ahi_heard = malloc(ROOM * sizeof(WORD));
    heard_text = malloc(ROOM * sizeof(WORD));
    ahi_room = ROOM;
    if (argc < 3 || port == NULL || ahi_heard == NULL || heard_text == NULL ||
        !load(argv[1]) || !start_module(argv[2])) {
        printf("cannot load the device or the translator\n");
        return 20;
    }
    list = (struct Library *)FindName(&SysBase->LibList,
                                      (STRPTR)"translator.library");
    one = list ? vector(list, -6) : NULL;
    two = list ? vector(list, -6) : NULL;
    if (one == NULL || two == NULL) {
        printf("cannot open the translator\n");
        return 20;
    }
    CHECK("a base for each opening", one != two && one != list);
    CHECK("counted once each", list->lib_OpenCnt == 2);

    /* TRN-021 */
    CHECK("SetAccent italiano", accent_call(one, -48, "italiano") == 1);
    CHECK("SetAccent klingon", accent_call(one, -48, "klingon") == 0);
    CHECK("LoadAccent a path",
          accent_call(two, -42, "LOCALE:Accents/Deutsch.accent") == 1);
    CHECK("LoadAccent maori", accent_call(two, -42, "maori") == 0);

    /* TRN-016, TRN-020; English chosen, so that no detection is made */
    CHECK("SetAccent english", accent_call(two, -48, "english") == 1);
    CHECK("English", translate(two, sample, english) == 0 && english[0]);
    CHECK("Italian", translate(one, sample, italian) == 0 && italian[0]);
    CHECK("each opening its accent", strcmp(english, italian) != 0);
    CHECK("TranslateAs", translate_as(two, sample, out, 900, "italiano") ==
                             0 && strcmp(out, italian) == 0);
    translate(two, sample, out);
    CHECK("TranslateAs for one call", strcmp(out, english) == 0);
    translate_as(two, sample, out, 900, "maori");
    CHECK("TranslateAs maori: the accent of the opening",
          strcmp(out, english) == 0);

    /* TRN-018: in-text commands, 43.1 form */
    translate(two, "\\italiano {ciao}", out);
    translate(two, "ciao", copy);
    CHECK("no 7F, no command", strstr(out, copy) != NULL);
    translate(two, "\177{\177\\italiano perch\350\177}", out);
    translate_as(two, "perch\350", copy, 900, "italiano");
    CHECK("scope", strcmp(out, copy) == 0);
    translate(two, sample, out);
    CHECK("the scope has ended", strcmp(out, english) == 0);
    translate(two, "\177\\italiano", out);
    translate(two, sample, out);
    CHECK("a change for good", strcmp(out, italian) == 0);
    accent_call(two, -48, "english");
    translate(two, sample, out);
    CHECK("SetAccent english", strcmp(out, english) == 0);

    /* TRN-019: unit 0 says the text kept, in its language */
    opened0.message.io_Message.mn_ReplyPort = port;
    opened0.message.io_Message.mn_Length = sizeof(opened0);
    opened1.nr.message.io_Message.mn_ReplyPort = port;
    opened1.nr.message.io_Message.mn_Length = sizeof(opened1);
    opened1.nr.flags = NDF_BTSIORB;
    if (dev_open((struct IORequest *)&opened0, 0) != 0 ||
        dev_open((struct IORequest *)&opened1, BTS_NARRATOR_TEXT_UNIT) != 0) {
        printf("cannot open the units\n");
        return 20;
    }
    strcpy(opened1.language, "it");
    n_text = speak(&opened1.nr, sample);
    memcpy(heard_text, ahi_heard, n_text * sizeof(WORD));

    n = speak(&opened0, italian);
    printf("text %ld samples, its phonemes %ld\n", n_text, n);
    CHECK("the phonemes of Translate(): the text in Italian",
          n == n_text && memcmp(heard_text, ahi_heard, n * sizeof(WORD)) == 0);
    strcpy(copy, italian);
    strcat(copy, " ");
    n = speak(&opened0, copy);
    CHECK("changed phonemes: phonemes", n > 0 && (n != n_text ||
          memcmp(heard_text, ahi_heard, n * sizeof(WORD)) != 0));
    n = speak(&opened0, english);
    CHECK("English is not kept", n > 0);

    /* NAR-089: effects chosen in the text and in the phonemes */
    {
        static char plain[] = "/HEH4LOW.", alien[] = "\177\\alien /HEH4LOW.";
        static char text[] = "hello", alien_text[] = "\177\\alien hello";

        translate(two, alien_text, out);
        CHECK("Translate() keeps the effect in the phonemes",
              strncmp(out, "\177\\alien ", 8) == 0);
        n_text = speak(&opened0, plain);
        memcpy(heard_text, ahi_heard, n_text * sizeof(WORD));
        n = speak(&opened0, alien);
        CHECK("unit 0: the effect of the phonemes",
              n > 0 && (n != n_text ||
                        memcmp(heard_text, ahi_heard, n * sizeof(WORD))));
        n = speak(&opened0, out);
        CHECK("unit 0: the phonemes of Translate() with the effect",
              n > 0 && (n != n_text ||
                        memcmp(heard_text, ahi_heard, n * sizeof(WORD))));
        strcpy(opened1.language, "en");
        n_text = speak(&opened1.nr, text);
        memcpy(heard_text, ahi_heard, n_text * sizeof(WORD));
        n = speak(&opened1.nr, alien_text);
        CHECK("unit 1: the effect of the text",
              n > 0 && (n != n_text ||
                        memcmp(heard_text, ahi_heard, n * sizeof(WORD))));
        n = speak(&opened1.nr, "\177\\default hello");
        CHECK("unit 1: default is the request's own",
              n == n_text && !memcmp(heard_text, ahi_heard,
                                     n * sizeof(WORD)));
    }

    /* NAR-091: the sex chosen in the text and in the phonemes */
    {
        static char plain[] = "/HEH4LOW.", female[] = "\177\\female /HEH4LOW.";
        static char male[] = "\177\\male /HEH4LOW.";
        static char text[] = "hello", female_text[] = "\177\\female hello";

        translate(two, "\177\\default", copy); /* the alien of before */
        translate(two, female_text, out);
        CHECK("Translate() keeps the sex in the phonemes",
              strncmp(out, "\177\\female ", 9) == 0);
        translate(two, "\177\\default", copy); /* for the next tests */
        n_text = speak(&opened0, plain);
        memcpy(heard_text, ahi_heard, n_text * sizeof(WORD));
        n = speak(&opened0, female);
        CHECK("unit 0: the sex of the phonemes",
              n > 0 && (n != n_text ||
                        memcmp(heard_text, ahi_heard, n * sizeof(WORD))));
        n = speak(&opened0, out);
        CHECK("unit 0: the phonemes of Translate() with the sex",
              n > 0 && (n != n_text ||
                        memcmp(heard_text, ahi_heard, n * sizeof(WORD))));
        n = speak(&opened0, male);
        CHECK("unit 0: male is the voice of the preferences here",
              n == n_text && !memcmp(heard_text, ahi_heard,
                                     n * sizeof(WORD)));
        strcpy(opened1.language, "en");
        n_text = speak(&opened1.nr, text);
        memcpy(heard_text, ahi_heard, n_text * sizeof(WORD));
        n = speak(&opened1.nr, female_text);
        CHECK("unit 1: the sex of the text",
              n > 0 && (n != n_text ||
                        memcmp(heard_text, ahi_heard, n * sizeof(WORD))));
        n = speak(&opened1.nr, "\177\\female\177\\default hello");
        CHECK("unit 1: default brings back the sex",
              n == n_text && !memcmp(heard_text, ahi_heard,
                                     n * sizeof(WORD)));
    }

    /* TRN-022: the detection, where nothing chose the language */
    {
        static char clear[] = "Ciao, sono il nuovo narratore e oggi parlo "
                              "anche italiano, perch\350 no?";
        static char utf8[] = "Ciao, sono il nuovo narratore e oggi parlo "
                             "anche italiano, perch\303\250 no?";
        struct Library *three = vector(list, -6);
        struct Library *engine = (struct Library *)FindName(
            &SysBase->LibList, (STRPTR)BTS_LIBRARY);
        BPTR fh;

        translate(three, clear, out);
        translate_as(three, clear, copy, 900, "italiano");
        CHECK("detected Italian", strcmp(out, copy) == 0);
        /* TRN-023: no letters, the language of the last text */
        translate(three, "123, 45.\n", out);
        translate_as(three, "123, 45.\n", copy, 900, "italiano");
        CHECK("no letters: the last language", strcmp(out, copy) == 0);
        translate_as(three, "123, 45.\n", copy, 900, "english");
        CHECK("no letters: Italian, not English", strcmp(out, copy) != 0);
        translate(three, "ciao", out);
        translate_as(three, "ciao", copy, 900, "english");
        CHECK("too short: the preferences", strcmp(out, copy) == 0);
        translate(three, "12.", out);
        translate_as(three, "12.", copy, 900, "english");
        CHECK("no letters: the last language again", strcmp(out, copy) == 0);

        /* U1-010 and U1-009 */
        strcpy(opened1.language, "it");
        n_text = speak(&opened1.nr, clear);
        memcpy(heard_text, ahi_heard, n_text * sizeof(WORD));
        opened1.language[0] = 0;
        n = speak(&opened1.nr, clear);
        CHECK("unit 1 with no language: detected",
              n == n_text && !memcmp(heard_text, ahi_heard,
                                     n * sizeof(WORD)));
        opened1.charset = BTS_CHARSET_UTF_8;
        n = speak(&opened1.nr, utf8);
        CHECK("unit 1 in UTF-8",
              n == n_text && !memcmp(heard_text, ahi_heard,
                                     n * sizeof(WORD)));
        opened1.charset = BTS_CHARSET_ISO_8859_1;
        n = speak(&opened1.nr, clear);
        CHECK("unit 1 in ISO-8859-1",
              n == n_text && !memcmp(heard_text, ahi_heard,
                                     n * sizeof(WORD)));
        opened1.charset = BTS_CHARSET_OF_LANGUAGE;

        /* TRN-023 as on the Vampire: an Italian voice in the preferences,
         * an English text, then a line feed or a number alone */
        fh = Open((STRPTR)"ENV:BackToSay/BackToSay.prefs", MODE_NEWFILE);
        if (fh != 0) {
            Write(fh, (APTR)"VOICE=it-male\n", 14);
            Close(fh);
        }
        if (engine != NULL)
            bts_call(engine, BTS_LVO_RELOAD, NULL);
        translate(three, "The ships of the harbour waited for the tide, and "
                         "the people of the town were on the shore.", out);
        translate(three, "12.", out);
        translate_as(three, "12.", copy, 900, "italiano");
        CHECK("Italian preferences: not Italian", strcmp(out, copy) != 0);
        translate_as(three, "12.", copy, 900, "english");
        CHECK("Italian preferences, no letters: the last language",
              strcmp(out, copy) == 0);

        /* the switch off */
        fh = Open((STRPTR)"ENV:BackToSay/BackToSay.prefs", MODE_NEWFILE);
        if (fh != 0) {
            Write(fh, (APTR)"DETECT=OFF\n", 11);
            Close(fh);
        }
        if (engine != NULL)
            bts_call(engine, BTS_LVO_RELOAD, NULL);
        translate(three, clear, out);
        translate_as(three, clear, copy, 900, "english");
        CHECK("switch off: the preferences", strcmp(out, copy) == 0);
        vector(three, -12);
    }

    dev_close((struct IORequest *)&opened0);
    dev_close((struct IORequest *)&opened1.nr);
    vector(one, -12);
    vector(two, -12);
    CHECK("closed", list->lib_OpenCnt == 0);
    if (!end_worker())
        CHECK("the worker ends", 0);
    printf("test_accents: %s\n", failed ? "FAILED" : "passed");
    return failed ? 20 : 0;
}
