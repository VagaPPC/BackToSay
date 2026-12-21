/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Memory and ports for Say and speak-handler: AmigaOS 4 has the calls of
 * AmigaOS 3 only as deprecated ones, and its own in their place. */
#ifndef BACKTOSAY_EXEC_CALLS_H
#define BACKTOSAY_EXEC_CALLS_H

#include <exec/memory.h>
#include <exec/ports.h>
#include <proto/exec.h>

#ifdef __amigaos4__
#include <exec/exectags.h>

static inline APTR bts_alloc(ULONG size, int clear)
{
    return clear ? AllocVecTags(size, AVT_ClearWithValue, 0, TAG_DONE)
                 : AllocVecTags(size, TAG_DONE);
}

static inline struct MsgPort *bts_new_port(void)
{
    return AllocSysObjectTags(ASOT_PORT, TAG_DONE);
}

static inline void bts_free_port(struct MsgPort *port)
{
    FreeSysObject(ASOT_PORT, port);
}

static inline struct IORequest *bts_new_io(struct MsgPort *port, ULONG size)
{
    return AllocSysObjectTags(ASOT_IOREQUEST, ASOIOR_Size, size,
                              ASOIOR_ReplyPort, port, TAG_DONE);
}

static inline void bts_free_io(struct IORequest *io)
{
    FreeSysObject(ASOT_IOREQUEST, io);
}
#else
static inline APTR bts_alloc(ULONG size, int clear)
{
    return AllocVec(size, clear ? MEMF_ANY | MEMF_CLEAR : MEMF_ANY);
}

static inline struct MsgPort *bts_new_port(void)
{
    return CreateMsgPort();
}

static inline void bts_free_port(struct MsgPort *port)
{
    DeleteMsgPort(port);
}

static inline struct IORequest *bts_new_io(struct MsgPort *port, ULONG size)
{
    return CreateIORequest(port, size);
}

static inline void bts_free_io(struct IORequest *io)
{
    DeleteIORequest(io);
}
#endif

#endif
