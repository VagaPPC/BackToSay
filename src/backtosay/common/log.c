/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The debug log, on the worker's side. Its lines wait in memory and go to
 * the file only when the worker has nothing better to do: writing a disk in
 * the middle of a sentence would make the holes in the sound that the log
 * is there to show. Off unless ENV:BackToSay/Debug exists. */
#include <dos/dos.h>
#include <exec/execbase.h>
#include <exec/memory.h>
#include <proto/dos.h>
#include <proto/exec.h>

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "debug_log.h"
#include "internal.h"
#include "version.h"

#define CHECK_MS 1000 /* how often the settings are read again, at most */

int log_enabled, log_text;
static struct bts_log_settings settings;
static struct bts_log pending;
static ULONG checked;
static int ever_checked;
static char raw[256]; /* the settings as they were read */

static void stamp(char *to, int room)
{
    struct DateStamp now;

    DateStamp(&now);
    /* The bounds are those of a day; the compiler cannot know them. */
    snprintf(to, (size_t)room, "%02d:%02d:%02d.%02d",
             (int)(now.ds_Minute / 60 % 24), (int)(now.ds_Minute % 60),
             (int)(now.ds_Tick / TICKS_PER_SECOND % 60),
             (int)(now.ds_Tick % TICKS_PER_SECOND * 100 / TICKS_PER_SECOND));
}

void log_line(const char *format, ...)
{
    char line[400], time[16];
    va_list args;

    va_start(args, format);
    vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    stamp(time, sizeof(time));
    bts_log_add(&pending, "%s %s", time, line);
}

/* The name of the program that sent a request, from its reply port. */
const char *log_task_of(const struct IOStdReq *io)
{
    const struct MsgPort *port = io->io_Message.mn_ReplyPort;
    const struct Task *task;

    if (port == NULL || (port->mp_Flags & PF_ACTION) != PA_SIGNAL)
        return "?";
    task = port->mp_SigTask;
    if (task == NULL || task->tc_Node.ln_Name == NULL)
        return "?";
    return (const char *)task->tc_Node.ln_Name;
}

#ifdef __amigaos4__
static const char *cpu(void)
{
    CONST_STRPTR model = NULL;

    GetCPUInfoTags(GCIT_ModelString, &model, TAG_DONE);
    return model != NULL ? (const char *)model : "PowerPC";
}

static const char *fpu(void)
{
    return "in the CPU";
}
#else
static const char *cpu(void)
{
    const UWORD f = ((struct ExecBase *)SysBase)->AttnFlags;

    if (f & (1 << 10))
        return "68080";
    if (f & AFF_68060)
        return "68060";
    if (f & AFF_68040)
        return "68040";
    if (f & AFF_68030)
        return "68030";
    if (f & AFF_68020)
        return "68020";
    return "68000/010";
}

static const char *fpu(void)
{
    const UWORD f = ((struct ExecBase *)SysBase)->AttnFlags;

    if (f & AFF_FPU40)
        return "in the CPU";
    if (f & AFF_68882)
        return "68882";
    if (f & AFF_68881)
        return "68881";
    return "none";
}
#endif

/* Version of a library or device in memory, without opening it. */
static void version_of(struct List *list, const char *name)
{
    struct Library *lib;

    Forbid();
    lib = (struct Library *)FindName(list, (CONST_STRPTR)name);
    if (lib != NULL) {
        char id[60];
        const char *s = lib->lib_IdString ? (const char *)lib->lib_IdString
                                          : "";
        int i;

        for (i = 0; i < (int)sizeof(id) - 1 && s[i] >= ' '; i++)
            id[i] = s[i];
        id[i] = 0;
        Permit();
        LOG("%s %d.%d in memory: %s", name, lib->lib_Version,
            lib->lib_Revision, id);
        return;
    }
    Permit();
    LOG("%s: not in memory", name);
}

static void header(void)
{
    struct ExecBase *const exec = (struct ExecBase *)SysBase;
    struct Library *v = OpenLibrary((CONST_STRPTR)"version.library", 0);
    struct DateStamp now;
    char date[LEN_DATSTRING] = "";
    struct DateTime dt;

    DateStamp(&now);
    memset(&dt, 0, sizeof(dt));
    dt.dat_Stamp = now;
    dt.dat_Format = FORMAT_DOS;
    dt.dat_StrDate = (STRPTR)date;
    DateToStr(&dt);
    LOG("---- BackToSay debug log on, %s, settings: %s", date, raw);
    /* the time of the build tells apart trial builds of one commit */
    LOG("backtosay.library " BTS_VERSION_TEXT ", made " __DATE__ " " __TIME__
        ", for %s",
#if defined(__amigaos4__) || defined(__MORPHOS__)
        "PowerPC"
#elif defined(__HAVE_68881__)
        "an FPU"
#else
        "no FPU"
#endif
    );
    LOG("Kickstart %d.%d, Workbench %d.%d, CPU %s, FPU %s",
        exec->LibNode.lib_Version, exec->LibNode.lib_Revision,
        v ? v->lib_Version : 0, v ? v->lib_Revision : 0, cpu(), fpu());
    if (v != NULL)
        CloseLibrary(v);
    LOG("memory free: chip %lu, fast %lu, largest block %lu",
        (unsigned long)AvailMem(MEMF_CHIP), (unsigned long)AvailMem(MEMF_FAST),
        (unsigned long)AvailMem(MEMF_ANY | MEMF_LARGEST));
    version_of(&exec->DeviceList, "narrator.device");
    version_of(&exec->LibList, "translator.library");
    version_of(&exec->DeviceList, "ahi.device");
    LOG("texts in the log: %s", settings.text ? "yes (TEXT)" : "no");
}

/* NULL: no settings, the log is off. */
static const char *read_settings(void)
{
    BPTR fh = Open((CONST_STRPTR)BTS_LOG_VAR, MODE_OLDFILE);
    LONG got;

    if (fh == 0)
        return NULL;
    got = Read(fh, raw, sizeof(raw) - 1);
    Close(fh);
    raw[got > 0 ? got : 0] = 0;
    if (got > 0 && raw[got - 1] == '\n')
        raw[got - 1] = 0;
    return raw;
}

static void take_notes(void);

void log_check(int at_once)
{
    const ULONG now = play_ticks();
    const char *s;
    int was = log_enabled;

    if (log_enabled)
        take_notes(); /* soon, so that the lines keep their order */
    if (!at_once && ever_checked && play_ms(now - checked) < CHECK_MS)
        return;
    ever_checked = 1;
    checked = now;
    s = read_settings();
    if (s == NULL) {
        if (was) {
            LOG("---- debug log off");
            log_flush();
        }
        log_enabled = log_text = bts->log_on = 0;
        return;
    }
    if (!was) {
        bts_log_parse(s, &settings);
        log_enabled = 1;
        log_text = settings.text;
        bts->log_on = 1;
        header();
    }
}

void log_start(void)
{
    bts_log_clear(&pending);
    ever_checked = 0;
    log_enabled = log_text = 0;
    log_check(1);
    LOG("worker started");
}

static const char *command_name(UWORD command)
{
    static const char *const names[] = {
        "CMD_INVALID", "CMD_RESET", "CMD_READ", "CMD_WRITE", "CMD_UPDATE",
        "CMD_CLEAR", "CMD_STOP", "CMD_START", "CMD_FLUSH"
    };

    return command < 9 ? names[command] : "unknown command";
}

static void take_notes(void)
{
    static const char *const kinds[] = {
        "open", "close", "", "AbortIO of a ", "", "Say", "Say"
    };

    for (;;) {
        struct bts_note n;
        ULONG lost;

        Forbid();
        if (bts->note_out == bts->note_in) {
            lost = bts->notes_lost;
            bts->notes_lost = 0;
            Permit();
            if (lost > 0)
                LOG("%lu notes of the programs lost", (unsigned long)lost);
            return;
        }
        n = bts->notes[bts->note_out];
        bts->note_out = (bts->note_out + 1) % BTS_NOTES;
        Permit();
        n.task[sizeof(n.task) - 1] = 0;
        n.text[sizeof(n.text) - 1] = 0;
        switch (n.kind) {
        case NOTE_OPEN:
            LOG("open by \"%s\": %ld %s", n.task, (long)n.error,
                bts_log_error(n.error));
            break;
        case NOTE_CLOSE:
            LOG("close by \"%s\"", n.task);
            break;
        case NOTE_SAY:
        case NOTE_SAY_TEXT:
            if (n.kind == NOTE_SAY_TEXT && !log_text)
                LOG("Say: (%d characters, TEXT is off)", (int)strlen(n.text));
            else
                LOG("Say: %s", n.text);
            break;
        case NOTE_ABORT:
            LOG("%s%s by \"%s\" unit %08lx", kinds[n.kind],
                command_name(n.command), n.task, (unsigned long)n.unit);
            break;
        default:
            LOG("%s %u by \"%s\" unit %08lx: %ld %s",
                command_name(n.command), (unsigned)n.command, n.task,
                (unsigned long)n.unit, (long)n.error,
                bts_log_error(n.error));
            break;
        }
    }
}

/* Appends the lines; a file grown past its size becomes .old. */
void log_flush(void)
{
    BPTR fh;
    LONG size;
    unsigned long lost;

    if (log_enabled)
        take_notes();
    if (pending.used == 0)
        return;
    fh = Open((CONST_STRPTR)settings.file, MODE_READWRITE);
    if (fh != 0) {
#ifdef __amigaos4__
        ChangeFilePosition(fh, 0, OFFSET_END);
        size = (LONG)GetFilePosition(fh);
#else
        Seek(fh, 0, OFFSET_END);
        size = Seek(fh, 0, OFFSET_CURRENT);
#endif
        if (size > 0 && size + pending.used > settings.size) {
            char old[BTS_LOG_FILE_ROOM + 4];

            Close(fh);
            snprintf(old, sizeof(old), "%s.old", settings.file);
#ifdef __amigaos4__
            Delete((CONST_STRPTR)old);
#else
            DeleteFile((CONST_STRPTR)old);
#endif
            Rename((CONST_STRPTR)settings.file, (CONST_STRPTR)old);
            fh = Open((CONST_STRPTR)settings.file, MODE_NEWFILE);
        }
    }
    lost = pending.lost;
    if (fh != 0) {
        Write(fh, pending.lines, pending.used);
        Close(fh);
    } else { /* nowhere to write: these lines are gone */
        int i;

        for (i = 0; i < pending.used; i++)
            lost += pending.lines[i] == '\n';
    }
    bts_log_clear(&pending);
    if (lost > 0 && log_enabled)
        LOG("%lu lines lost: the log was full or could not be written",
            lost);
}

void log_end(void)
{
    LOG("worker ends");
    log_flush();
    bts->log_on = 0;
    log_enabled = 0;
}
