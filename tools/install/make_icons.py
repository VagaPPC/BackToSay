#!/usr/bin/env python3
# BackToSay - free speech stack for Amiga systems
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Writes the Workbench icons of the release archive, in the DiskObject format
# of AmigaOS 2 and later (big-endian), with a speech balloon of our own in the
# four colours of the Workbench palette: 0 grey, 1 black, 2 white, 3 blue.
#
# Usage: make_icons.py DIR   writes DIR/BackToSay.info (the drawer),
#                            DIR/BackToSay/Install-BackToSay.info,
#                            DIR/BackToSay/Files/Utilities/Say.info and
#                            DIR/BackToSay/Files/Prefs/BackToSay.info,
#                            and the same two in Files/OS4 for AmigaOS 4
#                            and in Files/MOS for MorphOS
#
# The installer's icon is Install-template.info, the one of the owner's
# ng-nfs-handler, with our tooltypes in place of its own. Say and the
# preferences have the owner's Say-template.info, with their own stack.
import os
import struct
import sys

WIDTH, HEIGHT = 40, 22
NO_POSITION = 0x80000000
WBDRAWER, WBTOOL, WBPROJECT = 2, 3, 4

# The balloon: '.' grey, '#' black, 'o' white, '=' blue.
PICTURE = """\
........................................
....##############################......
...#oooooooooooooooooooooooooooooo#.....
..#oooooooooooooooooooooooooooooooo#....
..#oo====================oooooooooo#....
..#oooooooooooooooooooooooooooooooo#....
..#oo===========================ooo#....
..#oooooooooooooooooooooooooooooooo#....
..#oo===============ooooooooooooooo#....
..#oooooooooooooooooooooooooooooooo#....
..#oo======================oooooooo#....
...#oooooooooooooooooooooooooooooo#.....
....######oooo####################......
.........#ooo#..........................
........#oo#............................
.......#o#..............................
......##................................
........................................
........................................
........................................
........................................
........................................
"""
COLOUR = {".": 0, "#": 1, "o": 2, "=": 3}


def image():
    rows = PICTURE.splitlines()
    assert len(rows) == HEIGHT and all(len(r) == WIDTH for r in rows)
    words = (WIDTH + 15) // 16
    planes = b""
    for plane in range(2):
        for row in rows:
            bits = 0
            for x, c in enumerate(row):
                if COLOUR[c] >> plane & 1:
                    bits |= 1 << (words * 16 - 1 - x)
            planes += bits.to_bytes(words * 2, "big")
    # struct Image: LeftEdge TopEdge Width Height Depth, ImageData,
    # PlanePick, PlaneOnOff, NextImage
    return struct.pack(">hhhhhIBBI", 0, 0, WIDTH, HEIGHT, 2, 1, 3, 0, 0) + planes


def text(s):
    data = s.encode("latin-1") + b"\0"
    return struct.pack(">I", len(data)) + data


def icon(kind, tool=None, tooltypes=(), stack=0):
    # struct Gadget, as Workbench keeps it: an image and complement highlight
    gadget = struct.pack(
        ">IhhhhHHHIIIIIHI",
        0, 0, 0, WIDTH, HEIGHT + 1,
        0x0004,  # GADGIMAGE, GADGHCOMP
        0x0003,  # RELVERIFY, GADGIMMEDIATE
        0x0001,  # BOOLGADGET
        1, 0, 0, 0, 0, 0,
        1,       # WB_DISKREVISION: an icon of OS 2
    )
    head = struct.pack(">HH", 0xE310, 1) + gadget + struct.pack(
        ">BBIIIIIII",
        kind, 0,
        1 if tool else 0,
        1 if tooltypes else 0,
        NO_POSITION, NO_POSITION,
        1 if kind == WBDRAWER else 0,
        0,
        stack,
    )
    assert len(head) == 78
    out = head
    if kind == WBDRAWER:
        # struct NewWindow, then where the window shows its icons
        out += struct.pack(">hhhhBBIIIIIIIhhHHH", 50, 30, 400, 150, 255, 255,
                           0, 0, 0, 0, 0, 0, 0, 90, 40, 0xFFFF, 0xFFFF, 1)
        out += struct.pack(">ii", 0, 0)
    out += image()
    if tool:
        out += text(tool)
    if tooltypes:
        out += struct.pack(">I", (len(tooltypes) + 1) * 4)
        for t in tooltypes:
            out += text(t)
    if kind == WBDRAWER:
        out += struct.pack(">IH", 0, 0)  # DrawerData2: flags, view modes
    return out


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


def with_stack(template, stack):
    """The icon template with the stack given, placed by Workbench."""
    d = bytearray(template)
    assert struct.unpack(">H", d[0:2])[0] == 0xE310
    struct.pack_into(">ii", d, 58, NO_POSITION - (1 << 32),
                     NO_POSITION - (1 << 32))
    struct.pack_into(">I", d, 74, stack)
    return bytes(d)


def main():
    top = sys.argv[1]
    with open(os.path.join(top, "BackToSay.info"), "wb") as f:
        f.write(icon(WBDRAWER))
    here = os.path.dirname(os.path.abspath(__file__))
    with open(os.path.join(here, "Install-template.info"), "rb") as f:
        template = f.read()
    with open(os.path.join(top, "BackToSay", "Install-BackToSay.info"), "wb") as f:
        f.write(with_tooltypes(template, ("APPNAME=BackToSay",
                                          "SCRIPT=Install-BackToSay",
                                          "MINUSER=EXPERT")))
    with open(os.path.join(here, "Say-template.info"), "rb") as f:
        say_icon = f.read()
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
            f.write(with_stack(say_icon, 32768))


if __name__ == "__main__":
    main()
