#!/usr/bin/env python3
# BackToSay - free speech stack for Amiga systems
# SPDX-License-Identifier: GPL-3.0-or-later
#
# The 68k callers of backtosay.library jump to fixed offsets, written by hand
# in backtosay.h (BTS_LVO_<NAME>); the library builds its tables from
# backtosay.sfd. This check fails when the two disagree.
#
# sfdc writes no offsets for a private library, so the .sfd is read here:
# after ==bias, one slot of 6 bytes for each function, continuation lines
# begin with white space, comments with '*'.
#
# Usage: check_lvo.py <file.sfd> <header.h>
import re
import sys

sfd, header = sys.argv[1:3]
table = {}
offset = None
for line in open(sfd):
    if line.startswith('==bias'):
        offset = int(line.split()[1])
    elif line.startswith('==reserve'):
        offset += 6 * int(line.split()[1])
    elif offset is not None and re.match(r'[A-Za-z_]', line):
        name = re.match(r'.*?(\w+)\s*\(', line).group(1)
        table[name.upper()] = -offset
        offset += 6
defines = {m.group(1): int(m.group(2)) for m in re.finditer(
    r'#define\s+BTS_LVO_(\w+)\s+\((-\d+)\)', open(header).read())}
wrong = []
for name, offset in sorted(table.items()):
    if defines.get(name) != offset:
        wrong.append('%s: %s in the sfd, %s in %s'
                     % (name, offset, defines.get(name), header))
for name in sorted(set(defines) - set(table)):
    wrong.append('BTS_LVO_%s: not in %s' % (name, sfd))
if wrong:
    sys.exit('\n'.join(wrong))
print('%s: %d offsets as in %s' % (header, len(table), sfd))
