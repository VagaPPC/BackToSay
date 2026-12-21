/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* What the small C library opens on MorphOS: the memory pool
 * (common/pool.c) and dos.library, called as on AmigaOS 3. The PowerPC
 * always has an FPU: no maths library. */
#include <exec/execbase.h>
#include <proto/exec.h>

#include "bts_libc.h"

struct DosLibrary *DOSBase;

int bts_libc_open(void)
{
    const int pool = bts_pool_create();

    DOSBase = (struct DosLibrary *)OpenLibrary((CONST_STRPTR)"dos.library",
                                               50);
    if (!pool || DOSBase == NULL) {
        bts_libc_close();
        return 0;
    }
    return 1;
}

void bts_libc_close(void)
{
    if (DOSBase)
        CloseLibrary((struct Library *)DOSBase);
    DOSBase = NULL;
    bts_pool_delete();
}
