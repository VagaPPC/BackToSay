/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* espeak-ng configuration for every BackToSay build. It replaces the file
 * that upstream generates with CMake: no threads, no audio output, no
 * external synthesisers. */
#ifndef BACKTOSAY_ESPEAK_CONFIG_H
#define BACKTOSAY_ESPEAK_CONFIG_H

#define HAVE_MKSTEMP 1
#define HAVE_NBTOOL_CONFIG_H 0
#define HAVE_DECL_OPTRESET 0
#define HAVE_SYS_ENDIAN_H 0
#define HAVE_ISWBLANK 0

#define USE_ASYNC 0
#define USE_KLATT 1 /* kept in Phase 0 to measure what it costs */
#define USE_LIBPCAUDIO 0
#define USE_LIBSONIC 0
#define USE_MBROLA 0
#define USE_SPEECHPLAYER 0

#define PACKAGE_VERSION "1.53.0-dev"

#endif
