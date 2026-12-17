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

#include "../compat/direct_device.h"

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

/* Every Wait() of the worker passes here and tells the test: a loop of ours
 * would leave it almost no time, since vamos changes task in small slices. */
static struct Task *me;
static APTR exec_wait;

static ULONG tell_and_wait(ULONG signals __asm("d0"))
{
    const int worker = FindTask(NULL) != me;

    if (worker) {
        Forbid(); /* until it waits, or the test would look too early */
        Signal(me, SIGBREAKF_CTRL_E);
    }
    {
        register struct ExecBase *a6 __asm("a6") = SysBase;
        register APTR a0 __asm("a0") = exec_wait;
        register ULONG d0 __asm("d0") = signals;

        __asm volatile("jsr (%1)" : "+r"(d0), "+a"(a0) : "r"(a6)
                       : "d1", "a1", "cc", "memory");
        signals = d0;
    }
    if (worker)
        Permit();
    return signals;
}

/* Until the worker has nothing more to do before some sound is heard. */
static void settle(void)
{
    struct Task *worker = FindTask((STRPTR) "BackToSay");

    while (worker && (worker->tc_State != TS_WAIT ||
                      (worker->tc_SigRecvd & worker->tc_SigWait)))
        Wait(SIGBREAKF_CTRL_E);
}

/* Lets so many samples be heard, fewer if the speech ends. */
static long hear(long samples)
{
    long done = 0, n;

    settle();
    while (done < samples && (n = ahi_play(samples - done)) > 0) {
        done += n;
        settle();
    }
    return done;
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

/* NAR-076 */
static void fields_without_effect(void)
{
    const struct narrator_rb kept = fresh;

    fresh.flags = NDF_NEWIORB;
    fresh.sampfreq = 5000;
    fresh.F0enthusiasm = 255;
    fresh.F0perturb = 255;
    fresh.F1adj = fresh.A1adj = fresh.AVbias = 100;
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
    me = FindTask(NULL);
    exec_wait = SetFunction((struct Library *)SysBase, -318,
                            (ULONG (*)())tell_and_wait);
    ahi_by_hand = 1;
    ahi_heard = heard;
    ahi_room = ROOM;
    stack = worker_stack(1);
    one = reference(ONE, &one_length);
    two = reference(TWO, &two_length);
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
    errors();
    long_text();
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
