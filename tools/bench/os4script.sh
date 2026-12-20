#!/bin/sh
# BackToSay - free speech stack for Amiga systems
# SPDX-License-Identifier: GPL-3.0-or-later
#
# This program is free software: you can redistribute it and/or modify it
# under the terms of the GNU General Public License as published by the Free
# Software Foundation, either version 3 of the License, or (at your option)
# any later version. See COPYING for details.
#
# os4script.sh RunBenchFPU > RunBenchOS4: the bench of the FPU build made
# into the one of native AmigaOS 4, the same texts and voices, so that the
# results line up with those of the 68k. cpuspeed is a 68k program: under
# emulation it would measure the emulator, so the script prints the
# versions of the system instead. The comparison of the -Os build goes,
# since OS4 has one build only.
sed -e '1s/.*/; BackToSay benchmark, native AmigaOS 4 (PowerPC); made by tools\/bench\/os4script.sh/' \
    -e 's/benchfpu/benchos4/g' \
    -e 's/^cpuspeed >benchos4.csv$/Version >benchos4.csv/' \
    -e '/ttsbench-Os-fpu/d' \
    -e 's/ttsbench-O2-fpu/ttsbench-os4/g' \
    -e 's/O2-fpu/os4/g' \
    -e '/Os-fpu/d' \
    "$1"
