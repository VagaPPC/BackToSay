#!/usr/bin/env python3
# BackToSay - free speech stack for Amiga systems
# SPDX-License-Identifier: GPL-3.0-or-later
#
# This program is free software: you can redistribute it and/or modify it
# under the terms of the GNU General Public License as published by the Free
# Software Foundation, either version 3 of the License, or (at your option)
# any later version. See COPYING for details.
#
# md2guide.py: the manual, docs/guide/<language>.md, made into an AmigaGuide
# database for MultiView. Only the Markdown the manual uses:
#
#   # Title                       first line: the title of the database
#   ## Heading {#node}            a node; {#node} is its name, the same in
#                                 every language, so that links and programs
#                                 can name it
#   ### Heading                   a heading inside the node, in bold
#   paragraphs, "- " lists        wrapped at WIDTH columns
#   ``` ... ```                   lines as they are (tables of phonemes)
#   | a | b |                     a table: columns lined up
#   **bold**, `code`, [text](#node)
#
# The text before the first "##" goes to the main node, with a list of
# links to every node. Errors stop the build: a line too wide, a link to a
# node that does not exist, a character the Amiga set cannot hold.
#
#   md2guide.py IN.md OUT.guide "45.0 (20.12.2026)" [ENCODING]
#
# ENCODING is the Amiga set of the language, as the codeset of its catalog:
# latin-1 (default: English, Italian, French, German, Spanish), iso-8859-2
# (Polish), iso-8859-7 (Greek). MultiView shows the bytes in the font of
# the system, which has that set when the Locale speaks the language.

import re
import sys
import textwrap

WIDTH = 76
ENCODING = "latin-1"


def fail(where, message):
    sys.exit("%s: %s" % (where, message))


def escape(text):
    # AmigaGuide 40 (MultiView of 3.1 and later): backslash escapes "\" and
    # "@"; plain text must not start a command or an attribute
    return text.replace("\\", "\\\\").replace("@", "\\@")


def inline(text, nodes, where):
    """Markdown inline to AmigaGuide, escaped."""
    out = []
    pattern = re.compile(r"\*\*(.+?)\*\*|`([^`]+)`|\[([^\]]+)\]\(#([a-z0-9-]+)\)")
    at = 0
    for m in pattern.finditer(text):
        out.append(escape(text[at:m.start()]))
        if m.group(1) is not None:
            out.append("@{b}" + escape(m.group(1)) + "@{ub}")
        elif m.group(2) is not None:
            out.append(escape(m.group(2)))
        else:
            if m.group(4) not in nodes:
                fail(where, "a link to no node: #" + m.group(4))
            label = m.group(3).replace('"', "'")
            out.append('@{"%s" link %s}' % (escape(label), m.group(4)))
        at = m.end()
    out.append(escape(text[at:]))
    if re.search(r"\*\*|`|\]\(#", pattern.sub("", text)):
        fail(where, "markup left open: " + text)
    return "".join(out)


def visible(text):
    """The width of a line of Markdown as it is shown."""
    text = re.sub(r"\*\*(.+?)\*\*", r"\1", text)
    text = re.sub(r"`([^`]+)`", r"\1", text)
    return re.sub(r"\[([^\]]+)\]\(#[a-z0-9-]+\)", r" \1 ", text)


def wrap(text, first, rest):
    """Wrapped on what is shown, so that markup does not count."""
    # bold, code and links never broken across lines: their spaces are
    # held as NUL while the words are split
    text = re.sub(r"\*\*.+?\*\*|`[^`]+`|\[[^\]]+\]\(#[a-z0-9-]+\)",
                  lambda m: m.group(0).replace(" ", "\0"), text)
    words = text.split()
    lines, line, width = [], [], len(first)
    for word in words:
        w = len(visible(word))
        if line and width + 1 + w > WIDTH:
            lines.append(line)
            line, width = [], len(rest)
        line.append(word)
        width += w + (1 if len(line) > 1 else 0)
    if line:
        lines.append(line)
    return [((first if i == 0 else rest) + " ".join(l)).replace("\0", " ")
            for i, l in enumerate(lines)]


def table(rows):
    cells = [[c.strip() for c in r.strip().strip("|").split("|")] for r in rows]
    cells = [r for r in cells if not all(re.fullmatch(r":?-+:?", c) for c in r)]
    widths = [max(len(visible(r[i])) for r in cells if i < len(r))
              for i in range(max(len(r) for r in cells))]
    out = []
    for r in cells:
        parts = [c + " " * (widths[i] - len(visible(c))) for i, c in enumerate(r)]
        out.append("  " + "  ".join(parts).rstrip())
    return out


def parse(lines, where):
    title = None
    nodes = []                      # (name, heading, [markdown lines])
    main = []
    current = main
    for n, line in enumerate(lines, 1):
        line = line.rstrip("\n")
        if n == 1:
            if not line.startswith("# "):
                fail("%s:1" % where, "the first line must be '# Title'")
            title = line[2:].strip()
            continue
        m = re.match(r"## (.+?) \{#([a-z0-9-]+)\}$", line)
        if m:
            nodes.append((m.group(2), m.group(1), []))
            current = nodes[-1][2]
            continue
        if line.startswith("## "):
            fail("%s:%d" % (where, n), "a node needs its name: ## Heading {#node}")
        current.append((n, line))
    return title, main, nodes


def convert(source, target, version, encoding=ENCODING):
    with open(source, encoding="utf-8") as f:
        lines = f.readlines()
    title, main, nodes = parse(lines, source)
    names = {name for name, _, _ in nodes}
    if len(names) != len(nodes):
        fail(source, "two nodes with the same name")

    out = ["@database BackToSay.guide",
           "@$VER: BackToSay.guide %s" % version,
           "@wordwrap",   # ignored before 40: the lines are wrapped anyway
           "",
           '@node Main "%s"' % escape(title).replace('"', "'"),
           "@{b}" + escape(title) + "@{ub}",
           ""]
    out += render_inline(main, names, source)
    out.append("")
    for name, heading, _ in nodes:
        out.append('  @{" %s " link %s}' % (escape(heading).replace('"', "'"), name))
    out.append("@endnode")
    for i, (name, heading, md) in enumerate(nodes):
        out.append("")
        out.append('@node %s "%s"' % (name, escape(heading).replace('"', "'")))
        out.append("@toc Main")
        if i > 0:
            out.append("@prev " + nodes[i - 1][0])
        if i + 1 < len(nodes):
            out.append("@next " + nodes[i + 1][0])
        out.append("@{b}" + escape(heading) + "@{ub}")
        out.append("")
        out += render_inline(md, names, source)
        out.append("@endnode")
    text = "\n".join(out) + "\n"
    try:
        data = text.encode(encoding)
    except UnicodeEncodeError as e:
        fail(source, "a character the Amiga set cannot hold: %r"
             % text[e.start:e.end])
    with open(target, "wb") as f:
        f.write(data)


def render_inline(md, names, where):
    """Layout, then inline markup; verbatim lines keep their text."""
    out = []
    para = []
    list_item = None
    verbatim = False
    rows = []

    def flush():
        nonlocal para, list_item, rows
        if para:
            out.extend(inline(l, names, where)
                       for l in wrap(" ".join(para), "", ""))
            para = []
        if list_item is not None:
            out.extend(inline(l, names, where)
                       for l in wrap(" ".join(list_item), "  * ", "    "))
            list_item = None
        if rows:
            for l in table(rows):
                if len(visible(l)) > WIDTH:
                    fail(where, "a table wider than %d columns: %s"
                         % (WIDTH, l.strip()))
                out.append(inline(l, names, where))
            rows = []

    for n, line in md:
        at = "%s:%d" % (where, n)
        if line.startswith("```"):
            flush()
            verbatim = not verbatim
            continue
        if verbatim:
            if len(line) > WIDTH:
                fail(at, "a line wider than %d columns" % WIDTH)
            out.append(escape(line))
            continue
        if not line.strip():
            flush()
            if out and out[-1] != "":
                out.append("")
            continue
        if line.startswith("|"):
            if para or list_item is not None:
                flush()
            rows.append(line)
            continue
        if line.startswith("### "):
            flush()
            out.append("@{b}" + escape(line[4:].strip()) + "@{ub}")
            continue
        if line.startswith("- "):
            flush()
            list_item = [line[2:].strip()]
            continue
        if list_item is not None:
            list_item.append(line.strip())
        else:
            para.append(line.strip())
    flush()
    if verbatim:
        fail(where, "a ``` block never ends")
    while out and out[-1] == "":
        out.pop()
    return out


if __name__ == "__main__":
    if len(sys.argv) not in (4, 5):
        sys.exit("usage: md2guide.py IN.md OUT.guide VERSION [ENCODING]")
    convert(sys.argv[1], sys.argv[2], sys.argv[3], *sys.argv[4:])
