/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* test_paula DEVICE - our narrator.device through audio.device (NAR-090),
 * with the audio.device of fake_paula.h. First a text through the AHI of
 * fake_ahi.h; then the preferences choose audio.device, and the same text
 * must be heard as its high bytes, on the channels of the masks. Only in
 * vamos, with ENV:BackToSay free to write. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <devices/narrator.h>

#include "../compat/direct_device.h"
#include "../compat/fake_paula.h"
#include "../../src/backtosay/common/backtosay.h"

#define ONE "DHIHS IHZ DHAX FER4ST SEH4NTEHNS TUW SPIY4K."
#define ROOM (20 * 22050L)

static struct MsgPort *port;
static struct narrator_rb fresh, a, c;
static WORD *reference_sound;
static long reference_length;
static BYTE *heard8;
static int failures;

#define CHECK(what, condition) check(what, condition, __LINE__)
static void check(const char *what, int condition, int line)
{
    if (condition)
        return;
    printf("line %d: %s\n", line, what);
    failures++;
}

static void say(struct narrator_rb *io, const char *text, int priority)
{
    static UBYTE masks[4] = { 3, 5, 10, 12 };

    *io = fresh;
    io->message.io_Message.mn_Node.ln_Pri = (BYTE)priority;
    io->message.io_Command = CMD_WRITE;
    io->message.io_Data = (APTR)text;
    io->message.io_Length = strlen(text);
    io->ch_masks = masks;
    io->nm_masks = sizeof(masks);
    io->mode = ROBOTICF0; /* a natural voice is never twice the same */
    dev_send((struct IORequest *)io);
}

static struct narrator_rb *command(struct narrator_rb *io, int code)
{
    *io = fresh;
    io->message.io_Command = code;
    dev_send((struct IORequest *)io);
    return io;
}

static int answer(struct narrator_rb *io, int error, long actual)
{
    int right;

    dev_wait((struct IORequest *)io);
    right = io->message.io_Error == error &&
            (long)io->message.io_Actual == actual;
    if (!right)
        printf("error %d actual %ld; ", io->message.io_Error,
               (long)io->message.io_Actual);
    return right;
}

/* Lets so many samples be heard through audio.device, fewer if it ends. */
static long hear(long samples)
{
    const long before = paula_samples;

    settle();
    while (paula_samples - before < samples && paula_left() >= 0) {
        fake_pass(samples - (paula_samples - before));
        settle();
    }
    return paula_samples - before;
}

/* The sound heard through audio.device is the high bytes of the reference,
 * from sample from on; a chunk of odd length ends with one 0 more. */
static int same_sound(long from)
{
    long r = from, h = 0, padding = 0;

    while (r < reference_length && h < paula_samples) {
        if (heard8[h] == (BYTE)(reference_sound[r] >> 8)) {
            r++;
            h++;
        } else if (heard8[h] == 0 && padding < 100) {
            h++;
            padding++;
        } else {
            printf("sample %ld of %ld differs; ", r, reference_length);
            return 0;
        }
    }
    if (r != reference_length)
        printf("%ld samples of %ld; ", r, reference_length);
    return r == reference_length;
}

/* Until the worker is done with what it was doing: settle() returns when it
 * waits, but vamos may change task in the middle of a run of AbortIO()s, and
 * a DOS call lets it go on, as end_worker() does. */
static void quiet(void)
{
    struct DateStamp now;
    int i;

    for (i = 0; i < 100; i++) {
        settle();
        DateStamp(&now);
    }
}

static void choose(const char *line)
{
    struct Library *engine =
        (struct Library *)FindName(&SysBase->LibList, (STRPTR)BTS_LIBRARY);
    BPTR fh = Open((STRPTR) "ENV:BackToSay/BackToSay.prefs", MODE_NEWFILE);

    if (fh != 0) {
        Write(fh, (APTR)line, strlen(line));
        Close(fh);
    }
    CHECK("the library is there", engine != NULL);
    if (engine != NULL)
        bts_call(engine, BTS_LVO_RELOAD, NULL);
    settle();
}

int main(int argc, char **argv)
{
    port = CreateMsgPort();
    ahi_heard = malloc(ROOM * sizeof(WORD));
    heard8 = malloc(ROOM);
    memset(&fresh, 0, sizeof(fresh));
    fresh.message.io_Message.mn_ReplyPort = port;
    fresh.message.io_Message.mn_Length = sizeof(fresh);
    if (argc != 2 || !port || !ahi_heard || !heard8 || !load(argv[1]) ||
        dev_open((struct IORequest *)&fresh, 0) != 0) {
        printf("cannot open the device\n");
        return 20;
    }
    paula_setup();
    ahi_room = ROOM;
    paula_heard = heard8;
    paula_room = ROOM;

    /* through AHI, as by default */
    ahi_samples = 0;
    say(&a, ONE, 0);
    until_answer((struct IORequest *)&a);
    CHECK("AHI", answer(&a, 0, (long)strlen(ONE)));
    reference_length = ahi_samples;
    reference_sound = malloc(reference_length * sizeof(WORD));
    memcpy(reference_sound, ahi_heard, reference_length * sizeof(WORD));
    CHECK("AHI spoke", reference_length > 5000);
    CHECK("AHI closed", ahi_opened == 0);

    /* the preferences choose audio.device: the first mask, both sides
     * started together, the priority of the request */
    choose("OUTPUT=AUDIO.DEVICE\n");
    paula_samples = 0;
    say(&a, ONE, 5);
    hear(ROOM);
    CHECK("audio.device", answer(&a, 0, (long)strlen(ONE)));
    CHECK("the same sound, in 8 bits", same_sound(0));
    CHECK("not through AHI", ahi_opened == 0);
    CHECK("the priority of the request", paula_pri == 5);
    CHECK("the period of 22050 Hz", paula_period == 160);
    CHECK("the two sides together", paula_apart == 0);
    CHECK("the channels free again", paula_ours == 0);

    /* channel 0 held by a program of priority 50: masks 3 and 5 cannot be
     * had, 10 can */
    paula_others = 1;
    paula_others_pri = 50;
    paula_samples = 0;
    say(&a, ONE, 0);
    settle();
    CHECK("the third mask", paula_ours == 10);
    hear(ROOM);
    CHECK("third mask, answer", answer(&a, 0, (long)strlen(ONE)));
    CHECK("third mask, sound", same_sound(0));

    /* all held: ND_CantAlloc at once, nothing heard */
    paula_others = 15;
    paula_samples = 0;
    say(&a, ONE, 0);
    CHECK("no channel free", answer(&a, ND_CantAlloc, 0));
    CHECK("no channel, no sound", paula_samples == 0);
    /* a higher priority gets them */
    say(&a, ONE, 60);
    settle();
    CHECK("a higher priority", paula_ours == 3);
    hear(ROOM);
    CHECK("higher priority, answer", answer(&a, 0, (long)strlen(ONE)));
    paula_others = 0;

    /* CMD_STOP and CMD_START in the middle: nothing lost or heard twice */
    paula_samples = 0;
    say(&a, ONE, 0);
    hear(7000);
    CHECK("stop", answer(command(&c, CMD_STOP), 0, 0));
    {
        const long before = paula_samples;

        let_pass(22050);
        CHECK("stopped: nothing heard for a second",
              paula_samples == before);
    }
    CHECK("start", answer(command(&c, CMD_START), 0, 0));
    hear(ROOM);
    CHECK("stop and start, answer", answer(&a, 0, (long)strlen(ONE)));
    CHECK("stop and start, sound", same_sound(0));
    CHECK("stop and start, together", paula_apart == 0);

    /* AbortIO in the middle */
    say(&a, ONE, 0);
    hear(7000);
    AbortIO((struct IORequest *)&a);
    CHECK("aborted", answer(&a, -2, 0));
    quiet();
    CHECK("aborted: nothing plays", paula_left() < 0);
    CHECK("aborted: the channels free", paula_ours == 0);

    /* a channel taken while it speaks */
    say(&a, ONE, 0);
    hear(7000);
    paula_steal(0);
    until_answer((struct IORequest *)&a);
    CHECK("stolen", answer(&a, ND_CantAlloc, 0));
    paula_others = 0;
    quiet();
    CHECK("stolen: the channels free", paula_ours == 0);

    /* back to AHI */
    choose("OUTPUT=AHI\n");
    ahi_samples = 0;
    say(&a, ONE, 0);
    until_answer((struct IORequest *)&a);
    CHECK("AHI again", answer(&a, 0, (long)strlen(ONE)) &&
                       ahi_samples == reference_length);

    dev_close((struct IORequest *)&fresh);
    CHECK("the worker ends", end_worker());
    CHECK("wrong requests to audio.device", paula_errors == 0);
    CHECK("wrong requests to AHI", ahi_errors == 0);
    printf("test_paula: %s\n", failures ? "FAILED" : "passed");
    return failures ? 20 : 0;
}
