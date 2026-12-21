/*
 * narrator_oracle - asks a narrator.device how it behaves, for the contract
 *
 * Copyright (C) 2026 BackToSay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 *
 * Usage: narrator_oracle [FILE | -d NAME]
 *   without arguments, or with -d and another name or path: opens the device
 *   as every program does, and speaks, for a very long time. When it answers
 *   is asked by narrator_timing.c, which is quicker;
 *   with FILE: loads that device itself and calls its vectors, with a silent
 *   audio.device that ends every sound at once. This is for vamos, which
 *   cannot run 68k devices, so timing means nothing there.
 * Lines with # change from run to run and are not compared.
 * Prints one line for each question; the same lines are asked to the original
 * and to our device. It only observes: no original code is read or printed.
 */
#include <stdio.h>
#include <string.h>

#include <devices/narrator.h>

#include "direct_device.h"

#define HELLO "/HEH4LOW."

static struct MsgPort *port;

/* At every way out: the Shell of AmigaOS 4 warns about a signal that a
 * command leaves allocated, and the port holds one. */
static void free_port(void)
{
    DeleteMsgPort(port);
}
static UBYTE masks[4] = { 3, 5, 10, 12 };
static struct narrator_rb fresh; /* as left by OpenDevice */

/* ----------------------------------------------------------- questions -- */

static struct narrator_rb *request(void)
{
    static struct narrator_rb io;

    io = fresh;
    io.message.io_Command = CMD_WRITE;
    io.message.io_Data = (APTR)HELLO;
    io.message.io_Length = sizeof(HELLO) - 1;
    io.ch_masks = masks;
    io.nm_masks = sizeof(masks);
    return &io;
}

static void ask(const char *what, struct narrator_rb *io)
{
    unsigned long before = audio_writes + ahi_writes;

    io->message.io_Actual = 12345; /* shows whether the device sets it */
    dev_send((struct IORequest *)io);
    dev_wait((struct IORequest *)io);
    printf("%s: error %d actual %ld\n", what, io->message.io_Error,
           (long)io->message.io_Actual);
    if (direct && !io->message.io_Error &&
        audio_writes + ahi_writes == before)
        printf("# no sound\n");
    fflush(stdout);
}

#define FIELD(name, field, value) \
    do { \
        struct narrator_rb *io = request(); \
        io->field = (value); \
        ask(name, io); \
    } while (0)

static void phonemes(const char *text)
{
    struct narrator_rb *io = request();
    char what[80];

    io->message.io_Data = (APTR)text;
    io->message.io_Length = strlen(text);
    sprintf(what, "phonemes [%.60s]", text);
    ask(what, io);
}

/* Error of a string of phonemes; position is where, from the start. */
static int phoneme_error(const char *text, int length, int *position)
{
    struct narrator_rb *io = request();

    io->message.io_Data = (APTR)text;
    io->message.io_Length = length;
    dev_send((struct IORequest *)io);
    dev_wait((struct IORequest *)io);
    *position = -(int)io->message.io_Actual;
    return io->message.io_Error;
}

/* One line for the accepted members of a family, one for each position where
 * the others are refused. "*" is what changes in the pattern: one character
 * or, for "**", two capital letters. */
static void family(const char *pattern)
{
    static unsigned char at[26 * 26];
    const char *star = strchr(pattern, '*');
    int pair = star[1] == '*', n = pair ? 26 * 26 : 126 - 32, i, p;
    char text[12];

    for (p = -1; p < 4; p++) {
        int found = 0;
        for (i = 0; i < n; i++) {
            int where, error;
            strcpy(text, pattern);
            text[star - pattern] = pair ? 'A' + i / 26 : 33 + i;
            if (pair)
                text[star - pattern + 1] = 'A' + i % 26;
            if (p < 0) {
                error = phoneme_error(text, strlen(text), &where);
                at[i] = error ? where + 1 : 0;
            }
            if (at[i] != p + 1)
                continue;
            if (!found++)
                printf(p < 0 ? "family %s accepted:"
                             : "family %s refused at %d:", pattern, p);
            /* not "%.2s": the printf of libnix loses a lone "0" */
            putchar(' ');
            putchar(text[star - pattern]);
            if (pair)
                putchar(text[star - pattern + 1]);
        }
        if (found)
            printf("\n");
    }
    fflush(stdout);
}

/* Strings that may hold 0 bytes, written as \\0 in the answer. */
static void odd(const char *text, int length)
{
    int i, where, error = phoneme_error(text, length, &where);

    printf("odd [");
    for (i = 0; i < length; i++)
        if (text[i] == 0)
            printf("\\0");
        else if (text[i] == 9)
            printf("\\t");
        else
            putchar(text[i]);
    printf("]: error %d actual %d\n", error, -where);
}

#define ODD(text) odd(text, sizeof(text) - 1)

/* Every symbol, and what may follow what. 33.2 crashes on some of these. */
static void alphabet(void)
{
    family("*");
    family("**");
    family("/*");
    family("AH*");
    family("*4");
    family("**4");
    family("/*4");
    family("AH*XX");
    ODD("DHIHSXX"); ODD("DHIHSXXIHZ"); ODD("DHIXS"); ODD("AXX"); ODD("AH10");
    ODD("AH123456789012"); ODD("AH 4"); ODD("AH4 4"); ODD("AH-4"); ODD("AH.4");
    ODD("AH4 AH4"); ODD("AH,AH"); ODD("AH(AH)AH"); ODD("AH,,AH"); ODD("...XX");
    ODD("  AH  AH  "); ODD("AH\tAH"); ODD("AH#AH"); ODD("STR"); ODD("SSSS");
    ODD("/HAH4/HAH4"); ODD("//"); ODD("HEH"); ODD("AHQAH"); ODD("AAA");
    ODD("THHXX"); ODD("SHH"); ODD("CHH"); ODD("NXG"); ODD("UWL"); ODD("ah");
    ODD("DHIHS IHZ xx AH."); ODD("DHIHS IHZ. XX"); ODD("AH4.  XX");
    ODD("AH. AH? AH# XX"); ODD("AH4.AHS4."); ODD("S XX"); ODD("  XX");
    ODD("AH\0"); ODD("AH\0\0\0"); ODD("AH.\0"); ODD("\0"); ODD("AH\0AH");
    ODD("AH\0XX");
}

static int done(struct narrator_rb *io)
{
    return io->message.io_Message.mn_Node.ln_Type == NT_REPLYMSG;
}

/* The fields added in V37, with and without the flag that enables them. */
static void extended(void)
{
    struct narrator_rb *io = request();

    memset(&io->F0enthusiasm, 0xee,
           sizeof(*io) - ((char *)&io->F0enthusiasm - (char *)io));
    io->flags = 0;
    ask("extended fields full of rubbish, without NEWIORB", io);
    io = request();
    io->centralize = 101;
    io->flags = 0;
    ask("centralize 101 without NEWIORB", io);
    FIELD("centralize 100, centphon null", centralize, 100);
    io = request();
    io->centralize = 50;
    io->centphon = (char *)"AH";
    ask("centralize 50, centphon AH", io);
    io = request();
    io->centralize = 50;
    io->centphon = (char *)"XX";
    ask("centralize 50, centphon XX", io);
    io = request();
    io->centralize = 50;
    io->centphon = (char *)"S";
    ask("centralize 50, centphon S", io);
    FIELD("centralize 0, centphon XX", centphon, (char *)"XX");
    {
        /* Every pair of letters that could be a phoneme, then odd strings. */
        static const char *odd[] = { "", "A", "ah", "AH4", "AHS", "AH ",
                                     " AH", "/H", "Q", "." };
        unsigned i;
        char name[3] = "AA";
        printf("centphon accepted:");
        for (i = 0; i < 26 * 26; i++) {
            name[0] = 'A' + i / 26;
            name[1] = 'A' + i % 26;
            io = request();
            io->centralize = 50;
            io->centphon = name;
            dev_send((struct IORequest *)io);
            if (dev_wait((struct IORequest *)io) == 0)
                printf(" %s", name);
        }
        printf("\n");
        for (i = 0; i < sizeof(odd) / sizeof(odd[0]); i++) {
            io = request();
            io->centralize = 50;
            io->centphon = (char *)odd[i];
            dev_send((struct IORequest *)io);
            printf("centphon [%s]: error %ld\n", odd[i],
                   (long)dev_wait((struct IORequest *)io));
        }
        io = request();
        io->centralize = 50;
        io->centphon = (char *)"XX";
        io->message.io_Data = (APTR)"XX";
        io->message.io_Length = 2;
        ask("wrong centphon and phoneme", io);
    }
    io = request();
    io->centralize = 101;
    io->volume = 99;
    ask("wrong volume and centralize", io);
    io = request();
    io->centralize = 101;
    io->nm_masks = 0;
    ask("wrong centralize and no masks", io);
    io = request();
    io->centralize = 101;
    io->message.io_Data = (APTR)"XX";
    io->message.io_Length = 2;
    ask("wrong centralize and phoneme", io);
    FIELD("enthusiasm 0", F0enthusiasm, 0);
    FIELD("enthusiasm 255", F0enthusiasm, 255);
    FIELD("perturb 255", F0perturb, 255);
    FIELD("F1adj 127", F1adj, 127);
    FIELD("F1adj -128", F1adj, -128);
    FIELD("A1adj 127", A1adj, 127);
    FIELD("articulate 255", articulate, 255);
    FIELD("AVbias 127", AVbias, 127);
    FIELD("priority -128", priority, -128);
}

/* A read that meets a write in the queue: of which opening, and is the device
 * stopped when they arrive? */
static void read_case(const char *what, struct Unit *unit, int stopped)
{
    static struct narrator_rb w;
    static struct mouth_rb m;
    int i;

    if (stopped)
        FIELD("units: stop", message.io_Command, CMD_STOP);
    w = *request();
    w.mouths = 1;
    m.voice = w;
    m.voice.message.io_Unit = unit;
    m.voice.message.io_Command = CMD_READ;
    m.voice.message.io_Message.mn_Length = sizeof(m);
    dev_send((struct IORequest *)&w);
    dev_send((struct IORequest *)&m);
    if (stopped) {
        pause_ticks(10);
        printf("units: %s: done while stopped %d\n", what, done(&m.voice));
        FIELD("units: start", message.io_Command, CMD_START);
    }
    dev_wait((struct IORequest *)&w);
    for (i = 0; i < 20 && !done(&m.voice); i++)
        pause_ticks(5);
    i = done(&m.voice);
    if (!i)
        call_io(-36, (struct IORequest *)&m);
    dev_wait((struct IORequest *)&m);
    printf("units: %s: came back %s error %d\n", what,
           i ? "by itself" : "only with AbortIO", m.voice.message.io_Error);
    fflush(stdout);
}

/* Programs older than V37 have a shorter request, 70 bytes and not 88, and look
 * for the mouth right after it. Prints at which byte of the read width and
 * height arrive. The lengths are those of mn_Length; flag is NDF_NEWIORB. */
static struct narrator_rb opened;

static int open_for_mouth(int length, int flag)
{
    memset(&opened, 0, sizeof(opened));
    opened.message.io_Message.mn_ReplyPort = port;
    opened.message.io_Message.mn_Length = length;
    opened.flags = flag;
    return dev_open((struct IORequest *)&opened, 0) == 0;
}

static void mouth_place(int write_length, int read_length, int flag)
{
    static struct narrator_rb w;
    static union {
        struct mouth_rb m;
        UBYTE byte[160];
    } r;
    static UBYTE changed[160];
    const int start = (UBYTE *)&r.m.voice.F0enthusiasm - r.byte;
    int n, i;

    w = opened;
    w.flags = flag;
    w.message.io_Message.mn_Length = write_length;
    w.message.io_Command = CMD_WRITE;
    w.message.io_Data = (APTR)HELLO;
    w.message.io_Length = sizeof(HELLO) - 1;
    w.ch_masks = masks;
    w.nm_masks = sizeof(masks);
    w.mouths = 1;
    memset(&r, 0, sizeof(r));
    memset(changed, 0, sizeof(changed));
    r.m.voice = w;
    memset(r.byte + start, 0, sizeof(r) - start);
    r.m.voice.message.io_Command = CMD_READ;
    r.m.voice.message.io_Message.mn_Length = read_length;
    dev_send((struct IORequest *)&w);
    for (n = 0; n < 500; n++) {
        dev_send((struct IORequest *)&r.m);
        if (dev_take((struct IORequest *)&r.m))
            break;
        for (i = start; i < (int)sizeof(r); i++)
            changed[i] |= r.byte[i];
    }
    dev_take((struct IORequest *)&w);
    printf("old mouths: write %d read %d flag %s: bytes", write_length,
           read_length, flag ? "yes" : "no");
    for (i = start; i < (int)sizeof(r); i++)
        if (changed[i])
            printf(" %d", i);
    printf("\n");
    fflush(stdout);
}

static void mouth_places(int both)
{
    const int flag = both ? NDF_NEWIORB : 0;
    int i;

    /* as a program of 1.3 does it */
    if (!open_for_mouth(70, 0))
        return;
    mouth_place(70, 74, 0);
    if (both)
        mouth_place(88, 92, 0);
    dev_close((struct IORequest *)&opened);
    if (!both || !open_for_mouth(88, flag))
        return;
    mouth_place(88, 92, flag);
    mouth_place(70, 74, flag);
    for (i = 70; i <= 100; i += 2)
        mouth_place(i, 92, 0);
    for (i = 48; i <= 100; i += 13)
        mouth_place(88, i, 0);
    dev_close((struct IORequest *)&opened);
}

/* Reads sent while a second write waits. */
static void reads_with_two_writes(int first, int second)
{
    static struct narrator_rb a, b;
    static struct mouth_rb m;
    int during_first = 0, during_second = 0, n;

    a = *request();
    a.mouths = first;
    b = a;
    b.mouths = second;
    m.voice = a;
    m.width = m.height = m.shape = m.sync = 0;
    m.voice.message.io_Command = CMD_READ;
    m.voice.message.io_Message.mn_Length = sizeof(m);
    dev_send((struct IORequest *)&a);
    dev_send((struct IORequest *)&b);
    for (n = 0; n < 500; n++) {
        dev_send((struct IORequest *)&m);
        if (dev_take((struct IORequest *)&m))
            break;
        if (done(&a))
            during_second++;
        else
            during_first++;
    }
    printf("two writes, mouths %d then %d: events in the first %s, in the "
           "second %s, last error %d, writes done %d %d\n", first, second,
           during_first ? "yes" : "no", during_second ? "yes" : "no",
           m.voice.message.io_Error, done(&a), done(&b));
    printf("# events %d %d\n", during_first, during_second);
    dev_take((struct IORequest *)&a);
    dev_take((struct IORequest *)&b);
    fflush(stdout);
}

/* How reads find their write: the unit that OpenDevice gives. */
static void units(void)
{
    static struct narrator_rb other;
    struct Device *device;

    other.message.io_Message.mn_ReplyPort = port;
    other.message.io_Message.mn_Length = sizeof(other);
    if (dev_open((struct IORequest *)&other, 0))
        return;
    device = other.message.io_Device;
    printf("units: two openings have the same unit %s\n",
           other.message.io_Unit == fresh.message.io_Unit ? "yes" : "no");
    read_case("read of the same opening", fresh.message.io_Unit, 0);
    read_case("read of another opening", other.message.io_Unit, 0);
    read_case("read of the same opening, stopped", fresh.message.io_Unit, 1);
    read_case("read of another opening, stopped", other.message.io_Unit, 1);
    dev_close((struct IORequest *)&other);
    printf("units: closing leaves the device pointer %s\n",
           other.message.io_Device == device ? "yes" : "no");
    fflush(stdout);
}

/* Speaks and reads the events until the device says there are no more. */
static void events(const char *what, UBYTE mouths, UBYTE flags)
{
    static struct narrator_rb w;
    static struct mouth_rb m;
    struct MsgPort *rport = CreateMsgPort();
    int reads = 0, words = 0, syllables = 0, shapes = 0, n = 0;
    UBYTE width = 0, height = 0;

    if (!rport)
        return;
    w = *request();
    w.message.io_Data = (APTR)"DHIHS IHZ AHMIY3GAH SPIY4KIHNX.";
    w.message.io_Length = 31;
    w.mouths = mouths;
    w.flags |= flags;
    memset(&m, 0, sizeof(m));
    m.voice = w;
    m.voice.message.io_Command = CMD_READ;
    m.voice.message.io_Message.mn_ReplyPort = rport;
    m.voice.message.io_Message.mn_Length = sizeof(m);
    dev_send((struct IORequest *)&w);
    printf("# %s:", what);
    for (;;) {
        m.sync = 0;
        dev_send((struct IORequest *)&m);
        if (dev_wait((struct IORequest *)&m) || ++n > 500)
            break;
        reads++;
        if (m.sync & NDF_WORDSYNC) words++;
        if (m.sync & NDF_SYLSYNC) syllables++;
        if (m.width != width || m.height != height) shapes++;
        width = m.width;
        height = m.height;
        if (reads <= 12)
            printf(" %u/%u/%u", m.width, m.height, m.sync);
    }
    printf("\n# %s: reads %d shapes %d\n", what, reads, shapes);
    printf("%s: shapes %s words %d syllables %d last error %d\n", what,
           shapes > 2 ? "yes" : "no", words, syllables,
           m.voice.message.io_Error);
    dev_wait((struct IORequest *)&w);
    printf("%s: write error %d actual %ld\n", what, w.message.io_Error,
           (long)w.message.io_Actual);
    DeleteMsgPort(rport);
    fflush(stdout);
}

/* Words and syllables in the order they come, and the widest opening of the
 * mouth: the replay is tests/host/test_speech_events.c. */
static void sequence(const char *text, int mouths)
{
    static struct narrator_rb w;
    static struct mouth_rb m;
    struct MsgPort *rport = CreateMsgPort();
    int n, width = 0, height = -1;

    if (!rport)
        return;
    w = *request();
    w.message.io_Data = (APTR)text;
    w.message.io_Length = strlen(text);
    w.mouths = mouths;
    if (!mouths)
        w.flags |= NDF_WORDSYNC | NDF_SYLSYNC;
    memset(&m, 0, sizeof(m));
    m.voice = w;
    m.voice.message.io_Command = CMD_READ;
    m.voice.message.io_Message.mn_ReplyPort = rport;
    m.voice.message.io_Message.mn_Length = sizeof(m);
    dev_send((struct IORequest *)&w);
    printf(mouths ? "mouth [%s]:" : "events [%s]:", text);
    for (n = 0; n < 500; n++) {
        m.sync = 0;
        dev_send((struct IORequest *)&m);
        if (dev_wait((struct IORequest *)&m))
            break;
        if (m.height > height) {
            width = m.width;
            height = m.height;
        }
        if (!mouths)
            printf(" %s%s", m.sync & NDF_WORDSYNC ? "W" : "",
                   m.sync & NDF_SYLSYNC ? "S" : "");
    }
    if (mouths)
        printf(" %d/%d", width, height);
    printf("\n");
    dev_wait((struct IORequest *)&w);
    DeleteMsgPort(rport);
    fflush(stdout);
}

static void sequences(void)
{
    static const char *const texts[] = { "", " ", ".", "-", "AH", "AH AH",
        "AH, AH", "AH. AH", "AH - AH", "(AH) AH", "AH# AH", "TEY4BUL",
        "BAH4TUN", "AYAX", "AEQAH", "AA4R", "KAA4RIHNX", "IHNDHAX",
        "STRIH4NXKTHS", "S", "S T K", "S AH", "AH S", "S T AH AH",
        "S T AH S AH", "AH S T AH", "AH S AH S AH AH", "S. AH", "S, AH",
        "B IY4 AH", "DHIHS IHZ AHMIY3GAH SPIY4KIHNX." };
    static const char *const vowels[] = { "AA", "AE", "AH", "AO", "AW", "AX",
        "AY", "EH", "ER", "EY", "IH", "IX", "IY", "OW", "OY", "UH", "UL",
        "UW", "M", "F", "S" };
    unsigned i;

    for (i = 0; i < sizeof(texts) / sizeof(texts[0]); i++)
        sequence(texts[i], 0);
    for (i = 0; i < sizeof(vowels) / sizeof(vowels[0]); i++)
        sequence(vowels[i], 1);
}

/* How long the original speaks at each rate: our rates are tuned on this, see
 * tests/host/test_voice_params.c. The words are those of
 * tests/texts/en-medium.txt. Every buffer is written twice, left and right. */
static void durations(void)
{
    static const char text[] =
    "DHIY OH4LD /HAA4RBOHR WAHZ KWAY4EHT IHN DHAX MOH4RNIHNX, "
    "AEND TUW4 FAY4V SMAO4L BOW4TS WEY3TIXD FOHR DHAX TAY4D.";
    static const UWORD rates[] = { 40, 60, 80, 110, 150, 200, 250, 300, 350,
                                   400 };
    unsigned i;

    for (i = 0; i < sizeof(rates) / sizeof(rates[0]); i++) {
        struct narrator_rb *io = request();
        io->message.io_Data = (APTR)text;
        io->message.io_Length = sizeof(text) - 1;
        io->rate = rates[i];
        audio_bytes = 0;
        ahi_samples = 0;
        dev_send((struct IORequest *)io);
        dev_wait((struct IORequest *)io);
        /* PAL clock: 3546895 Hz; in steps that fit 32 bits */
        printf("voice: rate %u lasts %lu ms\n", rates[i],
               ahi_samples ? ahi_samples * 10 / 221
                           : audio_bytes / 2 * audio_period / 3547);
    }
    fflush(stdout);
}

/* What stops, waits or cancels speech that is queued. */
static void queue(void)
{
    static struct narrator_rb a, b, c;

    c = *request();
    c.message.io_Command = CMD_STOP;
    ask("queue: stop", &c);
    a = *request();
    b = *request();
    dev_send((struct IORequest *)&a);
    dev_send((struct IORequest *)&b);
    pause_ticks(10);
    printf("queue: while stopped, done %d %d\n", done(&a), done(&b));
    {
        call_io(-36, (struct IORequest *)&b);
        pause_ticks(10);
        printf("queue: AbortIO of the second: done %d error %d\n", done(&b),
               b.message.io_Error);
    }
    c = *request();
    c.message.io_Command = CMD_START;
    ask("queue: start", &c);
    dev_wait((struct IORequest *)&a);
    printf("queue: first after start: error %d actual %ld\n",
           a.message.io_Error, (long)a.message.io_Actual);
    dev_wait((struct IORequest *)&b); /* answered or not: off the port */

    c = *request();
    c.message.io_Command = CMD_STOP;
    ask("queue: stop again", &c);
    a = *request();
    b = *request();
    dev_send((struct IORequest *)&a);
    dev_send((struct IORequest *)&b);
    pause_ticks(10);
    c = *request();
    c.message.io_Command = CMD_FLUSH;
    ask("queue: flush", &c);
    pause_ticks(10);
    printf("queue: after flush, done %d %d errors %d %d\n", done(&a), done(&b),
           a.message.io_Error, b.message.io_Error);
    dev_wait((struct IORequest *)&a); /* off the port before they are */
    dev_wait((struct IORequest *)&b); /* used again */
    c = *request();
    c.message.io_Command = CMD_RESET;
    ask("queue: reset", &c);
    ask("queue: plain after reset", request());
    fflush(stdout);
}

int main(int argc, char **argv)
{
    static struct narrator_rb first;
    LONG error;

    if (argc > 2 && strcmp(argv[1], "-d") == 0) {
        device_name = argv[2];
    } else if (argc > 1 && !load(argv[1])) {
        fprintf(stderr, "narrator_oracle: cannot load %s\n", argv[1]);
        return 20;
    }
    port = CreateMsgPort();
    if (!port)
        return 20;
    atexit(free_port);

    /* Opening: what is refused, what is filled in. */
    memset(&first, 0xee, sizeof(first));
    memset(&first.message, 0, sizeof(first.message));
    first.message.io_Message.mn_ReplyPort = port;
    first.message.io_Message.mn_Length = sizeof(first);
    first.flags = 0;
    error = dev_open((struct IORequest *)&first, 1);
    printf("open unit 1: error %ld\n", (long)error);
    if (!error)
        dev_close((struct IORequest *)&first);
    first.message.io_Error = 0;
    error = dev_open((struct IORequest *)&first, 0);
    printf("open unit 0: error %ld\n", (long)error);
    if (error)
        return 20;
    printf("version %d\n", first.message.io_Device->dd_Library.lib_Version);
    printf("defaults: rate %u pitch %u mode %u sex %u volume %u sampfreq %u "
           "mouths %u\n", first.rate, first.pitch, first.mode, first.sex,
           first.volume, first.sampfreq, first.mouths);
    printf("extended without NEWIORB: enthusiasm %u perturb %u articulate %u "
           "priority %d\n", first.F0enthusiasm, first.F0perturb,
           first.articulate, first.priority);
    if (first.message.io_Device->dd_Library.lib_Version >= 37) {
        dev_close((struct IORequest *)&first);
        first.flags = NDF_NEWIORB;
        dev_open((struct IORequest *)&first, 0);
        printf("extended with NEWIORB: enthusiasm %u perturb %u F %d %d %d "
               "A %d %d %d articulate %u centralize %u centphon %s AV %d AF %d "
               "priority %d flags %u\n", first.F0enthusiasm, first.F0perturb,
               first.F1adj, first.F2adj, first.F3adj, first.A1adj, first.A2adj,
               first.A3adj, first.articulate, first.centralize,
               first.centphon ? "set" : "null", first.AVbias, first.AFbias,
               first.priority, first.flags);
    }
    fflush(stdout);
    fresh = first;

    ask("plain", request());
    FIELD("rate 39", rate, 39);
    FIELD("rate 40", rate, 40);
    FIELD("rate 400", rate, 400);
    FIELD("rate 401", rate, 401);
    FIELD("pitch 64", pitch, 64);
    FIELD("pitch 65", pitch, 65);
    FIELD("pitch 320", pitch, 320);
    FIELD("pitch 321", pitch, 321);
    FIELD("mode 1", mode, 1);
    FIELD("mode 2", mode, 2);
    FIELD("mode 3", mode, 3);
    FIELD("sex 1", sex, 1);
    FIELD("sex 2", sex, 2);
    FIELD("volume 0", volume, 0);
    FIELD("volume 65", volume, 65);
    FIELD("sampfreq 4999", sampfreq, 4999);
    FIELD("sampfreq 5000", sampfreq, 5000);
    FIELD("sampfreq 28000", sampfreq, 28000);
    FIELD("sampfreq 28001", sampfreq, 28001);
    FIELD("nm_masks 0", nm_masks, 0);
    FIELD("centralize 101", centralize, 101);
    FIELD("length 0", message.io_Length, 0);
    FIELD("length -1", message.io_Length, (ULONG)-1);

    /* Several errors at once: which one is reported first. */
    {
        struct narrator_rb *io = request();
        static const char *left[] = { "all", "-rate", "-pitch", "-mode",
                                      "-sex", "-sampfreq", "-volume" };
        int i;
        for (i = 0; i < 7; i++) {
            char what[40];
            io = request();
            io->message.io_Data = (APTR)"XX";
            io->message.io_Length = 2;
            if (i < 1) io->rate = 1;
            if (i < 2) io->pitch = 1;
            if (i < 3) io->mode = 9;
            if (i < 4) io->sex = 9;
            if (i < 5) io->sampfreq = 1;
            if (i < 6) io->volume = 99;
            sprintf(what, "wrong together %s", left[i]);
            ask(what, io);
        }
    }

    /* Which of the later checks comes first. */
    {
        struct narrator_rb *io = request();
        io->message.io_Data = (APTR)"XX";
        io->message.io_Length = 2;
        io->nm_masks = 0;
        ask("no masks and wrong phoneme", io);
        io = request();
        io->volume = 99;
        io->nm_masks = 0;
        ask("wrong volume and no masks", io);
        io = request();
        io->rate = 1;
        io->nm_masks = 0;
        ask("wrong rate and no masks", io);
    }
    if (first.message.io_Device->dd_Library.lib_Version >= 37)
        extended();

    phonemes("");
    phonemes(" ");
    phonemes(".");
    phonemes("/HEH4LOW");
    phonemes("/heh4low.");
    phonemes("DHIHS IHZ AHMIY3GAH SPIY4KIHNX.");
    phonemes("XX");
    phonemes("DHIHS XX IHZ.");
    phonemes("DHIHS IHZ #.");
    phonemes("DHIHS 4 IHZ.");
    phonemes("DHIHS IHZ, (AH TEH4ST) - OW4KEY?");

    if (first.message.io_Device->dd_Library.lib_Version >= 37)
        alphabet();

    /* Commands that are not CMD_WRITE. */
    {
        static const struct { UWORD command; const char *name; } c[] = {
            { CMD_INVALID, "CMD_INVALID" }, { CMD_UPDATE, "CMD_UPDATE" },
            { CMD_CLEAR, "CMD_CLEAR" }, { CMD_NONSTD, "CMD_NONSTD" },
            { 100, "command 100" }, { CMD_STOP, "CMD_STOP" },
            { CMD_START, "CMD_START" }, { CMD_FLUSH, "CMD_FLUSH" },
            { CMD_RESET, "CMD_RESET" } };
        unsigned i;
        for (i = 0; i < sizeof(c) / sizeof(c[0]); i++)
            FIELD(c[i].name, message.io_Command, c[i].command);
        ask("plain again", request());
    }
    {
        static struct mouth_rb m;
        m.voice = *request();
        m.voice.message.io_Command = CMD_READ;
        m.voice.message.io_Message.mn_Length = sizeof(m);
        ask("CMD_READ without write", &m.voice);
    }
    events("mouths", 1, 0);
    events("no mouths", 0, 0);
    if (first.message.io_Device->dd_Library.lib_Version >= 37) {
        events("word sync", 0, NDF_WORDSYNC);
        events("syllable sync", 0, NDF_SYLSYNC);
        events("mouths and sync", 1, NDF_WORDSYNC | NDF_SYLSYNC);
        sequences();
    }
    units();
    mouth_places(first.message.io_Device->dd_Library.lib_Version >= 37);
    if (first.message.io_Device->dd_Library.lib_Version >= 37) {
        reads_with_two_writes(1, 1);
        reads_with_two_writes(1, 0);
        reads_with_two_writes(0, 1);
    }
    queue();
    if (direct) {
        durations();
        printf("# silent audio writes: %lu\n", audio_writes + ahi_writes);
        if (ahi_errors)
            printf("wrong requests to AHI: %d\n", ahi_errors);
    }
    dev_close((struct IORequest *)&first);
    if (direct && !end_worker())
        printf("the worker did not end\n");
    printf("end\n");
    return 0;
}
