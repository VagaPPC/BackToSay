/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* speak-handler: what is written to SPEAK: is spoken by narrator.device
 * after translator.library, a sentence at a time (SPK-001 to SPK-012).
 * dos.library starts one for each Open, as the DeviceNode keeps no task, so
 * several may run at once on the same code: everything lives in the struct
 * speaker of each one. No C library and no dos.library: packets are
 * answered with exec. */
#include "handler.h"

#include <devices/narrator.h>
#include <dos/dos.h>
#include <exec/memory.h>
#include <proto/exec.h>

#include "../../core/accents.h"
#include "../../core/languages.h"
#include "../../core/speak_stream.h"
#include "../../say/common/exec_calls.h"
#include "../../say/common/speech.h"

#ifndef ACTION_DIE /* only among the obsolete names on OS4 */
#define ACTION_DIE 5
#endif

#define ROOM 2040 /* phonemes of one write, as 37.4 */

struct speaker {
    struct Process *me;
    struct MsgPort *port;
    struct narrator_rb io;
    struct Library *translator;
    struct bts_speak_stream stream;
    int language, checked;  /* the language of the last piece, installed */
    char *converted;        /* a piece in the set of its language */
    LONG converted_room;
    char phonemes[ROOM];
    char typed[2 * BTS_SPEAK_ROOM + 1]; /* c1: a piece with its commands */
};

static UBYTE masks[] = { 3, 5, 10, 12 };

static void reply(struct speaker *s, struct DosPacket *p, LONG res1, LONG res2)
{
    struct MsgPort *to = p->dp_Port;

    p->dp_Res1 = res1;
    p->dp_Res2 = res2;
    p->dp_Port = &s->me->pr_MsgPort;
    PutMsg(to, p->dp_Link);
}

static struct DosPacket *next_packet(struct speaker *s)
{
    struct Message *m;

    while ((m = GetMsg(&s->me->pr_MsgPort)) == NULL)
        WaitPort(&s->me->pr_MsgPort);
    return (struct DosPacket *)m->mn_Node.ln_Name;
}

static LONG length_of(const char *text)
{
    LONG n = 0;

    while (text[n])
        n++;
    return n;
}

static void write_phonemes(struct speaker *s, LONG length)
{
    const struct bts_speak_options *o = &s->stream.options;

    if (length <= 0)
        return;
    s->io.rate = (UWORD)o->rate;
    s->io.pitch = (UWORD)o->pitch;
    s->io.mode = o->robot ? ROBOTICF0 : NATURALF0;
    s->io.sex = o->female ? FEMALE : MALE;
    s->io.message.io_Command = CMD_WRITE;
    s->io.message.io_Data = s->phonemes;
    s->io.message.io_Length = length;
    DoIO((struct IORequest *)&s->io);
}

/* SPK-009: a language of ours, installed, with Devitt's functions;
 * English if it is not installed; -1, Translate() chooses. */
static int language_of(struct speaker *s)
{
    const int wanted = s->stream.options.language;

    if (wanted < 0 || s->translator->lib_Version < 42)
        return -1;
    if (wanted != s->checked) {
        s->checked = wanted;
        s->language = bts_speech_installed(s->translator, wanted)
                          ? wanted : BTS_ENGLISH;
    }
    return s->language;
}

/* SPK-004: a piece is spoken before the write or the close that holds it
 * is answered. */
static void speak(struct speaker *s, const char *text, LONG length)
{
    LONG done = 0;
    int language;

    if (s->stream.options.phonemes) { /* SPK-008 */
        if (length > ROOM - 1)
            length = ROOM - 1;
        CopyMem((APTR)text, s->phonemes, length);
        s->phonemes[length] = 0;
        write_phonemes(s, length);
        return;
    }
    if (s->stream.options.commands) { /* SPK-013 */
        length = bts_typed_commands(text, length, s->typed, sizeof(s->typed));
        text = s->typed;
    }
    language = language_of(s);
    text = bts_speech_charset(-1, language, text, &length, &s->converted,
                              &s->converted_room);
    while (done < length) {
        const LONG code = bts_speech_translate(
            s->translator, language, (CONST_STRPTR)text + done,
            length - done, (STRPTR)s->phonemes, ROOM);

        write_phonemes(s, length_of(s->phonemes));
        if (code >= 0 || -code <= 0)
            return;
        done += -code;
    }
}

static void speak_ready(struct speaker *s, int all)
{
    const char *piece;
    long length;

    while (bts_speak_next(&s->stream, all, &piece, &length))
        speak(s, piece, length);
}

/* SPK-001: the options of the name, "SPEAK:opt/f/s200", a BSTR. */
static void open_name(struct speaker *s, BSTR name)
{
    const UBYTE *n = BADDR(name);
    struct bts_speak_options o;

    bts_speak_defaults(&o);
    if (n != NULL)
        bts_speak_name(&o, (const char *)n + 1, n[0]);
    bts_speak_start(&s->stream, &o);
}

static int open_all(struct speaker *s)
{
    s->translator = OpenLibrary((STRPTR)"translator.library", 0);
    if (s->translator == NULL)
        return 0;
    s->port = bts_new_port();
    if (s->port == NULL)
        return 0;
    s->io.message.io_Message.mn_ReplyPort = s->port;
    s->io.message.io_Message.mn_Length = sizeof(s->io);
    if (OpenDevice((STRPTR)"narrator.device", 0, (struct IORequest *)&s->io,
                   0) != 0) {
        s->io.message.io_Device = NULL;
        return 0;
    }
    s->io.ch_masks = masks;
    s->io.nm_masks = sizeof(masks);
    return 1;
}

static void close_all(struct speaker *s)
{
    if (s->io.message.io_Device != NULL)
        CloseDevice((struct IORequest *)&s->io);
    if (s->port != NULL)
        bts_free_port(s->port);
    if (s->translator != NULL)
        CloseLibrary(s->translator);
    FreeVec(s->converted);
}

void speak_handler(struct Process *me, struct DosPacket *startup)
{
    struct speaker *s = bts_alloc(sizeof(*s), 1);
    struct DosPacket *p;
    int running = 1, opened = 0;

    if (s == NULL) {
        struct speaker none;

        none.me = me;
        reply(&none, startup, DOSFALSE, ERROR_NO_FREE_STORE);
        return;
    }
    s->me = me;
    s->checked = -1;
    /* SPK-001: nothing is opened before this reply. dos.library keeps its
     * list of devices locked until it comes, and our narrator.device starts
     * a worker that reads LIBS: and ENV:, which need that list: waiting
     * for it here would stop every program that looks up a path. */
    reply(s, startup, DOSTRUE, 0);
    while (running) {
        p = next_packet(s);
        switch (p->dp_Type) {
        case ACTION_FINDOUTPUT: { /* SPK-001, SPK-010 */
            struct FileHandle *fh = BADDR(p->dp_Arg1);

            if (!open_all(s)) {
                reply(s, p, DOSFALSE, ERROR_OBJECT_NOT_FOUND);
                running = 0;
                break;
            }
            open_name(s, (BSTR)p->dp_Arg3);
            fh->fh_Arg1 = (LONG)s;
#ifdef __amigaos4__
            fh->fh_Interactive = DOSTRUE;
#elif defined(__MORPHOS__)
            fh->fh_Port = DOSTRUE; /* interactive; a LONG here */
#else
            fh->fh_Port = (struct MsgPort *)DOSTRUE; /* interactive */
#endif
            opened = 1;
            reply(s, p, DOSTRUE, 0);
            break;
        }
        case ACTION_WRITE: { /* SPK-004, SPK-011 */
            const char *data = (const char *)p->dp_Arg2;
            const LONG length = p->dp_Arg3;
            LONG at = 0;

            while (at < length) {
                at += bts_speak_add(&s->stream, data + at, length - at);
                speak_ready(s, 0);
            }
            /* SPK-005: a write that ends a line ends its sentence too, so
             * that what is written a line at a time is heard at once */
            if (length > 0 && (data[length - 1] == '\n' ||
                               data[length - 1] == '\r'))
                speak_ready(s, 1);
            reply(s, p, length, 0);
            break;
        }
        case ACTION_END:
            speak_ready(s, 1);
            reply(s, p, DOSTRUE, 0);
            running = 0;
            break;
        case ACTION_FINDINPUT: /* SPK-010: only for writing; the open fails */
        case ACTION_FINDUPDATE:
            reply(s, p, DOSFALSE, ERROR_ACTION_NOT_KNOWN);
            running = 0;
            break;
        case ACTION_DIE:
            reply(s, p, DOSTRUE, 0);
            running = 0;
            break;
        default: /* a Lock, say: no Open follows it, and no ACTION_END */
            reply(s, p, DOSFALSE, ERROR_ACTION_NOT_KNOWN);
            running = opened;
            break;
        }
    }
    close_all(s);
    FreeVec(s);
}
