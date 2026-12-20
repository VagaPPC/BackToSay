/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* What the owner of the small C library does with it: the worker process, or
 * start.c for a program. One process only: nothing here is protected. */
#ifndef BACKTOSAY_LIBC_H
#define BACKTOSAY_LIBC_H

/* Opens dos.library and the memory pool. Without an FPU also
 * mathieeedoubbas.library, which must be opened by the process that uses it.
 * Returns 0 if something is missing. */
int bts_libc_open(void);

/* Frees everything malloc() gave, also what espeak-ng never frees. */
void bts_libc_close(void);

/* The exec memory pool of malloc() (pool.c), made and freed by the two
 * above on every system. */
int bts_pool_create(void);
void bts_pool_delete(void);

/* Only in start.c: the deepest use of the stack until now, in bytes. */
unsigned long bts_stack_used(void);

#endif
