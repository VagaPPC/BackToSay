/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

#include <exec/execbase.h>
#include <exec/memory.h>
#include <proto/dos.h>
#include <proto/exec.h>

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "bts_libc.h"

#define PUDDLE 16384
#define THRESHOLD 8192

/* Before every block. Eight bytes, to keep the alignment of the pool. */
struct head {
    ULONG size; /* this head included */
    ULONG unused;
};

struct DosLibrary *DOSBase;
#ifndef __HAVE_68881__
struct Library *MathIeeeDoubBasBase;
#endif
static APTR pool;

int bts_libc_open(void)
{
    /* MEMF_ANY takes Fast RAM first */
    pool = CreatePool(MEMF_ANY, PUDDLE, THRESHOLD);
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
    if (pool == NULL || DOSBase == NULL) {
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
    if (pool)
        DeletePool(pool);
    pool = NULL;
}

void *malloc(size_t size)
{
    struct head *head;

    if (size > 0x7fffffff)
        return NULL;
    size = (size + sizeof(*head) + 7) & ~(size_t)7;
    head = AllocPooled(pool, size);
    if (head == NULL)
        return NULL;
    head->size = size;
    return head + 1;
}

void free(void *memory)
{
    struct head *head = memory;

    if (head != NULL) {
        head--;
        FreePooled(pool, head, head->size);
    }
}

void *calloc(size_t count, size_t size)
{
    void *memory;

    if (size != 0 && count > 0x7fffffff / size)
        return NULL;
    memory = malloc(count * size);
    return memory ? memset(memory, 0, count * size) : NULL;
}

void *realloc(void *old, size_t size)
{
    size_t room;
    void *memory;

    if (old == NULL)
        return malloc(size);
    room = ((struct head *)old)[-1].size - sizeof(struct head);
    if (size <= room)
        return old;
    memory = malloc(size);
    if (memory != NULL) {
        memcpy(memory, old, room);
        free(old);
    }
    return memory;
}
