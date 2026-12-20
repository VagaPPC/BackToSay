/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* AmigaOS 4, for backtosay.library and translator.library: the 68k doors of
 * Open, Close and Expunge, which lead to the manager interface, and of the
 * reserved slot, which answers 0 as on AmigaOS 3. The first four entries of
 * the 68k vectors; sfdc makes the others from the .sfd. Included once by
 * the glue of each library. */
#ifndef BACKTOSAY_MANAGER68K_H
#define BACKTOSAY_MANAGER68K_H

#include <exec/emulation.h>
#include <exec/interfaces.h>
#include <exec/libraries.h>

static struct LibraryManagerInterface *manager_of(ULONG *regs)
{
    struct Library *const lib = (struct Library *)regs[REG68K_A6 / 4];

    return ((struct ExtendedLibrary *)((UBYTE *)lib + lib->lib_PosSize))
        ->ILibrary;
}

static ULONG m68k_open_ppc(ULONG *regs)
{
    struct LibraryManagerInterface *const self = manager_of(regs);

    return (ULONG)self->Open(regs[REG68K_D0 / 4]);
}

static ULONG m68k_close_ppc(ULONG *regs)
{
    struct LibraryManagerInterface *const self = manager_of(regs);

    return (ULONG)self->Close();
}

static ULONG m68k_expunge_ppc(ULONG *regs)
{
    struct LibraryManagerInterface *const self = manager_of(regs);

    return (ULONG)self->Expunge();
}

static ULONG m68k_nothing_ppc(ULONG *regs)
{
    (void)regs;
    return 0;
}

static const struct EmuTrap m68k_open = { TRAPINST, TRAPTYPE, m68k_open_ppc };
static const struct EmuTrap m68k_close = { TRAPINST, TRAPTYPE,
                                           m68k_close_ppc };
static const struct EmuTrap m68k_expunge = { TRAPINST, TRAPTYPE,
                                             m68k_expunge_ppc };
static const struct EmuTrap m68k_nothing = { TRAPINST, TRAPTYPE,
                                             m68k_nothing_ppc };

#define MANAGER68K_VECTORS                                                    \
    (CONST_APTR)&m68k_open, (CONST_APTR)&m68k_close,                         \
        (CONST_APTR)&m68k_expunge, (CONST_APTR)&m68k_nothing

#endif
