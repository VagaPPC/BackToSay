/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* BTSCheck, for Install-BackToSay: what this processor has, as a return code
 * that the Installer reads with (run). 20: no 68020, BackToSay cannot run;
 * 5: an FPU, install the FPU build; 0: no FPU. Must be the first object of
 * the link: the program starts at its first instruction. */
#include <exec/execbase.h>

#include "../../version.h"

LONG start(void)
{
    const UWORD flags = (*(struct ExecBase **)4)->AttnFlags;

    if (!(flags & AFF_68020))
        return 20;
    return flags & (AFF_68881 | AFF_68882 | AFF_FPU40) ? 5 : 0;
}

static const char version[] __attribute__((used)) =
    "$VER: BTSCheck " BTS_VERSION_TEXT;
