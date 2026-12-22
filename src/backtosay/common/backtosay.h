/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The private interface of backtosay.library, for narrator.device and
 * translator.library of the same release. Programs must not use it. */
#ifndef BACKTOSAY_BACKTOSAY_H
#define BACKTOSAY_BACKTOSAY_H

#include <exec/io.h>
#include <exec/libraries.h>
#include "../../core/accents.h"

#define BTS_LIBRARY "backtosay.library"

/* Loads the engine and starts its process, if needed. 0, or the error for
 * OpenDevice(). Once for every opening of the library, before the others. */
#define BTS_LVO_ATTACH (-30)
/* BeginIO() and AbortIO() of narrator.device. io_Unit only tells one opening
 * from another. */
#define BTS_LVO_BEGIN (-36)
#define BTS_LVO_ABORT (-42)
/* Translate() of translator.library: the same registers, and A2 the accent
 * state of the opening (accents.h; NULL: the preferences), which the
 * in-text commands change. The worker does it, so the caller waits for it.
 * After BTS_LVO_ATTACH. */
#define BTS_LVO_TRANSLATE (-48)
/* A line for the debug log, from Say: A0 the line, D0 1 if it holds a text
 * of the user, written only with TEXT. Nothing when the log is off. */
#define BTS_LVO_LOG (-54)
/* The preferences program has written new settings: the
 * worker reads them before the next sentence, not a second later. */
#define BTS_LVO_RELOAD (-60)
/* D0 a language of languages.h: 1 if it is installed (English always), for
 * LoadAccent() and SetAccent(). After BTS_LVO_ATTACH. */
#define BTS_LVO_LANGUAGE (-66)
/* The measured speed of this computer: ms to make 1024 ms of the plain
 * voice, -1 before the worker has measured enough, for the warning of the
 * preferences. Since build 41 of 45.0: call it only when lib_NegSize
 * reaches it (bts_has_speed), as earlier trials have no such slot. */
#define BTS_LVO_SPEED (-72)

/* io_Unit of narrator.device: one for every opening (NAR-001); number is
 * the unit opened, 0 for phonemes or 1 for text (U1-001). */
struct bts_unit {
    struct Unit unit;
    UWORD number;
};

/* The start of the library base, for our tests: how many times the sound ran
 * out in the middle of a write since the library was loaded. */
struct bts_counters {
    struct Library lib;
    UWORD pad;
    ULONG holes;
};

#ifdef __amigaos4__
/* AmigaOS 4: through the interface "main" made by sfdc from backtosay.sfd.
 * The caller holds the library open, so its main interface stays. The
 * methods are libcall: the compiler passes the interface itself. */
#include <exec/interfaces.h>
#include <interfaces/backtosay.h>

static inline struct BackToSayIFace *bts_iface(struct Library *base)
{
    return (struct BackToSayIFace *)((struct ExtendedLibrary *)(
        (UBYTE *)base + base->lib_PosSize))->MainIFace;
}

static inline LONG bts_call(struct Library *base, LONG lvo,
                            struct IORequest *io)
{
    struct BackToSayIFace *const i = bts_iface(base);

    switch (lvo) {
    case BTS_LVO_ATTACH:
        return i->Attach();
    case BTS_LVO_BEGIN:
        i->Begin((struct IOStdReq *)io);
        return 0;
    case BTS_LVO_ABORT:
        return i->Abort((struct IOStdReq *)io);
    }
    return 0;
}

static inline LONG bts_call_translate(struct Library *base, CONST_STRPTR in,
                                      LONG length, STRPTR out, LONG room,
                                      struct bts_accent_state *accent)
{
    struct BackToSayIFace *const i = bts_iface(base);

    return i->Translate(in, length, out, room, accent);
}

static inline LONG bts_call_language(struct Library *base, LONG language)
{
    struct BackToSayIFace *const i = bts_iface(base);

    return i->Language(language);
}

static inline void bts_call_log(struct Library *base, CONST_STRPTR line,
                                LONG private)
{
    struct BackToSayIFace *const i = bts_iface(base);

    i->Log(line, private);
}

/* The library of AmigaOS 4 has had Speed() since its first build. */
static inline int bts_has_speed(const struct Library *base)
{
    (void)base;
    return 1;
}

static inline LONG bts_call_speed(struct Library *base)
{
    struct BackToSayIFace *const i = bts_iface(base);

    return i->Speed();
}

static inline void bts_call_reload(struct Library *base)
{
    struct BackToSayIFace *const i = bts_iface(base);

    i->Reload();
}
#elif defined(__MORPHOS__)
/* MorphOS: the arguments in the registers of the 68k emulation, then a jump
 * to the offset, as the inline calls of the SDK do; a native library takes
 * them from there, a 68k one runs under emulation. */
#include <emul/emulinterface.h>
#include <emul/emulregs.h>

static inline LONG bts_call(struct Library *base, LONG lvo,
                            struct IORequest *io)
{
    REG_A1 = (ULONG)io;
    REG_A6 = (ULONG)base;
    return (LONG)(*MyEmulHandle->EmulCallDirectOS)(lvo);
}

static inline LONG bts_call_translate(struct Library *base, CONST_STRPTR in,
                                      LONG length, STRPTR out, LONG room,
                                      struct bts_accent_state *accent)
{
    REG_A0 = (ULONG)in;
    REG_D0 = (ULONG)length;
    REG_A1 = (ULONG)out;
    REG_D1 = (ULONG)room;
    REG_A2 = (ULONG)accent;
    REG_A6 = (ULONG)base;
    return (LONG)(*MyEmulHandle->EmulCallDirectOS)(BTS_LVO_TRANSLATE);
}

static inline LONG bts_call_language(struct Library *base, LONG language)
{
    REG_D0 = (ULONG)language;
    REG_A6 = (ULONG)base;
    return (LONG)(*MyEmulHandle->EmulCallDirectOS)(BTS_LVO_LANGUAGE);
}

static inline void bts_call_log(struct Library *base, CONST_STRPTR line,
                                LONG private)
{
    REG_A0 = (ULONG)line;
    REG_D0 = (ULONG)private;
    REG_A6 = (ULONG)base;
    (void)(*MyEmulHandle->EmulCallDirectOS)(BTS_LVO_LOG);
}

static inline int bts_has_speed(const struct Library *base)
{
    return base->lib_NegSize >= -BTS_LVO_SPEED;
}

static inline LONG bts_call_speed(struct Library *base)
{
    REG_A6 = (ULONG)base;
    return (LONG)(*MyEmulHandle->EmulCallDirectOS)(BTS_LVO_SPEED);
}

static inline void bts_call_reload(struct Library *base)
{
    REG_A6 = (ULONG)base;
    (void)(*MyEmulHandle->EmulCallDirectOS)(BTS_LVO_RELOAD);
}
#else
static inline LONG bts_call(struct Library *base, LONG lvo,
                            struct IORequest *io)
{
    register struct Library *a6 __asm("a6") = base;
    register struct IORequest *a1 __asm("a1") = io;
    register APTR a0 __asm("a0") = (APTR)((char *)base + lvo);
    register LONG d0 __asm("d0");

    __asm volatile("jsr (%1)" : "=r"(d0), "+a"(a0), "+a"(a1) : "a"(a6)
                   : "d1", "cc", "memory");
    return d0;
}

static inline LONG bts_call_translate(struct Library *base, CONST_STRPTR in,
                                      LONG length, STRPTR out, LONG room,
                                      struct bts_accent_state *accent)
{
    register struct Library *a6 __asm("a6") = base;
    register CONST_STRPTR a0 __asm("a0") = in;
    register LONG d0 __asm("d0") = length;
    register STRPTR a1 __asm("a1") = out;
    register LONG d1 __asm("d1") = room;
    register struct bts_accent_state *a2 __asm("a2") = accent;

    __asm volatile("jsr -48(%%a6)" : "+r"(d0), "+a"(a0), "+a"(a1), "+r"(d1),
                   "+a"(a2) : "a"(a6) : "cc", "memory");
    return d0;
}

static inline LONG bts_call_language(struct Library *base, LONG language)
{
    register struct Library *a6 __asm("a6") = base;
    register LONG d0 __asm("d0") = language;

    __asm volatile("jsr -66(%%a6)" : "+r"(d0) : "a"(a6)
                   : "d1", "a0", "a1", "cc", "memory");
    return d0;
}

static inline void bts_call_log(struct Library *base, CONST_STRPTR line,
                                LONG private)
{
    register struct Library *a6 __asm("a6") = base;
    register CONST_STRPTR a0 __asm("a0") = line;
    register LONG d0 __asm("d0") = private;

    __asm volatile("jsr -54(%%a6)" : "+r"(d0), "+a"(a0)
                   : "a"(a6) : "d1", "a1", "cc", "memory");
}

static inline int bts_has_speed(const struct Library *base)
{
    return base->lib_NegSize >= -BTS_LVO_SPEED;
}

static inline LONG bts_call_speed(struct Library *base)
{
    register struct Library *a6 __asm("a6") = base;
    register LONG d0 __asm("d0");

    __asm volatile("jsr -72(%%a6)" : "=r"(d0) : "a"(a6)
                   : "d1", "a0", "a1", "cc", "memory");
    return d0;
}

static inline void bts_call_reload(struct Library *base)
{
    register struct Library *a6 __asm("a6") = base;

    __asm volatile("jsr -60(%%a6)" : : "a"(a6)
                   : "d0", "d1", "a0", "a1", "cc", "memory");
}

#endif /* __amigaos4__, __MORPHOS__ */

#endif
