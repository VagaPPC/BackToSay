/*
 * narrator_timing - when a narrator.device answers, for the contract
 *
 * Copyright (C) 2026 BackToSay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 *
 * Usage: narrator_timing DEVICE VERSION [-vamos]
 *   DEVICE is the file of the device, with its path. It is opened where it is
 *   and never copied. It speaks for about two minutes.
 *   VERSION, such as 37.7: the system may still have another one in memory.
 *   -vamos only shows that this program works: times mean nothing there.
 * Each question is a list of what happened, in milliseconds from its start.
 * "sound on" and "sound off" come from the audio channels of the chip set.
 * It only observes: no original code is read or printed.
 */
#include <stdio.h>
#include <string.h>

#include <devices/narrator.h>
#include <devices/timer.h>
#include <dos/dosextens.h>
#include <proto/timer.h>

#include "direct_device.h"
#include "../../src/backtosay/common/backtosay.h"

#define SENTENCE "DHIHS IHZ AHMIY3GAH SPIY4KIHNX."
#define LINES 600
#define PENDING 6
#define PATIENCE 12000 /* ms */

struct Device *TimerBase;
static struct MsgPort *port, *timer_port;

/* At every way out: the Shell of AmigaOS 4 warns about a signal that a
 * command leaves allocated, and each port holds one. */
static void free_ports(void)
{
    if (timer_port)
        DeleteMsgPort(timer_port);
    if (port)
        DeleteMsgPort(port);
}
static struct timerequest timer;
static struct narrator_rb fresh, fresh2; /* two openings, as left by it */
static int version;
static UBYTE masks[4] = { 3, 5, 10, 12 };

/* Nothing is printed while a question runs: it would take time. */
static struct line {
    long ms;
    const char *what;
    long error, actual;
    int width, height, sync; /* height -1: not a read */
} lines[LINES];
static int used;
static ULONG start_ticks, ticks_per_ms;

static struct pending {
    struct narrator_rb *io;
    const char *name;
    int again; /* a read to repeat until there is an error */
} pending[PENDING];
static int sounding;

/* ----------------------------------------------------------- measuring -- */

static long now(void)
{
    struct EClockVal t;

    ReadEClock(&t);
    return (long)((t.ev_lo - start_ticks) / ticks_per_ms);
}

static struct line *note(const char *what)
{
    struct line *line = &lines[used < LINES - 1 ? used++ : used];

    line->ms = now();
    line->what = what;
    line->error = line->actual = 0;
    line->height = -1;
    return line;
}

static void nap(void)
{
    if (ours)
        let_pass(88);
    if (direct)
        return; /* in vamos a sleep also stops the device */
    timer.tr_node.io_Command = TR_ADDREQUEST;
    timer.tr_time.tv_secs = 0;
    timer.tr_time.tv_micro = 4000;
    DoIO((struct IORequest *)&timer);
}

static void listen(void)
{
    /* DMACONR: bits 0 to 3 are the four audio channels */
    int on = direct ? ahi_now[0] != NULL : (*(volatile UWORD *)0xdff002 & 15) != 0;

    if (on != sounding)
        note(on ? "sound on" : "sound off");
    sounding = on;
}

static int is_done(struct narrator_rb *io)
{
    return io->message.io_Message.mn_Node.ln_Type == NT_REPLYMSG;
}

static void take(struct narrator_rb *io)
{
    Forbid();
    Remove(&io->message.io_Message.mn_Node);
    Permit();
}

static void send(const char *name, struct narrator_rb *io, int again)
{
    int i;

    for (i = 0; i < PENDING - 1 && pending[i].io != NULL; i++)
        ;
    pending[i].io = io;
    pending[i].name = name;
    pending[i].again = again;
    dev_send((struct IORequest *)io);
}

/* Notes what comes back for some time, or until nothing is pending. Returns
 * how many requests are still out. */
static int watch(long ms)
{
    const long end = now() + ms;
    int i, left;

    for (;;) {
        listen();
        for (i = left = 0; i < PENDING; i++) {
            struct narrator_rb *io = pending[i].io;
            struct line *line;
            if (io == NULL)
                continue;
            if (!is_done(io)) {
                left++;
                continue;
            }
            line = note(pending[i].name);
            take(io);
            line->error = io->message.io_Error;
            line->actual = io->message.io_Actual;
            if (io->message.io_Command == CMD_READ) {
                struct mouth_rb *m = (struct mouth_rb *)io;
                line->width = m->width;
                line->height = m->height;
                line->sync = m->sync;
                m->sync = 0;
            }
            if (pending[i].again && io->message.io_Error == 0) {
                dev_send((struct IORequest *)io);
                left++;
            } else {
                pending[i].io = NULL;
            }
        }
        if ((left == 0 && !sounding) || now() >= end)
            return left;
        nap();
    }
}

static void begin_question(const char *title)
{
    struct EClockVal t;

    printf("\n[%s]\n", title);
    fflush(stdout);
    used = 0;
    sounding = 0;
    ReadEClock(&t);
    start_ticks = t.ev_lo;
}

static void print_lines(void)
{
    int i;

    for (i = 0; i < used; i++) {
        const struct line *l = &lines[i];
        printf("%6ld  %s", l->ms, l->what);
        if (l->error || l->actual)
            printf(": error %ld actual %ld", l->error, l->actual);
        if (l->height >= 0 && l->error == 0)
            printf(", mouth %d/%d sync %d", l->width, l->height, l->sync);
        printf("\n");
    }
    fflush(stdout);
    used = 0;
}

/* Waits for the rest. A request that never comes back may not be forgotten:
 * the device still has it. */
/* Ours counts when its sound ran out in the middle of a write. */
static void holes(void)
{
    static ULONG before;
    struct bts_counters *c = version >= 45 ? (struct bts_counters *)
        FindName(&SysBase->LibList, (STRPTR)BTS_LIBRARY) : NULL;

    if (c != NULL && c->holes != before)
        printf("holes in the sound: %lu\n", (unsigned long)(c->holes - before));
    if (c != NULL)
        before = c->holes;
}

static void end_question(void)
{
    int i, left = watch(PATIENCE);

    if (left) {
        for (i = 0; i < PENDING; i++)
            if (pending[i].io) {
                note("never came back, so AbortIO");
                note(pending[i].name);
                call_io(-36, (struct IORequest *)pending[i].io);
            }
        left = watch(PATIENCE);
    }
    print_lines();
    holes();
    if (left) {
        printf("\nSTUCK: the device keeps a request. Please restart the "
               "Amiga.\n");
        fflush(stdout);
        for (;;)
            Delay(500);
    }
    if (!direct)
        Delay(15);
}

/* ----------------------------------------------------------- questions -- */

static struct narrator_rb *speech(struct narrator_rb *io, const char *text)
{
    *io = fresh;
    io->message.io_Command = CMD_WRITE;
    io->message.io_Data = (APTR)text;
    io->message.io_Length = strlen(text);
    io->message.io_Actual = 0;
    io->ch_masks = masks;
    io->nm_masks = sizeof(masks);
    return io;
}

static struct narrator_rb *command(struct narrator_rb *io, int code)
{
    speech(io, "");
    io->message.io_Command = code;
    return io;
}

/* A read for the write io, or for any opening. */
static struct narrator_rb *read_of(struct mouth_rb *m,
                                   const struct narrator_rb *io)
{
    memset(m, 0, sizeof(*m));
    m->voice = *io;
    m->voice.message.io_Command = CMD_READ;
    m->voice.message.io_Message.mn_Length = sizeof(*m);
    return &m->voice;
}

static struct narrator_rb a, b, c;
static struct mouth_rb m1, m2;

static void replies(void)
{
    begin_question("one word");
    send("write", speech(&a, "/HEH4LOW."), 0);
    end_question();

    begin_question("one sentence");
    send("write", speech(&a, SENTENCE), 0);
    end_question();

    begin_question("two writes of one opening");
    send("first", speech(&a, "WAH4N."), 0);
    send("second", speech(&b, "TUW4."), 0);
    end_question();

    begin_question("two openings write together");
    send("first", speech(&a, "WAH4N."), 0);
    speech(&b, "TUW4.");
    b.message.io_Unit = fresh2.message.io_Unit;
    send("second opening", &b, 0);
    end_question();

    begin_question("nothing to say");
    send("write of a space", speech(&a, " "), 0);
    end_question();

    begin_question("length -1: WAH4N. then a 0 byte, then TUW4.");
    speech(&a, "WAH4N.\0TUW4.");
    a.message.io_Length = (ULONG)-1;
    send("write", &a, 0);
    end_question();
}

/* Does the device answer at once when asked to, as DoIO() does? */
static void quick(const char *what, struct narrator_rb *io)
{
    const char *answer;

    begin_question(what);
    io->message.io_Flags = IOF_QUICK;
    io->message.io_Message.mn_Node.ln_Type = NT_MESSAGE;
    call_io(-30, (struct IORequest *)io);
    if (io->message.io_Flags & IOF_QUICK) {
        answer = is_done(io) ? "quick, and also replied" : "quick, no reply";
        if (is_done(io))
            take(io);
        note(answer)->error = io->message.io_Error;
    } else {
        note("not quick: it will reply");
        pending[0].io = io;
        pending[0].name = "reply";
        pending[0].again = 0;
    }
    end_question();
}

static void quick_requests(void)
{
    quick("quick: write", speech(&a, "WAH4N."));
    speech(&a, "WAH4N.");
    a.rate = 999;
    quick("quick: write with a wrong rate", &a);
    quick("quick: write with a wrong phoneme", speech(&a, "XX"));
    quick("quick: read without a write", read_of(&m1, speech(&b, "")));
    quick("quick: unknown command", command(&a, 100));
    quick("quick: CMD_UPDATE", command(&a, CMD_UPDATE));
    quick("quick: CMD_START", command(&a, CMD_START));
    quick("quick: CMD_FLUSH", command(&a, CMD_FLUSH));
}

static void events(const char *title, int mouths, int flags, int late)
{
    begin_question(title);
    speech(&a, SENTENCE);
    a.mouths = mouths;
    a.flags |= flags;
    send("write", &a, 0);
    if (late)
        watch(1200);
    send("read", read_of(&m1, &a), 1);
    end_question();
}

static void reads(void)
{
    events("mouths", 1, 0, 0);
    if (version >= 37) {
        events("words and syllables", 0, NDF_WORDSYNC | NDF_SYLSYNC, 0);
        events("everything", 1, NDF_WORDSYNC | NDF_SYLSYNC, 0);
    }
    events("mouths, first read after 1200 ms", 1, 0, 1);
    events("no events wanted", 0, 0, 0);

    begin_question("two reads together");
    speech(&a, SENTENCE);
    a.mouths = 1;
    send("write", &a, 0);
    send("read 1", read_of(&m1, &a), 1);
    send("read 2", read_of(&m2, &a), 1);
    end_question();

    begin_question("AbortIO of a read after 30 ms");
    speech(&a, SENTENCE);
    if (version >= 37)
        a.flags |= NDF_WORDSYNC;
    else
        a.mouths = 1;
    send("write", &a, 0);
    send("read", read_of(&m1, &a), 0);
    watch(30);
    if (pending[1].io) {
        note("AbortIO sent");
        call_io(-36, (struct IORequest *)&m1);
    }
    end_question();

    begin_question("a read of another opening");
    speech(&a, SENTENCE);
    a.mouths = 1;
    send("write", &a, 0);
    read_of(&m1, &a);
    m1.voice.message.io_Unit = fresh2.message.io_Unit;
    send("read of the other", &m1.voice, 0);
    end_question();
}

/* What a command does to the write that speaks, to its read and to the write
 * that waits. */
static void interrupt(const char *title, int code)
{
    begin_question(title);
    speech(&a, SENTENCE);
    a.mouths = version >= 37;
    send("write that speaks", &a, 0);
    if (version >= 37)
        send("read", read_of(&m1, &a), 1);
    send("write that waits", speech(&b, "TUW4."), 0);
    watch(1000);
    if (code < 0) {
        if (pending[0].io == &a) { /* in vamos it has already ended */
            note("AbortIO of the first");
            call_io(-36, (struct IORequest *)&a);
        }
    } else {
        note("command sent");
        send("command", command(&c, code), 0);
    }
    if (code == CMD_STOP) {
        watch(1500);
        note("CMD_START sent");
        send("CMD_START", command(&c, CMD_START), 0);
    }
    end_question();

    begin_question("one word after that");
    send("write", speech(&a, "WAH4N."), 0);
    end_question();
}

/* ------------------------------------------------------------- opening -- */

static LONG open_unit(struct narrator_rb *io)
{
    memset(io, 0, sizeof(*io));
    io->message.io_Message.mn_ReplyPort = port;
    io->message.io_Message.mn_Length = sizeof(*io);
    if (dev_open((struct IORequest *)io, 0))
        return io->message.io_Error ? io->message.io_Error : -1;
    if (io->message.io_Device->dd_Library.lib_Version >= 37) {
        dev_close((struct IORequest *)io);
        io->flags = NDF_NEWIORB; /* fills the fields of V37 too */
        return dev_open((struct IORequest *)io, 0);
    }
    return 0;
}

/* First with its path. If the system does not take it, its drawer is added to
 * DEVS: until the device is open. */
static LONG open_narrator(char *file)
{
    LONG error;
    BPTR lock;
    char *name = (char *)FilePart((STRPTR)file), kept = *name;

    device_name = file;
    error = open_unit(&fresh);
    if (!error || direct)
        return error;
    *name = 0;
    lock = Lock((STRPTR)file, SHARED_LOCK);
    *name = kept;
    if (!lock || !AssignAdd((STRPTR)"DEVS", lock)) {
        if (lock)
            UnLock(lock);
        return error;
    }
    device_name = NAME;
    error = open_unit(&fresh);
    if ((lock = Lock((STRPTR)file, SHARED_LOCK)) != 0) {
        BPTR drawer = ParentDir(lock);
        RemAssignList((STRPTR)"DEVS", drawer);
        UnLock(drawer);
        UnLock(lock);
    }
    return error;
}

int main(int argc, char **argv)
{
    struct EClockVal t;
    char found[16];
    LONG error;

    if (argc < 3) {
        printf("narrator_timing DEVICE VERSION [-vamos]\n");
        return 20;
    }
    port = CreateMsgPort();
    timer_port = CreateMsgPort();
    atexit(free_ports);
    if (!port || !timer_port)
        return 20;
    timer.tr_node.io_Message.mn_ReplyPort = timer_port;
    timer.tr_node.io_Message.mn_Length = sizeof(timer);
    if (argc > 3 && !load(argv[1])) {
        printf("cannot load %s\n", argv[1]);
        return 20;
    }
    if (OpenDevice((STRPTR)TIMERNAME, UNIT_MICROHZ, (struct IORequest *)&timer,
                   0)) {
        printf("cannot open timer.device\n");
        return 20;
    }
    TimerBase = timer.tr_node.io_Device;
    ticks_per_ms = ReadEClock(&t) / 1000;

    error = open_narrator(argv[1]);
    if (error || open_unit(&fresh2)) {
        printf("cannot open %s: error %ld\n", argv[1], (long)error);
        return 20;
    }
    version = fresh.message.io_Device->dd_Library.lib_Version;
    sprintf(found, "%d.%d", version,
            fresh.message.io_Device->dd_Library.lib_Revision);
    printf("narrator.device %s, system %d.%d\n", found,
           SysBase->LibNode.lib_Version, SysBase->SoftVer);
    if (strcmp(found, argv[2]) != 0) {
        printf("This is not version %s. Please restart the Amiga and run only "
               "that one.\n", argv[2]);
        dev_close((struct IORequest *)&fresh2);
        dev_close((struct IORequest *)&fresh);
        CloseDevice((struct IORequest *)&timer);
        return 20;
    }

    /* Above every speech process: the times are noted when they happen. It
     * sleeps 4 ms at every look, so it leaves the processor to them. */
    SetTaskPri(FindTask(NULL), 20);
    replies();
    quick_requests();
    if (version >= 37) /* with mouths 33.2 kept the write for ever */
        reads();
    interrupt("AbortIO while speaking", -1);
    interrupt("CMD_STOP while speaking, CMD_START 1500 ms later", CMD_STOP);
    interrupt("CMD_FLUSH while speaking", CMD_FLUSH);
    interrupt("CMD_RESET while speaking", CMD_RESET);

    dev_close((struct IORequest *)&fresh2);
    dev_close((struct IORequest *)&fresh);
    if (!direct)
        CloseDevice((struct IORequest *)&timer);
    if (direct && !end_worker())
        printf("the worker did not end\n");
    printf("\nend\n");
    return 0;
}
