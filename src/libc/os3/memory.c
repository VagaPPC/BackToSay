/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* What the small C library opens on AmigaOS 3: the memory pool
 * (common/pool.c), dos.library and, without an FPU, the maths library. */
#include <exec/execbase.h>
#include <proto/exec.h>

#include "bts_libc.h"

struct DosLibrary *DOSBase;
#ifndef __HAVE_68881__
struct Library *MathIeeeDoubBasBase;
#endif

int bts_libc_open(void)
{
    const int pool = bts_pool_create();

    DOSBase = (struct DosLibrary *)OpenLibrary((CONST_STRPTR) "dos.library",
                                               39);
#ifndef __HAVE_68881__
    MathIeeeDoubBasBase =
        OpenLibrary((CONST_STRPTR) "mathieeedoubbas.library", 34);
    if (MathIeeeDoubBasBase == NULL) {
        bts_libc_close();
        return 0;
    }
#endif
    if (!pool || DOSBase == NULL) {
        bts_libc_close();
        return 0;
    }
    return 1;
}

void bts_libc_close(void)
{
#ifndef __HAVE_68881__
    if (MathIeeeDoubBasBase)
        CloseLibrary(MathIeeeDoubBasBase);
    MathIeeeDoubBasBase = NULL;
#endif
    if (DOSBase)
        CloseLibrary((struct Library *)DOSBase);
    DOSBase = NULL;
    bts_pool_delete();
}
