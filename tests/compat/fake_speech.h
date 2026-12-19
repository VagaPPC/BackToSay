/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* A fake narrator.device and translator.library that print every call, for
 * the questions to Say (say_oracle.c) and to SPEAK: (speak_oracle.c): the
 * answers then do not depend on the phonemes, and the originals can be
 * compared with ours. install() puts them in place of the real ones. */
#ifndef BACKTOSAY_FAKE_SPEECH_H
#define BACKTOSAY_FAKE_SPEECH_H

#include <stdio.h>
#include <string.h>

#include <devices/narrator.h>
#include <exec/execbase.h>
#include <exec/memory.h>
#include <proto/exec.h>

#define TRANSLATOR "translator.library"
/* If set, told with Ctrl-F when the device or the library is closed: a
 * handler closes them in its own process. */
static struct Task *fake_waiter;
#define NARRATOR "narrator.device"

static void show(const char *s, long length)
{
    long i;

    putchar('[');
    for (i = 0; i < length && (length >= 0 || s[i]); i++) {
        const unsigned char c = (unsigned char)s[i];
        if (length < 0 && c == 0)
            break;
        if (c < 32 || c > 126)
            printf("\\x%02x", c);
        else
            putchar(c);
    }
    putchar(']');
}

/* ------------------------------------------------ fake translator.library */

/* The jump table grows down from the base: entry 5 is at -6. */
struct vector {
    UWORD jmp;
    APTR function;
} __attribute__((packed));

/* Translate, and Devitt's TranslateAs, LoadAccent and SetAccent, which
 * only questions to ours use, with lib_Version 45. */
static struct {
    struct vector vector[8];
    struct Library lib;
} translator;

/* Copies the text in capitals; when it does not fit, stops after the last
 * whole word and returns minus where the next one starts, as the real one. */
static LONG fake_translate(CONST_STRPTR in __asm("a0"), LONG length __asm("d0"),
                           STRPTR out __asm("a1"), LONG room __asm("d1"))
{
    LONG i, n = 0, cut = 0, from = 0;

    printf("  translate length %ld room %ld ", (long)length, (long)room);
    show((const char *)in, length);
    for (i = 0; i < length && in[i]; i++) {
        if (n + 1 >= room) {
            if (cut == 0)
                cut = n;
            break;
        }
        out[n++] = in[i] >= 'a' && in[i] <= 'z' ? in[i] - 32 : in[i];
        if (in[i] == ' ') {
            cut = n;
            from = i + 1;
        }
    }
    if (i < length && in[i]) {
        if (room > 0)
            out[cut < room ? cut : room - 1] = 0;
        printf(" -> %ld\n", -(long)from);
        return -from;
    }
    if (room > 0)
        out[n] = 0;
    printf(" -> 0\n");
    return 0;
}

static LONG fake_translate_as(CONST_STRPTR in __asm("a0"),
                              LONG length __asm("d0"), STRPTR out __asm("a1"),
                              LONG room __asm("d1"),
                              CONST_STRPTR accent __asm("a2"))
{
    printf("  as %s:", (const char *)accent);
    return fake_translate(in, length, out, room);
}

/* every accent is installed but Polish */
static LONG fake_load_accent(CONST_STRPTR accent __asm("a0"))
{
    const int there = strcmp((const char *)accent, "polski") != 0;

    printf("  loadaccent %s -> %d\n", (const char *)accent, there);
    return there;
}

static struct Library *fake_open(void)
{
    translator.lib.lib_OpenCnt++;
    return &translator.lib;
}

static LONG fake_nothing(void)
{
    return 0;
}

static LONG fake_close(void)
{
    translator.lib.lib_OpenCnt--;
    if (fake_waiter != NULL)
        Signal(fake_waiter, SIGBREAKF_CTRL_F);
    return 0;
}

/* --------------------------------------------------- fake narrator.device */

static struct {
    struct vector vector[6];
    struct Device dev;
} narrator;

static void fill_in(struct narrator_rb *io)
{
    io->rate = DEFRATE;
    io->pitch = DEFPITCH;
    io->mode = DEFMODE;
    io->sex = DEFSEX;
    io->volume = DEFVOL;
    io->sampfreq = DEFFREQ;
    io->mouths = 0;
}

/* DoIO(), SendIO() or BeginIO(): no program can tell, so not printed. */
static void request(struct narrator_rb *io)
{
    struct IOStdReq *m = &io->message;

    if (m->io_Command != CMD_WRITE)
        printf("  command %d", m->io_Command);
    else {
        printf("  write length %ld rate %d pitch %d mode %d sex %d volume %d "
               "sampfreq %d mouths %d masks %d flags %d size %d ",
               (long)m->io_Length, io->rate, io->pitch, io->mode, io->sex,
               io->volume, io->sampfreq, io->mouths, io->nm_masks,
               io->flags, m->io_Message.mn_Length);
        show((const char *)m->io_Data, (long)m->io_Length);
        m->io_Actual = m->io_Length;
    }
    putchar('\n');
    m->io_Error = m->io_Command == CMD_READ ? ND_NoWrite : 0;
}

static void fake_begin(struct narrator_rb *io __asm("a1"))
{
    request(io);
    if (!(io->message.io_Flags & IOF_QUICK))
        ReplyMsg(&io->message.io_Message);
}

/* ------------------------------------------------- exec, for the fakes */

static APTR exec_open_lib, exec_old_open_lib, exec_close_lib;
static APTR exec_open_dev, exec_close_dev, exec_do, exec_send, exec_check,
    exec_wait_io, exec_abort;

static ULONG call(APTR f, ULONG d0, ULONG d1, APTR a0, APTR a1)
{
    register struct ExecBase *a6 __asm("a6") = SysBase;
    register ULONG rd0 __asm("d0") = d0;
    register ULONG rd1 __asm("d1") = d1;
    register APTR ra0 __asm("a0") = a0;
    register APTR ra1 __asm("a1") = a1;
    register APTR a2 __asm("a2") = f;

    __asm volatile("jsr (%5)" : "+r"(rd0), "+r"(rd1), "+a"(ra0), "+a"(ra1)
                   : "r"(a6), "a"(a2) : "cc", "memory");
    return rd0;
}

static struct Library *my_open_lib(STRPTR name __asm("a1"),
                                   ULONG version __asm("d0"))
{
    if (strcmp((char *)name, TRANSLATOR) == 0) {
        printf("  open %s version %lu\n", TRANSLATOR, (unsigned long)version);
        return fake_open();
    }
    return (struct Library *)call(exec_open_lib, version, 0, NULL, name);
}

static struct Library *my_old_open_lib(STRPTR name __asm("a1"))
{
    if (strcmp((char *)name, TRANSLATOR) == 0) {
        printf("  open %s, old call\n", TRANSLATOR);
        return fake_open();
    }
    return (struct Library *)call(exec_old_open_lib, 0, 0, NULL, name);
}

static APTR my_close_lib(struct Library *lib __asm("a1"))
{
    if (lib == &translator.lib) {
        printf("  close %s\n", TRANSLATOR);
        fake_close();
        return NULL;
    }
    return (APTR)call(exec_close_lib, 0, 0, NULL, lib);
}

static int ours(struct IORequest *io)
{
    return io != NULL && io->io_Device == &narrator.dev;
}

static LONG my_open_dev(STRPTR name __asm("a0"), ULONG unit __asm("d0"),
                        struct IORequest *io __asm("a1"),
                        ULONG flags __asm("d1"))
{
    if (strcmp((char *)name, NARRATOR) != 0)
        return (BYTE)call(exec_open_dev, unit, flags, name, io);
    printf("  open %s unit %lu flags %lu\n", NARRATOR, (unsigned long)unit,
           (unsigned long)flags);
    narrator.dev.dd_Library.lib_OpenCnt++;
    io->io_Device = &narrator.dev;
    io->io_Unit = (struct Unit *)&narrator; /* anything not NULL */
    io->io_Error = 0;
    fill_in((struct narrator_rb *)io);
    return 0;
}

static void my_close_dev(struct IORequest *io __asm("a1"))
{
    if (!ours(io)) {
        call(exec_close_dev, 0, 0, NULL, io);
        return;
    }
    printf("  close %s\n", NARRATOR);
    narrator.dev.dd_Library.lib_OpenCnt--;
    io->io_Device = NULL;
    if (fake_waiter != NULL)
        Signal(fake_waiter, SIGBREAKF_CTRL_F);
}

static LONG my_do(struct IORequest *io __asm("a1"))
{
    if (!ours(io))
        return (BYTE)call(exec_do, 0, 0, NULL, io);
    io->io_Flags = IOF_QUICK;
    request((struct narrator_rb *)io);
    return io->io_Error;
}

static void my_send(struct IORequest *io __asm("a1"))
{
    if (!ours(io)) {
        call(exec_send, 0, 0, NULL, io);
        return;
    }
    io->io_Flags = 0;
    request((struct narrator_rb *)io);
    ReplyMsg(&io->io_Message);
}

static struct IORequest *my_check(struct IORequest *io __asm("a1"))
{
    if (!ours(io))
        return (struct IORequest *)call(exec_check, 0, 0, NULL, io);
    return (io->io_Flags & IOF_QUICK) ||
           io->io_Message.mn_Node.ln_Type == NT_REPLYMSG ? io : NULL;
}

static LONG my_wait_io(struct IORequest *io __asm("a1"))
{
    if (!ours(io))
        return (BYTE)call(exec_wait_io, 0, 0, NULL, io);
    if (io->io_Flags & IOF_QUICK)
        return io->io_Error;
    while (io->io_Message.mn_Node.ln_Type != NT_REPLYMSG)
        Wait(1UL << io->io_Message.mn_ReplyPort->mp_SigBit);
    Forbid();
    Remove(&io->io_Message.mn_Node);
    Permit();
    return io->io_Error;
}

static LONG my_abort(struct IORequest *io __asm("a1"))
{
    if (!ours(io))
        return call(exec_abort, 0, 0, NULL, io);
    printf("  abortio\n");
    return 0;
}

static void jump(struct vector *v, APTR f)
{
    v->jmp = 0x4ef9; /* jmp address */
    v->function = f;
}

static void install(void)
{
    struct Library *exec = (struct Library *)SysBase;

    /* entry i of the table: Open, Close, Expunge, Reserved, the first */
    jump(&translator.vector[7], (APTR)fake_open);
    jump(&translator.vector[6], (APTR)fake_close);
    jump(&translator.vector[5], (APTR)fake_nothing);
    jump(&translator.vector[4], (APTR)fake_nothing);
    jump(&translator.vector[3], (APTR)fake_translate);
    jump(&translator.vector[2], (APTR)fake_translate_as);
    jump(&translator.vector[1], (APTR)fake_load_accent);
    jump(&translator.vector[0], (APTR)fake_nothing);
    translator.lib.lib_Node.ln_Name = (char *)TRANSLATOR;
    translator.lib.lib_Version = 37;
    translator.lib.lib_NegSize = sizeof(translator.vector);
    jump(&narrator.vector[5], (APTR)fake_nothing); /* opened by exec only */
    jump(&narrator.vector[4], (APTR)fake_nothing);
    jump(&narrator.vector[3], (APTR)fake_nothing);
    jump(&narrator.vector[2], (APTR)fake_nothing);
    jump(&narrator.vector[1], (APTR)fake_begin);
    jump(&narrator.vector[0], (APTR)my_abort);
    narrator.dev.dd_Library.lib_Node.ln_Name = (char *)NARRATOR;
    narrator.dev.dd_Library.lib_Version = 37;
    narrator.dev.dd_Library.lib_NegSize = sizeof(narrator.vector);
    CacheClearU();

    exec_old_open_lib = SetFunction(exec, -408, (ULONG (*)())my_old_open_lib);
    exec_close_lib = SetFunction(exec, -414, (ULONG (*)())my_close_lib);
    exec_open_dev = SetFunction(exec, -444, (ULONG (*)())my_open_dev);
    exec_close_dev = SetFunction(exec, -450, (ULONG (*)())my_close_dev);
    exec_do = SetFunction(exec, -456, (ULONG (*)())my_do);
    exec_send = SetFunction(exec, -462, (ULONG (*)())my_send);
    exec_check = SetFunction(exec, -468, (ULONG (*)())my_check);
    exec_wait_io = SetFunction(exec, -474, (ULONG (*)())my_wait_io);
    exec_abort = SetFunction(exec, -480, (ULONG (*)())my_abort);
    exec_open_lib = SetFunction(exec, -552, (ULONG (*)())my_open_lib);
}

#endif
