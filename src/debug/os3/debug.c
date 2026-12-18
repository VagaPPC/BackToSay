/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* BackToSay-Debug: turns the debug log of BackToSay on and off. From
 * Workbench a double click switches it, with the tooltypes FILE, SIZE and
 * TEXT of its icon; from the Shell: BackToSay-Debug [ON|OFF] [FILE=name]
 * [SIZE=bytes] [TEXT]. It only writes ENV:BackToSay/Debug, which the worker
 * of backtosay.library reads (src/core/debug_log.h): nothing in ENVARC:,
 * so a restart turns the log off. No C library: exec, dos, icon and
 * intuition only. */
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <exec/execbase.h>
#include <intuition/intuition.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/icon.h>
#include <proto/intuition.h>
#include <workbench/startup.h>

#include "../../backtosay/common/backtosay.h"
#include "../../core/debug_log.h"
#include "../../version.h"

#define DIR "ENV:BackToSay"

/* The program starts at its first instruction: jump to start(). */
__asm("\t.text\n\tjra _start\n");

struct ExecBase *SysBase;
struct DosLibrary *DOSBase;
struct Library *IconBase;
struct IntuitionBase *IntuitionBase;

static char settings[BTS_LOG_FILE_ROOM + 40];
static char file[BTS_LOG_FILE_ROOM];
static LONG size = BTS_LOG_DEFAULT_SIZE;
static int text;

static int length_of(const char *s)
{
    int n = 0;

    while (s[n])
        n++;
    return n;
}

static char *put(char *to, const char *end, const char *s)
{
    while (*s && to < end)
        *to++ = *s++;
    return to;
}

static char *put_number(char *to, const char *end, LONG n)
{
    char digits[12];
    int i = 0;

    do
        digits[i++] = (char)('0' + n % 10);
    while ((n /= 10) > 0 && i < 11);
    while (i > 0 && to < end)
        *to++ = digits[--i];
    return to;
}

static void copy_file(const char *name)
{
    int i;

    for (i = 0; name[i] && i < BTS_LOG_FILE_ROOM - 1; i++)
        file[i] = name[i];
    file[i] = 0;
}

/* The words of debug_log.h: FILE="name" SIZE=bytes TEXT. */
static void make_settings(void)
{
    char *to = settings, *const end = settings + sizeof(settings) - 2;

    to = put(to, end, "FILE=\"");
    to = put(to, end, file);
    to = put(to, end, "\" SIZE=");
    to = put_number(to, end, size);
    if (text)
        to = put(to, end, " TEXT");
    *to++ = '\n';
    *to = 0;
}

static int is_on(void)
{
    BPTR lock = Lock((CONST_STRPTR)BTS_LOG_VAR, ACCESS_READ);

    if (lock == 0)
        return 0;
    UnLock(lock);
    return 1;
}

static int turn_on(void)
{
    BPTR fh, lock;
    LONG n = length_of(settings);

    lock = CreateDir((CONST_STRPTR)DIR); /* fails if it is there: fine */
    if (lock != 0)
        UnLock(lock);
    fh = Open((CONST_STRPTR)BTS_LOG_VAR, MODE_NEWFILE);
    if (fh == 0)
        return 0;
    if (Write(fh, settings, n) != n) {
        Close(fh);
        DeleteFile((CONST_STRPTR)BTS_LOG_VAR);
        return 0;
    }
    Close(fh);
    return 1;
}

static int turn_off(void)
{
    return DeleteFile((CONST_STRPTR)BTS_LOG_VAR) || !is_on();
}

/* So that the log goes on or off before the next sentence. Only if the
 * library is in memory: loading it for this would be silly. */
static void reload(void)
{
    struct Library *engine = NULL;

    Forbid();
    if (FindName(&SysBase->LibList, (CONST_STRPTR)BTS_LIBRARY) != NULL)
        engine = OpenLibrary((CONST_STRPTR)BTS_LIBRARY, 45);
    Permit();
    if (engine != NULL) {
        bts_call_reload(engine);
        CloseLibrary(engine);
    }
}

static void tell(struct WBStartup *wb, const char *message)
{
    if (wb == NULL) {
        PutStr((CONST_STRPTR)message);
        PutStr((CONST_STRPTR)"\n");
        return;
    }
    if (IntuitionBase != NULL) {
        struct EasyStruct es = { sizeof(struct EasyStruct), 0,
                                 (UBYTE *)"BackToSay-Debug",
                                 (UBYTE *)"%s", (UBYTE *)"OK" };

        EasyRequest(NULL, &es, NULL, (ULONG)message);
    }
}

static void read_tooltypes(struct WBStartup *wb)
{
    struct WBArg *arg = &wb->sm_ArgList[0];
    struct DiskObject *icon;
    BPTR old;
    STRPTR value;

    if (IconBase == NULL)
        return;
    old = CurrentDir(arg->wa_Lock);
    icon = GetDiskObject((STRPTR)arg->wa_Name);
    CurrentDir(old);
    if (icon == NULL)
        return;
    value = FindToolType(icon->do_ToolTypes, (STRPTR)"FILE");
    if (value != NULL && *value)
        copy_file((const char *)value);
    value = FindToolType(icon->do_ToolTypes, (STRPTR)"SIZE");
    if (value != NULL && StrToLong(value, &size) <= 0)
        size = BTS_LOG_DEFAULT_SIZE;
    text = FindToolType(icon->do_ToolTypes, (STRPTR)"TEXT") != NULL;
    FreeDiskObject(icon);
}

/* 1: on, 0: off, -1: switch. */
static int read_arguments(void)
{
    enum { A_ON, A_OFF, A_FILE, A_SIZE, A_TEXT, A_COUNT };
    LONG a[A_COUNT] = { 0 };
    struct RDArgs *args = ReadArgs((CONST_STRPTR)"ON/S,OFF/S,FILE/K,SIZE/K/N,TEXT/S",
                                   a, NULL);
    int want = -1;

    if (args == NULL)
        return -2;
    if (a[A_ON])
        want = 1;
    if (a[A_OFF])
        want = 0;
    if (a[A_FILE])
        copy_file((const char *)a[A_FILE]);
    if (a[A_SIZE])
        size = *(LONG *)a[A_SIZE];
    text = a[A_TEXT] != 0;
    FreeArgs(args);
    return want;
}

static LONG run(struct WBStartup *wb)
{
    char message[BTS_LOG_FILE_ROOM + 200], *to = message;
    char *const end = message + sizeof(message) - 1;
    int want;

    copy_file(BTS_LOG_DEFAULT_FILE);
    if (wb != NULL) {
        read_tooltypes(wb);
        want = -1;
    } else {
        want = read_arguments();
        if (want == -2) {
            PrintFault(IoErr(), (CONST_STRPTR)"BackToSay-Debug");
            return RETURN_ERROR;
        }
    }
    if (size < BTS_LOG_MIN_SIZE)
        size = BTS_LOG_MIN_SIZE;
    if (want == -1)
        want = !is_on();
    if (!want) {
        if (!turn_off()) {
            tell(wb, "The debug log of BackToSay could not be turned off: "
                     "ENV:BackToSay/Debug cannot be deleted.");
            return RETURN_ERROR;
        }
        reload();
        tell(wb, "The debug log of BackToSay is off.");
        return RETURN_OK;
    }
    make_settings();
    if (!turn_on()) {
        tell(wb, "The debug log of BackToSay could not be turned on: "
                 "ENV:BackToSay/Debug cannot be written.");
        return RETURN_ERROR;
    }
    reload();
    to = put(to, end, "The debug log of BackToSay is on.\nIt is written to ");
    to = put(to, end, file);
    to = put(to, end, text ? ",\nwith the texts that are spoken."
                           : ",\nwithout the texts that are spoken.");
    to = put(to, end, "\nIt goes off again at the next restart,"
                      "\nor with BackToSay-Debug once more.");
    *to = 0;
    tell(wb, message);
    return RETURN_OK;
}

LONG start(void)
{
    struct Process *me;
    struct WBStartup *wb = NULL;
    LONG rc = RETURN_FAIL;

    SysBase = *(struct ExecBase **)4;
    me = (struct Process *)FindTask(NULL);
    if (me->pr_CLI == 0) {
        WaitPort(&me->pr_MsgPort);
        wb = (struct WBStartup *)GetMsg(&me->pr_MsgPort);
    }
    DOSBase = (struct DosLibrary *)OpenLibrary((CONST_STRPTR)"dos.library", 37);
    IconBase = OpenLibrary((CONST_STRPTR)"icon.library", 37);
    IntuitionBase = (struct IntuitionBase *)OpenLibrary(
        (CONST_STRPTR)"intuition.library", 37);
    if (DOSBase != NULL)
        rc = run(wb);
    if (IntuitionBase != NULL)
        CloseLibrary((struct Library *)IntuitionBase);
    if (IconBase != NULL)
        CloseLibrary(IconBase);
    if (DOSBase != NULL)
        CloseLibrary((struct Library *)DOSBase);
    if (wb != NULL) {
        Forbid(); /* our code stays until Workbench has the reply */
        ReplyMsg(&wb->sm_Message);
    }
    return rc;
}

static const char version[] __attribute__((used)) =
    "$VER: BackToSay-Debug " BTS_VERSION_TEXT;
