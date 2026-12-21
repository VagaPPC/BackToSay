#!/bin/sh
# BackToSay - free speech stack for Amiga systems
# SPDX-License-Identifier: GPL-3.0-or-later
#
# This program is free software: you can redistribute it and/or modify it
# under the terms of the GNU General Public License as published by the Free
# Software Foundation, either version 3 of the License, or (at your option)
# any later version. See COPYING for details.
#
# ppcscript.sh RunBenchFPU [os4|mos] [name of the system]
#   > RunBenchOS4 (or RunBenchMOS): the bench of the FPU build made into
# the one of a native PowerPC system, the same texts and voices, so that the
# results line up with those of the 68k. cpuspeed is a 68k program: under
# emulation it would measure the emulator, so the script prints the
# versions of the system instead. The comparison of the -Os build goes,
# since PowerPC has one build only.
tag=${2:-os4}
name=${3:-AmigaOS 4}
sed -e "1s/.*/; BackToSay benchmark, native $name (PowerPC); made by tools\/bench\/ppcscript.sh/" \
    -e "s/benchfpu/bench$tag/g" \
    -e "s/^cpuspeed >bench$tag.csv\$/Version >bench$tag.csv/" \
    -e '/ttsbench-Os-fpu/d' \
    -e "s/ttsbench-O2-fpu/ttsbench-$tag/g" \
    -e "s/O2-fpu/$tag/g" \
    -e '/Os-fpu/d' \
    "$1"
