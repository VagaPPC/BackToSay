/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* What the small C library opens on AmigaOS 4: the memory pool
 * (common/pool.c) and dos.library with its interface, which the calls of
 * files.c go through. The PowerPC always has an FPU: no maths library. */
#include <exec/exec.h>
#include <proto/dos.h>
#include <proto/exec.h>

#include "bts_libc.h"

struct Library *DOSBase;
struct DOSIFace *IDOS;

int bts_libc_open(void)
{
    const int pool = bts_pool_create();

    DOSBase = OpenLibrary((CONST_STRPTR)"dos.library", 50);
    if (DOSBase != NULL)
        IDOS = (struct DOSIFace *)GetInterface(DOSBase, (CONST_STRPTR)"main",
                                                1, NULL);
    if (!pool || IDOS == NULL) {
        bts_libc_close();
        return 0;
    }
    return 1;
}

void bts_libc_close(void)
{
    if (IDOS)
        DropInterface((struct Interface *)IDOS);
    IDOS = NULL;
    if (DOSBase)
        CloseLibrary(DOSBase);
    DOSBase = NULL;
    bts_pool_delete();
}
