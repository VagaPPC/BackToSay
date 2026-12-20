/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* test_narrator DEVICE - our narrator.device while it speaks. Only in vamos:
 * with the AHI of fake_ahi.h the test decides how much has been heard, and
 * compares it sample by sample. What both devices answer, ours and the
 * original, is asked by tests/compat/narrator_oracle.c. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <devices/narrator.h>
#include <devices/narrator_bts.h>

#include "../compat/direct_device.h"
#include "../../src/backtosay/common/backtosay.h"

#define ONE "DHIHS IHZ DHAX FER4ST SEH4NTEHNS TUW SPIY4K."
#define TWO "AEND TUW4."
#define ROOM (20 * 22050L)

static struct MsgPort *port;
static struct narrator_rb fresh, fresh2, a, b, c;
static struct mouth_rb m;
static WORD *heard, *one, *two;
static long one_length, two_length;
static int failures;

#define CHECK(what, condition) check(what, condition, __LINE__)
static void check(const char *what, int condition, int line)
{
    if (condition)
        return;
    printf("line %d: %s\n", line, what);
    failures++;
}

/* Lets so many samples be heard, fewer if the speech ends. */
static long hear(long samples)
{
    const long before = ahi_samples;

    settle();
    while (ahi_samples - before < samples && ahi_now[0]) {
        fake_pass(samples - (ahi_samples - before));
        settle();
    }
    return ahi_samples - before;
}

static int done(struct narrator_rb *io)
{
    return io->message.io_Message.mn_Node.ln_Type == NT_REPLYMSG;
}

static struct narrator_rb *command(struct narrator_rb *io, int code)
{
    *io = fresh;
    io->message.io_Command = code;
    dev_send((struct IORequest *)io);
    return io;
}

static void say(struct narrator_rb *io, const char *text)
{
    static UBYTE masks[4] = { 3, 5, 10, 12 };
    struct Unit *unit = io == &b ? fresh2.message.io_Unit
                                 : fresh.message.io_Unit;

    *io = fresh;
    io->message.io_Unit = unit;
    io->message.io_Command = CMD_WRITE;
    io->message.io_Data = (APTR)text;
    io->message.io_Length = strlen(text);
    io->ch_masks = masks;
    io->nm_masks = sizeof(masks);
    io->mode = ROBOTICF0; /* a natural voice is never twice the same */
    dev_send((struct IORequest *)io);
}

static int answer(struct narrator_rb *io, int error, long actual)
{
    int right;

    settle();
    if (!done(io)) {
        printf("no answer; ");
        return 0;
    }
    right = io->message.io_Error == error &&
            (long)io->message.io_Actual == actual;
    if (!right)
        printf("error %d actual %ld; ", io->message.io_Error,
               (long)io->message.io_Actual);
    dev_take((struct IORequest *)io);
    return right;
}

#define SPOKEN(text) 0, (long)strlen(text)
#define ABORTED -2, 0L

static int same(const WORD *with, long from, long length)
{
    return memcmp(heard + from, with, length * sizeof(WORD)) == 0;
}

/* The sound of a text that nothing disturbs. */
static WORD *reference(const char *text, long *length)
{
    WORD *copy;

    ahi_samples = 0;
    say(&a, text);
    *length = hear(ROOM);
    CHECK("answer of a whole text", answer(&a, SPOKEN(text)));
    CHECK("too short", *length > 5000);
    CHECK("too long", *length < ROOM);
    copy = malloc(*length * sizeof(WORD));
    memcpy(copy, heard, *length * sizeof(WORD));
    return copy;
}

static void ends_with_the_sound(void)
{
    ahi_samples = 0;
    say(&a, ONE);
    say(&b, TWO);
    CHECK("heard", hear(one_length - 1) == one_length - 1);
    CHECK("answered before its last sample", !done(&a));
    CHECK("heard", hear(1) == 1);
    CHECK("first", answer(&a, SPOKEN(ONE)));
    CHECK("second too early", !done(&b));
    CHECK("heard", hear(ROOM) == two_length);
    CHECK("second", answer(&b, SPOKEN(TWO)));
    CHECK("sound of the first", same(one, 0, one_length));
    CHECK("sound of the second", same(two, one_length, two_length));
    CHECK("AHI still open", ahi_opened == 0);
}

/* NAR-021 */
static void stop_and_start(long when)
{
    ahi_samples = 0;
    say(&a, ONE);
    CHECK("heard", hear(when) == when);
    CHECK("stop", answer(command(&c, CMD_STOP), 0, 0));
    CHECK("not silent", ahi_now[0] == NULL && hear(ROOM) == 0);
    CHECK("answered while stopped", !done(&a));
    say(&b, " ");
    settle();
    CHECK("no sound to make, but stopped", !done(&b));
    CHECK("start", answer(command(&c, CMD_START), 0, 0));
    CHECK("the rest", hear(ROOM) == one_length - when);
    CHECK("write", answer(&a, SPOKEN(ONE)));
    CHECK("write of a space", answer(&b, SPOKEN(" ")));
    CHECK("sound", same(one, 0, one_length));
}

/* NAR-022 */
static void abort_the_first(long when, int stopped)
{
    ahi_samples = 0;
    say(&a, ONE);
    say(&b, TWO);
    hear(when);
    if (stopped)
        CHECK("stop", answer(command(&c, CMD_STOP), 0, 0));
    CHECK("AbortIO", call_io(-36, (struct IORequest *)&a) == 0);
    CHECK("first", answer(&a, ABORTED));
    CHECK("second", !done(&b));
    if (stopped)
        CHECK("start", answer(command(&c, CMD_START), 0, 0));
    CHECK("only the second", hear(ROOM) == two_length);
    CHECK("second", answer(&b, SPOKEN(TWO)));
    CHECK("sound", same(one, 0, when) && same(two, when, two_length));
}

/* NAR-017 */
static void abort_the_second(void)
{
    ahi_samples = 0;
    say(&a, ONE);
    say(&b, TWO);
    hear(1000);
    call_io(-36, (struct IORequest *)&b);
    CHECK("second", answer(&b, ABORTED));
    CHECK("first", hear(ROOM) == one_length - 1000);
    CHECK("first", answer(&a, SPOKEN(ONE)));
    CHECK("sound", same(one, 0, one_length));
    CHECK("late AbortIO", call_io(-36, (struct IORequest *)&a) == 0);
}

/* NAR-023, and NAR-019 for CMD_RESET */
static void flush(int code, int stopped)
{
    say(&a, ONE);
    say(&b, TWO);
    m.voice = fresh;
    m.voice.message.io_Command = CMD_READ;
    dev_send((struct IORequest *)&m);
    hear(1000);
    if (stopped)
        CHECK("stop", answer(command(&c, CMD_STOP), 0, 0));
    command(&c, code);
    CHECK("command", answer(&c, 0, 0));
    CHECK("first", answer(&a, ABORTED));
    CHECK("second", answer(&b, ABORTED));
    CHECK("read", m.voice.message.io_Error == -2 && answer(&m.voice, -2, 0));
    CHECK("not silent", ahi_now[0] == NULL);
    if (stopped && code == CMD_FLUSH)
        CHECK("start", answer(command(&c, CMD_START), 0, 0));
    ahi_samples = 0;
    say(&a, TWO);
    CHECK("next", hear(ROOM) == two_length && same(two, 0, two_length));
    CHECK("next", answer(&a, SPOKEN(TWO)));
}

/* Samples in one cycle of a voice that stays on one tone. */
static int period(const WORD *sound, long length)
{
    const WORD *s = sound + length / 2;
    unsigned long best = ~0UL;
    int lag, found = 0, i;

    for (lag = 70; lag < 300; lag++) {
        unsigned long sum = 0;
        for (i = 0; i < 1000; i++)
            sum += abs(s[i] - s[i + lag]);
        if (sum < best) {
            best = sum;
            found = lag;
        }
    }
    return found;
}

/* NAR-072: sex chooses the voice, with its own pitch. */
static void voices(void)
{
    WORD *woman;
    long length;

    fresh.sex = FEMALE;
    woman = reference(ONE, &length);
    fresh.sex = MALE;
    CHECK("the female voice is not higher",
          period(woman, length) * 5 < period(one, one_length) * 4);
    free(woman);
    ahi_samples = 0;
    say(&a, TWO);
    CHECK("male again", hear(ROOM) == two_length && same(two, 0, two_length));
    CHECK("male again", answer(&a, SPOKEN(TWO)));
}

/* The V37 fields as OpenDevice leaves them with NDF_NEWIORB (NAR-005): the
 * device under test was opened without it. */
static void v37_defaults(void)
{
    fresh.flags = NDF_NEWIORB;
    fresh.F0enthusiasm = DEFF0ENTHUS;
    fresh.F0perturb = DEFF0PERT;
    fresh.F1adj = fresh.F2adj = fresh.F3adj = 0;
    fresh.A1adj = fresh.A2adj = fresh.A3adj = 0;
    fresh.articulate = DEFARTIC;
    fresh.centralize = DEFCENTRAL;
    fresh.centphon = NULL;
    fresh.AVbias = fresh.AFbias = 0;
    fresh.priority = DEFPRIORITY;
}

/* NAR-076 */
static void fields_without_effect(void)
{
    const struct narrator_rb kept = fresh;

    v37_defaults();
    ahi_samples = 0;
    say(&a, TWO);
    CHECK("defaults", hear(ROOM) == two_length && same(two, 0, two_length));
    CHECK("defaults", answer(&a, SPOKEN(TWO)));
    fresh.articulate = 255;
    fresh.centralize = 50;
    fresh.centphon = (char *)"AH";
    fresh.priority = -128;
    ahi_samples = 0;
    say(&a, TWO);
    CHECK("other sound", hear(ROOM) == two_length && same(two, 0, two_length));
    CHECK("fields", answer(&a, SPOKEN(TWO)));
    fresh = kept;
}

/* NAR-079 to NAR-083 and NAR-085: each of these changes the sound, not its length, and
 * leaves nothing behind. The requests are robotic: these fields act there
 * too. A pitch that moves ends the sounds a few cycles earlier or later. */
static void fields_with_effect(void)
{
    const struct narrator_rb kept = fresh;
    long length, shorter;
    int i, near;

    for (i = 0; i < 10; i++) {
        v37_defaults();
        switch (i) {
        case 0: fresh.F0enthusiasm = 128; break;
        case 1: fresh.F0perturb = 64; break;
        case 2: fresh.F1adj = 4; break;
        case 3: fresh.F2adj = -4; break;
        case 4: fresh.F3adj = 4; break;
        case 5: fresh.A1adj = -6; break;
        case 6: fresh.A3adj = 6; break;
        case 7: fresh.AVbias = -6; break;
        case 8: fresh.AFbias = 6; break;
        case 9: fresh.sampfreq = 16000; break;
        }
        ahi_samples = 0;
        say(&a, TWO);
        length = hear(ROOM);
        near = labs(length - two_length) < two_length / 50;
        shorter = length < two_length ? length : two_length;
        if (!near || same(two, 0, shorter))
            printf("field %d: %ld samples of %ld, %s\n", i, length,
                   two_length, same(two, 0, shorter) ? "same" : "other");
        CHECK("same sound", near && !same(two, 0, shorter));
        CHECK("field", answer(&a, SPOKEN(TWO)));
    }
    fresh = kept;
    ahi_samples = 0;
    say(&a, TWO);
    CHECK("after", hear(ROOM) == two_length && same(two, 0, two_length));
    CHECK("after", answer(&a, SPOKEN(TWO)));
}

/* ------------------------------------------------------------ events -- */

#define LIPS "AA4PAA4PAA4."

static struct {
    long at;
    UBYTE width, height, sync;
} event[300];
static int events;

static void read_again(struct mouth_rb *io, struct Unit *unit)
{
    io->voice.message.io_Message.mn_ReplyPort = port;
    io->voice.message.io_Message.mn_Length = sizeof(*io);
    io->voice.message.io_Device = fresh.message.io_Device;
    io->voice.message.io_Unit = unit;
    io->voice.message.io_Command = CMD_READ;
    dev_send((struct IORequest *)io);
}

/* Reads as a program does, until an error, and notes what was being heard. */
static int read_all(void)
{
    events = 0;
    memset(&m, 0, sizeof(m));
    read_again(&m, fresh.message.io_Unit);
    for (;;) {
        settle();
        if (!done(&m.voice)) {
            if (fake_pass(22050) == 0)
                return 0; /* no answer will come */
            continue;
        }
        if (dev_take((struct IORequest *)&m) != 0)
            return m.voice.message.io_Error;
        if (events < 300) {
            event[events].at = ahi_samples;
            event[events].width = m.width;
            event[events].height = m.height;
            event[events++].sync = m.sync;
        }
        read_again(&m, fresh.message.io_Unit);
    }
}

static long loudness(long from, long length)
{
    long sum = 0, i;

    for (i = 0; i < length; i++)
        sum += abs(heard[from + i]);
    return sum / length;
}

/* NAR-033, 034, 038: the shapes belong to the sound that is heard. */
static void mouths(void)
{
    WORD *plain;
    long length;
    int i, closed = 0, syllables = 0;

    plain = reference(LIPS, &length);
    fresh.mouths = 1;
    fresh.flags = NDF_NEWIORB | NDF_WORDSYNC | NDF_SYLSYNC;
    ahi_samples = 0;
    say(&a, LIPS);
    CHECK("reads end with the speech", read_all() == ND_NoWrite);
    CHECK("write", answer(&a, SPOKEN(LIPS)));
    CHECK("the events change the sound", ahi_samples == length &&
          memcmp(plain, heard, length * sizeof(WORD)) == 0);
    CHECK("events", events > 8 && events < 100);
    CHECK("first", event[0].at == 0 && event[0].width == 10 &&
                   event[0].height == 0 && (event[0].sync & 1));
    CHECK("last", event[events - 1].width == 10 &&
                  event[events - 1].height == 0);
    for (i = 1; i < events; i++) {
        CHECK("a late or early event", event[i].at >= event[i - 1].at &&
                                       event[i].at <= length);
        syllables += (event[i].sync & NDF_SYLSYNC) != 0;
        if (event[i].height == 0 && i < events - 1) {
            /* P: almost silence, after a vowel; how long the lips stay
             * closed depends on the speed, so the vowel is the loudest
             * part of the 4000 samples before */
            long before = 0, back;

            for (back = 1500; back <= 4000 && back <= event[i].at; back += 500)
                if (loudness(event[i].at - back, 1000) > before)
                    before = loudness(event[i].at - back, 1000);
            CHECK("lips closed on a vowel",
                  loudness(event[i].at, 600) * 4 < before);
            closed++;
        }
    }
    CHECK("the lips close twice", closed == 2);
    CHECK("syllables", syllables == 3);
    free(plain);
}

static void late_and_stopped(void)
{
    /* NAR-054: the present shape, at once */
    ahi_samples = 0;
    say(&a, ONE);
    hear(15000);
    memset(&m, 0, sizeof(m));
    read_again(&m, fresh.message.io_Unit);
    CHECK("late read", done(&m.voice) && answer(&m.voice, 0, 0) &&
                       m.height > 0 && !(m.sync & NDF_WORDSYNC));
    /* no time passes while stopped */
    CHECK("stop", answer(command(&c, CMD_STOP), 0, 0));
    read_again(&m, fresh.message.io_Unit);
    fake_now += 50000;
    settle();
    CHECK("event while stopped", !done(&m.voice));
    CHECK("start", answer(command(&c, CMD_START), 0, 0));
    while (!done(&m.voice) && hear(50) > 0) ;
    CHECK("event after start", ahi_samples < 15000 + 7000 &&
                               answer(&m.voice, 0, 0));
    /* NAR-024 */
    read_again(&m, fresh.message.io_Unit);
    settle();
    call_io(-36, (struct IORequest *)&m);
    CHECK("AbortIO of a read", done(&m.voice) && answer(&m.voice, -2, 0));
    hear(ROOM);
    CHECK("write", answer(&a, SPOKEN(ONE)) && same(one, 0, one_length));
}

/* NAR-056 */
static void two_reads(void)
{
    static struct mouth_rb second;

    ahi_samples = 0;
    say(&a, ONE);
    memset(&m, 0, sizeof(m));
    memset(&second, 0, sizeof(second));
    read_again(&m, fresh.message.io_Unit);
    read_again(&second, fresh.message.io_Unit);
    hear(1);
    CHECK("one read for a change", done(&m.voice) && !done(&second.voice));
    hear(15000);
    CHECK("the other for the next", answer(&second.voice, 0, 0));
    CHECK("first", answer(&m.voice, 0, 0));
    hear(ROOM);
    CHECK("write", answer(&a, SPOKEN(ONE)));
}

/* NAR-031: the events go to the opening that speaks. */
static void two_openings(void)
{
    ahi_samples = 0;
    say(&a, TWO);
    say(&b, TWO);
    memset(&m, 0, sizeof(m));
    read_again(&m, fresh2.message.io_Unit);
    hear(two_length - 1);
    CHECK("event of another opening", !done(&m.voice));
    hear(1);
    CHECK("first", answer(&a, SPOKEN(TWO)));
    CHECK("its own first event", answer(&m.voice, 0, 0) && m.width == 10 &&
                                 m.height == 0);
    read_again(&m, fresh.message.io_Unit); /* not speaking any more */
    hear(ROOM);
    CHECK("second", answer(&b, SPOKEN(TWO)));
    CHECK("read without write", answer(&m.voice, ND_NoWrite, 0));
}

/* Between sentences there is a pause; after the last one the write ends. */
static void pauses(void)
{
    WORD *both, *after;
    long length, after_length, quiet = 0;

    both = reference(TWO " " TWO, &length);
    CHECK("no pause between sentences", length > 2 * two_length + 22050 / 8);
    after = reference(ONE, &after_length);
    while (quiet < after_length && abs(after[after_length - 1 - quiet]) < 300)
        quiet++;
    CHECK("a long silence at the end", quiet < 22050 / 8);
    free(both);
    free(after);
}

static void all_events(void)
{
    const struct narrator_rb kept = fresh;

    mouths();
    late_and_stopped();
    two_reads();
    two_openings();
    fresh = kept;
}

static void errors(void)
{
    ahi_missing = 1;
    say(&a, TWO);
    say(&b, " ");
    CHECK("no AHI", answer(&a, ND_NoAudLib, 0));
    CHECK("no AHI, but nothing to say", answer(&b, SPOKEN(" ")));
    ahi_missing = 0;
    ahi_busy = 1;
    say(&a, TWO);
    CHECK("AHI cannot play", answer(&a, ND_CantAlloc, 0));
    ahi_busy = 0;
    /* what comes before a wrong symbol is heard: NAR-062 */
    ahi_samples = 0;
    say(&a, TWO " XX");
    CHECK("sound", hear(ROOM) == two_length && same(two, 0, two_length));
    CHECK("wrong symbol", answer(&a, ND_PhonErr, -(long)strlen(TWO) - 1));
}

/* TRN-014: Translate() of translator.library, while a write speaks: the same
 * result as when nothing speaks, and the same speech. */
static void translate_while_speaking(void)
{
    static const char text[] = "Hello, how are you?";
    static char idle[200], busy[200];
    struct Library *base = (struct Library *)
        FindName(&SysBase->LibList, (STRPTR)BTS_LIBRARY);
    LONG first, second;

    CHECK("backtosay.library", base != NULL);
    if (base == NULL)
        return;
    first = bts_call_translate(base, (CONST_STRPTR)text, sizeof(text) - 1,
                               (STRPTR)idle, sizeof(idle), NULL);
    ahi_samples = 0;
    say(&a, ONE);
    CHECK("heard", hear(1000) == 1000);
    second = bts_call_translate(base, (CONST_STRPTR)text, sizeof(text) - 1,
                                (STRPTR)busy, sizeof(busy), NULL);
    CHECK("translated", first == 0 && idle[0] != 0 && idle[0] != ' ');
    CHECK("translated while speaking", second == 0 && !strcmp(idle, busy));
    CHECK("the rest", hear(ROOM) == one_length - 1000);
    CHECK("write", answer(&a, SPOKEN(ONE)));
    CHECK("sound", same(one, 0, one_length));
}

/* A long text: the worker keeps a few seconds ready, not all of it. */
static void long_text(void)
{
    static char text[60 * (sizeof(ONE) + 1)];
    ULONG before, used;
    int i;

    for (i = 0; i < 60; i++)
        strcat(text, ONE " ");
    before = AvailMem(MEMF_ANY);
    say(&a, text);
    settle();
    used = before - AvailMem(MEMF_ANY);
    CHECK("too much memory", used < 600000);
    hear(5 * 22050L);
    CHECK("heard", ahi_samples >= 5 * 22050L && !done(&a));
    call_io(-36, (struct IORequest *)&a);
    CHECK("long text", answer(&a, ABORTED));
}

/* The stack of the worker: filled while it waits near the top, then searched
 * for what was never touched. */
#define PAINT 0xa5a5a5a5UL
static long worker_stack(int paint)
{
    struct Task *worker = FindTask((STRPTR) "BackToSay");
    ULONG *low = worker->tc_SPLower, *high = worker->tc_SPUpper, *p = low;

    settle();
    if (paint)
        while (p < high - 2048)
            *p++ = PAINT;
    else
        while (p < high && *p == PAINT)
            p++;
    return (long)((char *)high - (char *)(paint ? low : p));
}

/* Unit 1: text, in the language of the request (section 10). */
static struct bts_narrator_rb text_open, text_write;

static long say_text(const char *language, const char *text, long length,
                     WORD **sound)
{
    static UBYTE masks[4] = { 3, 5, 10, 12 };
    long got;

    text_write = text_open;
    strcpy(text_write.language, language);
    text_write.nr.message.io_Command = CMD_WRITE;
    text_write.nr.message.io_Data = (APTR)text;
    text_write.nr.message.io_Length = length;
    text_write.nr.ch_masks = masks;
    text_write.nr.nm_masks = sizeof(masks);
    text_write.nr.mode = ROBOTICF0;
    ahi_samples = 0;
    dev_send((struct IORequest *)&text_write);
    got = hear(ROOM);
    CHECK("text: answer", answer(&text_write.nr, 0, length));
    if (sound != NULL) {
        *sound = malloc(got * sizeof(WORD) + 1);
        memcpy(*sound, heard, got * sizeof(WORD));
    }
    return got;
}

static void unit_text(void)
{
    static const char hello[] = "Hello, this is the text unit.";
    static const char ciao[] = "Ciao, questa \350 l'unit\340 del testo.";
    struct bts_narrator_rb other;
    WORD *en, *xx, *it, *pref;
    long en_length, xx_length, it_length, pref_length;

    memset(&other, 0, sizeof(other));
    other.nr.message.io_Message.mn_ReplyPort = port;
    other.nr.message.io_Message.mn_Length = sizeof(other);
    CHECK("unit 2 is refused",
          dev_open((struct IORequest *)&other, 2) == ND_UnitErr);
    memset(&text_open, 0, sizeof(text_open));
    text_open.nr.message.io_Message.mn_ReplyPort = port;
    text_open.nr.message.io_Message.mn_Length = sizeof(text_open);
    text_open.nr.flags = NDF_NEWIORB | NDF_BTSIORB;
    strcpy(text_open.language, "zz");
    if (dev_open((struct IORequest *)&text_open, 1) != 0) {
        CHECK("unit 1 opens", 0);
        return;
    }
    CHECK("OpenDevice clears the language", text_open.language[0] == 0);
    /* U1-002: the bit by chance in a request of V37 size, with a guard
     * right after it that OpenDevice must not touch */
    {
        static struct bts_narrator_rb short_open;

        memset(&short_open, 0, sizeof(short_open));
        short_open.nr.message.io_Message.mn_ReplyPort = port;
        short_open.nr.message.io_Message.mn_Length = sizeof(struct narrator_rb);
        short_open.nr.flags = NDF_NEWIORB | NDF_BTSIORB;
        strcpy(short_open.language, "zz");
        CHECK("a short request with the bit opens",
              dev_open((struct IORequest *)&short_open, 0) == 0);
        CHECK("OpenDevice writes nothing past a short request",
              strcmp(short_open.language, "zz") == 0);
        dev_close((struct IORequest *)&short_open);
    }
    CHECK("OpenDevice fills the fields", text_open.nr.rate == 150 &&
                                         text_open.nr.F0enthusiasm == 32);
    en_length = say_text("en", ciao, (long)strlen(ciao), &en);
    CHECK("text: sound", en_length > 5000 && en_length < ROOM);
    xx_length = say_text("xx", ciao, (long)strlen(ciao), &xx);
    CHECK("unknown language: English", xx_length == en_length &&
          memcmp(en, xx, en_length * sizeof(WORD)) == 0);
    it_length = say_text("IT", ciao, (long)strlen(ciao), &it);
    CHECK("Italian is not English", it_length > 5000 &&
          (it_length != en_length ||
           memcmp(en, it, en_length * sizeof(WORD)) != 0));
    /* no language: the text is clearly Italian (U1-010); were it not,
     * the voice of the preferences, of the system language, which vamos
     * does not have: English */
    pref_length = say_text("", ciao, (long)strlen(ciao), &pref);
    CHECK("no language: recognised", pref_length == it_length &&
          memcmp(it, pref, it_length * sizeof(WORD)) == 0);
    /* the same voice once more, after the others */
    free(xx);
    xx_length = say_text("it", ciao, -1 + (long)sizeof(ciao), &xx);
    CHECK("Italian twice the same", xx_length == it_length &&
          memcmp(it, xx, it_length * sizeof(WORD)) == 0);
    CHECK("a text", say_text("en", hello, (long)strlen(hello), NULL) > 5000);
    /* languages loaded again and again: the memory must not go */
    {
        long before = 0, after;
        int round;

        for (round = 0; round < 8; round++) {
            say_text("it", ciao, (long)strlen(ciao), NULL);
            say_text("en", hello, (long)strlen(hello), NULL);
            if (round == 2)
                before = (long)AvailMem(MEMF_ANY);
        }
        after = (long)AvailMem(MEMF_ANY);
        printf("languages: %ld bytes free after 3 rounds, %ld after 8\n",
               before, after);
        CHECK("memory lost with the languages", after > before - 16384);
    }
    CHECK("only spaces: silence", say_text("en", "   ", 3, NULL) == 0);
    free(en);
    free(xx);
    free(it);
    free(pref);
    dev_close((struct IORequest *)&text_open);
}

static int open_both(void)
{
    memset(&fresh, 0, sizeof(fresh));
    fresh.message.io_Message.mn_ReplyPort = port;
    fresh.message.io_Message.mn_Length = sizeof(fresh);
    fresh2 = fresh;
    if (dev_open((struct IORequest *)&fresh, 0) != 0)
        return 0;
    return dev_open((struct IORequest *)&fresh2, 0) == 0;
}

static void close_both(void)
{
    dev_close((struct IORequest *)&fresh2);
    dev_close((struct IORequest *)&fresh);
}

int main(int argc, char **argv)
{
    static const long moments[] = { 1, 1000, 5119, 5120, 5121, 12000 };
    long stack, used;
    unsigned i;

    port = CreateMsgPort();
    heard = malloc(ROOM * sizeof(WORD));
    if (argc != 2 || !port || !heard || !load(argv[1]) || !open_both()) {
        printf("cannot open the device\n");
        return 20;
    }
    ahi_heard = heard;
    ahi_room = ROOM;
    stack = worker_stack(1);
    /* the first speech, before 1 s of it has been measured: two chunks */
    one = reference(ONE, &one_length);
    CHECK("no prudent start before measuring", ahi_first == 2 * 5120);
    /* making costs no time here: a fast computer, which starts after 100 ms
     * of sound */
    two = reference(TWO, &two_length);
    CHECK("slow start", ahi_first >= 2 * 2205 && ahi_first < 2 * 5120);
    ends_with_the_sound();
    for (i = 0; i < sizeof(moments) / sizeof(moments[0]); i++) {
        stop_and_start(moments[i]);
        abort_the_first(moments[i], 0);
        abort_the_first(moments[i], 1);
    }
    abort_the_second();
    for (i = 0; i < 2; i++) {
        flush(CMD_FLUSH, i);
        flush(CMD_RESET, i);
    }
    voices();
    fields_without_effect();
    fields_with_effect();
    pauses();
    all_events();
    errors();
    translate_while_speaking();
    long_text();
    unit_text();
    {
        struct bts_counters *bts = (struct bts_counters *)
            FindName(&SysBase->LibList, (STRPTR)BTS_LIBRARY);
        CHECK("holes in the sound", bts != NULL && bts->holes == 0);
        /* BTS_LVO_SPEED: the clock of vamos has nothing to do with the
         * sound (see the end of this test), so the value means nothing
         * here: only that the call answers -1 or a time, 0 included */
        CHECK("the speed function is there",
              bts != NULL && bts_has_speed(&bts->lib));
        if (bts != NULL && bts_has_speed(&bts->lib)) {
            const LONG speed = bts_call_speed(&bts->lib);

            if (speed != -1 && speed < 0)
                printf("speed: %ld\n", (long)speed);
            CHECK("the speed is -1 or a time", speed >= -1);
        }
    }
    used = worker_stack(0);
    printf("stack used: %ld of %ld\n", used, stack);
    CHECK("too much stack", used < stack * 3 / 4);
    /* AHI before version 6 does not tell how much was heard: the clock does,
     * and here it has nothing to do with ahi_play(). */
    ahi.lib.lib_Version = 4;
    say(&a, ONE);
    hear(7000);
    CHECK("old AHI, stop", answer(command(&c, CMD_STOP), 0, 0));
    CHECK("old AHI, start", answer(command(&c, CMD_START), 0, 0));
    hear(ROOM);
    CHECK("old AHI", answer(&a, SPOKEN(ONE)));
    ahi.lib.lib_Version = 6;
    /* Memory given back, engine started once more: as the first time? */
    close_both();
    CHECK("the worker did not end", end_worker());
    CHECK("open again", open_both());
    ahi_samples = 0;
    say(&a, ONE);
    CHECK("after a flush", hear(ROOM) == one_length &&
                           same(one, 0, one_length));
    CHECK("after a flush", answer(&a, SPOKEN(ONE)));
    close_both();
    CHECK("the worker did not end", end_worker());
    CHECK("wrong requests to AHI", ahi_errors == 0);
    printf("test_narrator: %s\n", failures ? "FAILED" : "passed");
    return failures ? 20 : 0;
}
