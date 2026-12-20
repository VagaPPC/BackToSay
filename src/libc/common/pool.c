/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* malloc() and its family on an exec memory pool, the same on every Amiga
 * system: freeing the pool frees also what espeak-ng never frees. The pool
 * is made and freed by bts_libc_open() and bts_libc_close() of each
 * system (memory.c), which open what that system needs besides. */
#include <exec/memory.h>
#ifdef __amigaos4__
#include <exec/exectags.h>
#endif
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

static APTR pool;

int bts_pool_create(void)
{
#ifdef __amigaos4__
    /* shared: AHI reads sound made in it from another task */
    pool = AllocSysObjectTags(ASOT_MEMPOOL, ASOPOOL_MFlags, MEMF_SHARED,
                              ASOPOOL_Puddle, PUDDLE,
                              ASOPOOL_Threshold, THRESHOLD, TAG_END);
#else
    /* MEMF_ANY takes Fast RAM first */
    pool = CreatePool(MEMF_ANY, PUDDLE, THRESHOLD);
#endif
    return pool != NULL;
}

void bts_pool_delete(void)
{
#ifdef __amigaos4__
    if (pool)
        FreeSysObject(ASOT_MEMPOOL, pool);
#else
    if (pool)
        DeletePool(pool);
#endif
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
