/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The callers' side: what BeginIO() and AbortIO() of narrator.device do in the
 * program that calls them. No request is ever quick (NAR-020). */
#include <dos/dostags.h>
#include <exec/errors.h>
#include <proto/dos.h>
#include <proto/exec.h>

#include "internal.h"

/* espeak-ng needs about 50 KB: docs/espeak-libc.md. */
#define STACK (96 * 1024)
#define OLD_REQUEST 70 /* size of struct narrator_rb before V37 */

/* For the debug log, in Forbid(): the worker writes it later. When the notes
 * are full the newest are lost, and counted. */
void bts_note(struct bts_base *base, int kind, UWORD command, LONG error,
              APTR unit, const char *text)
{
    const UWORD next = (base->note_in + 1) % BTS_NOTES;
    struct bts_note *n;
    const char *who = (const char *)FindTask(NULL)->tc_Node.ln_Name;
    int i;

    if (!base->log_on)
        return;
    if (next == base->note_out) {
        base->notes_lost++;
        return;
    }
    n = &base->notes[base->note_in];
    n->kind = (UBYTE)kind;
    n->command = command;
    n->error = error;
    n->unit = unit;
    for (i = 0; who && who[i] && i < (int)sizeof(n->task) - 1; i++)
        n->task[i] = who[i];
    n->task[i] = 0;
    for (i = 0; text && text[i] && i < (int)sizeof(n->text) - 1; i++)
        n->text[i] = text[i];
    n->text[i] = 0;
    base->note_in = next;
    if (base->worker != NULL)
        Signal(&base->worker->pr_Task, BTS_WAKE);
}

void bts_reply(struct IOStdReq *io, LONG error)
{
    io->io_Error = error;
    ReplyMsg(&io->io_Message);
}

static int same_unit(struct MinList *list, struct Unit *unit)
{
    struct IOStdReq *io;

    for (io = FIRST(list); IS_NODE(io); io = NEXT(io))
        if (unit == NULL || io->io_Unit == unit)
            return 1;
    return 0;
}

/* Does a write of this opening speak or wait? NULL: of any. */
static int writing(struct bts_base *base, struct Unit *unit)
{
    struct job *job;

    for (job = FIRST(&base->jobs); IS_NODE(job); job = NEXT(job))
        if (unit == NULL || job->io->message.io_Unit == unit)
            return 1;
    return same_unit(&base->writes, unit);
}

/* In Forbid(), when a write has gone: the reads that followed it learn that
 * its speech is over (NAR-030, NAR-031). */
void bts_answer_reads(struct bts_base *base)
{
    struct IOStdReq *io, *next;

    for (io = FIRST(&base->reads); (next = NEXT(io)) != NULL; io = next)
        if (!writing(base, io->io_Unit)) {
            Remove(&io->io_Message.mn_Node);
            bts_reply(io, ND_NoWrite);
        }
}

/* Where struct mouth_rb has its own fields: right after the request, which the
 * programs older than V37 have shorter (NAR-053). */
static UBYTE *mouth_of(struct IOStdReq *read, const struct narrator_rb *write)
{
    return (UBYTE *)read +
           (write->message.io_Message.mn_Length >= sizeof(struct narrator_rb)
                ? sizeof(struct narrator_rb) : OLD_REQUEST);
}

/* In Forbid(), when the present shape has changed or there is a new read.
 * One read is answered for each change (NAR-056). */
void bts_give_event(struct bts_base *base)
{
    struct job *job = FIRST(&base->jobs), *later;
    struct IOStdReq *io;

    if (!IS_NODE(job) || job->shape == 0 || job->aborted)
        return;
    /* reads follow the last write of their opening (NAR-055) */
    for (later = NEXT(job); IS_NODE(later); later = NEXT(later))
        if (later->io->message.io_Unit == job->io->message.io_Unit)
            return;
    if (same_unit(&base->writes, job->io->message.io_Unit))
        return;
    for (io = FIRST(&base->reads); IS_NODE(io); io = NEXT(io)) {
        UBYTE *mouth = mouth_of(io, job->io);
        UBYTE sync = job->sync;

        if (io->io_Unit != job->io->message.io_Unit)
            continue;
        /* mouth[2] is "shape", which the header tells programs not to touch:
         * it remembers what this read returned last */
        if ((job->wanted & BTS_SYNC_MOUTH) && mouth[2] != job->shape) {
            mouth[0] = job->shape >> 4;
            mouth[1] = job->shape & 15;
            mouth[2] = job->shape;
            sync |= BTS_SYNC_MOUTH;
        }
        if (sync == 0)
            continue;
        mouth[3] = sync;
        job->sync = 0;
        Remove(&io->io_Message.mn_Node);
        bts_reply(io, 0);
        return;
    }
}

static void refuse_all(struct MinList *list)
{
    struct IOStdReq *io;

    while ((io = (struct IOStdReq *)RemHead((struct List *)list)) != NULL)
        bts_reply(io, IOERR_ABORTED);
}

/* NAR-018, NAR-023. The worker answers for the writes it is working on. */
static void flush(struct bts_base *base)
{
    struct job *job;

    refuse_all(&base->reads);
    for (job = FIRST(&base->jobs); IS_NODE(job); job = NEXT(job))
        job->aborted = 1;
    refuse_all(&base->writes);
}

/* At once, even while it makes sound at the priority of the programs. */
static void wake(struct bts_base *base)
{
    if (base->worker->pr_Task.tc_Node.ln_Pri < BTS_HIGH)
        SetTaskPri(&base->worker->pr_Task, BTS_HIGH);
    Signal(&base->worker->pr_Task, BTS_WAKE);
}

void bts_begin(struct bts_base *base, struct IOStdReq *io)
{
    LONG error = 0;

    io->io_Flags &= ~IOF_QUICK;
    io->io_Message.mn_Node.ln_Type = NT_MESSAGE;
    io->io_Error = 0;
    Forbid();
    switch (io->io_Command) {
    case CMD_WRITE:
        io->io_Actual = 0;
        AddTail((struct List *)&base->writes, &io->io_Message.mn_Node);
        wake(base);
        Permit();
        return;
    case CMD_READ:
        if (writing(base, NULL)) {
            AddTail((struct List *)&base->reads, &io->io_Message.mn_Node);
            bts_give_event(base);
            Permit();
            return;
        }
        error = ND_NoWrite;
        break;
    case CMD_STOP:
        base->stopped = 1;
        wake(base);
        break;
    case CMD_RESET:
        flush(base);
        /* fall through */
    case CMD_START:
        base->stopped = 0;
        wake(base);
        break;
    case CMD_FLUSH:
        flush(base);
        wake(base);
        break;
    case CMD_UPDATE:
    case CMD_CLEAR:
        break;
    default:
        error = ND_Unimpl;
        break;
    }
    bts_note(base, io->io_Command == CMD_READ ? NOTE_READ : NOTE_COMMAND,
             io->io_Command, error, io->io_Unit, NULL);
    Permit();
    bts_reply(io, error);
}

/* TRN-014: only the worker may call espeak-ng. SIGF_SINGLE is free whenever
 * a task is not waiting for a semaphore. */
LONG bts_translate_call(struct bts_base *base, const char *in, LONG length,
                        char *out, LONG room, struct bts_accent_state *accent,
                        int check)
{
    struct translation t;

    t.caller = FindTask(NULL);
    t.in = in;
    t.length = length;
    t.out = out;
    t.room = room;
    t.accent = accent;
    t.check = check;
    t.result = 0;
    t.done = 0;
    SetSignal(0, SIGF_SINGLE);
    Forbid();
    if (base->state != BTS_READY) { /* nobody attached: TRN-015 */
        Permit();
        if (check < 0 && room > 0)
            out[0] = 0;
        return 0;
    }
    AddTail((struct List *)&base->translations, (struct Node *)&t);
    wake(base);
    Permit();
    while (!t.done)
        Wait(SIGF_SINGLE);
    return t.result;
}

static int remove_from(struct MinList *list, struct IOStdReq *io)
{
    struct IOStdReq *i;

    for (i = FIRST(list); IS_NODE(i); i = NEXT(i))
        if (i == io) {
            Remove(&io->io_Message.mn_Node);
            bts_reply(io, IOERR_ABORTED);
            return 1;
        }
    return 0;
}

/* NAR-017, NAR-022, NAR-024. A request that is not here has been answered. */
LONG bts_abort(struct bts_base *base, struct IOStdReq *io)
{
    struct job *job;

    Forbid();
    bts_note(base, NOTE_ABORT, io->io_Command, 0, io->io_Unit, NULL);
    if (remove_from(&base->writes, io)) {
        bts_answer_reads(base);
    } else if (!remove_from(&base->reads, io)) {
        for (job = FIRST(&base->jobs); IS_NODE(job); job = NEXT(job))
            if (&job->io->message == io) {
                job->aborted = 1;
                wake(base);
            }
    }
    Permit();
    return 0;
}

static LONG start_worker(struct bts_base *base)
{
    struct Task *me = FindTask(NULL);
#ifdef __amigaos4__
    struct Library *DOSBase;
    struct DOSIFace *IDOS; /* the one of the C library is not open here */
#else
    struct DosLibrary *DOSBase;
#endif
    struct TagItem tags[] = {
        { NP_Entry, (ULONG)bts_worker },
#ifdef __MORPHOS__
        { NP_CodeType, CODETYPE_PPC }, /* the worker is native code */
        { NP_PPCStackSize, STACK },
#endif
        { NP_Name, (ULONG)"BackToSay" },
        { NP_StackSize, STACK },
        { NP_Priority, BTS_HIGH },
        { NP_CurrentDir, 0 },
#ifdef __amigaos4__
        { NP_ProgramDir, 0 },
#else
        { NP_HomeDir, 0 },
#endif
        { NP_CopyVars, FALSE },
        { NP_ConsoleTask, 0 },
        { NP_WindowPtr, (ULONG)-1 }, /* never ask for a disk */
        { TAG_DONE, 0 }
    };

    if (me->tc_Node.ln_Type != NT_PROCESS) /* dos.library needs one */
        return IOERR_OPENFAIL;
    DOSBase = (void *)OpenLibrary((CONST_STRPTR) "dos.library", 39);
    if (DOSBase == NULL)
        return IOERR_OPENFAIL;
#ifdef __amigaos4__
    IDOS = (struct DOSIFace *)GetInterface(DOSBase, (CONST_STRPTR)"main", 1,
                                           NULL);
    if (IDOS == NULL) {
        CloseLibrary(DOSBase);
        return IOERR_OPENFAIL;
    }
#endif
    bts_reset_data(base);
    base->starter = me;
    base->stopped = 0;
    base->start_error = 0;
    base->state = BTS_STARTING;
    base->worker = CreateNewProc(tags);
    if (base->worker == NULL) {
        base->state = BTS_IDLE;
        base->start_error = ND_NoMem;
    }
    while (base->state == BTS_STARTING)
        Wait(SIGF_SINGLE);
#ifdef __amigaos4__
    DropInterface((struct Interface *)IDOS);
#endif
    CloseLibrary((struct Library *)DOSBase);
    return base->start_error;
}

LONG bts_attach(struct bts_base *base)
{
    LONG error = 0;

    ObtainSemaphore(&base->starting);
    if (base->state == BTS_IDLE)
        error = start_worker(base);
    Forbid();
    bts_note(base, NOTE_OPEN, 0, error, NULL, NULL);
    Permit();
    ReleaseSemaphore(&base->starting);
    return error;
}
