#!/usr/bin/env python3
# BackToSay - free speech stack for Amiga systems
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Writes the Workbench icons of the release archive from the owner's icons,
# in the DiskObject format of AmigaOS 2 and later (big-endian).
#
# Usage: make_icons.py DIR   writes DIR/BackToSay.info (the drawer),
#                            DIR/BackToSay/Install-BackToSay.info,
#                            DIR/BackToSay/Files/Utilities/Say.info and
#                            DIR/BackToSay/Files/Prefs/BackToSay.info,
#                            and the same two in Files/OS4 for AmigaOS 4
#                            and in Files/MOS for MorphOS
#
# The installer's icon is Install-template.info, the one of the owner's
# ng-nfs-handler, with our tooltypes in place of its own. The drawer of the
# archive has the owner's Drawer-template.info, the preferences the owner's
# Prefs-template.info, Say the owner's Say-template.info; each with its own
# stack.
import os
import struct
import sys

NO_POSITION = 0x80000000
WBDRAWER = 2


def text(s):
    data = s.encode("latin-1") + b"\0"
    return struct.pack(">I", len(data)) + data


def with_tooltypes(template, tooltypes):
    """The icon template, its tooltypes replaced; images, default tool and
    the colour icon of OS 3.5 that follows stay as they are."""
    d = template
    assert struct.unpack(">H", d[0:2])[0] == 0xE310
    render, select = struct.unpack(">II", d[22:30])
    tool, types, drawer = struct.unpack(">II8xI", d[50:70])
    at = 78 + (56 if drawer else 0)
    for present in (render, select):
        if present:
            w, h, depth = struct.unpack(">hhh", d[at + 4:at + 10])
            at += 20 + depth * h * ((w + 15) // 16 * 2)
    if tool:
        at += 4 + struct.unpack(">I", d[at:at + 4])[0]
    head = d[:54] + struct.pack(">I", 1) + d[58:at]
    if types:
        count = struct.unpack(">I", d[at:at + 4])[0] // 4 - 1
        at += 4
        for _ in range(count):
            at += 4 + struct.unpack(">I", d[at:at + 4])[0]
    out = head + struct.pack(">I", (len(tooltypes) + 1) * 4)
    for t in tooltypes:
        out += text(t)
    return out + d[at:]


def with_stack(template, stack=None):
    """The icon template with the stack given, placed by Workbench; a
    drawer keeps the window it has."""
    d = bytearray(template)
    assert struct.unpack(">H", d[0:2])[0] == 0xE310
    struct.pack_into(">ii", d, 58, NO_POSITION - (1 << 32),
                     NO_POSITION - (1 << 32))
    if stack is not None:
        struct.pack_into(">I", d, 74, stack)
    return bytes(d)


def template(name):
    here = os.path.dirname(os.path.abspath(__file__))
    with open(os.path.join(here, name), "rb") as f:
        return f.read()


def main():
    top = sys.argv[1]
    drawer = template("Drawer-template.info")
    assert drawer[48] == WBDRAWER
    with open(os.path.join(top, "BackToSay.info"), "wb") as f:
        f.write(with_stack(drawer))
    with open(os.path.join(top, "BackToSay", "Install-BackToSay.info"), "wb") as f:
        f.write(with_tooltypes(template("Install-template.info"),
                               ("APPNAME=BackToSay",
                                "SCRIPT=Install-BackToSay",
                                "MINUSER=EXPERT")))
    say_icon = template("Say-template.info")
    prefs_icon = template("Prefs-template.info")
    for files in ("Files", os.path.join("Files", "OS4"),
                  os.path.join("Files", "MOS")):
        # Say's window has a process and a stack of its own
        say = os.path.join(top, "BackToSay", files, "Utilities", "Say.info")
        with open(say, "wb") as f:
            f.write(with_stack(say_icon, 8192))
        # MUI 5 warns below 32000 bytes of stack
        prefs = os.path.join(top, "BackToSay", files, "Prefs",
                             "BackToSay.info")
        with open(prefs, "wb") as f:
            f.write(with_stack(prefs_icon, 32768))


if __name__ == "__main__":
    main()
