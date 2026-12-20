#!/usr/bin/env python3
# BackToSay - free speech stack for Amiga systems
# SPDX-License-Identifier: GPL-3.0-or-later
#
# The locale.library catalogs, built on Linux: our own small CatComp.
#
#   catcomp.py header NAME.cd OUT.h        the IDs and the built-in English
#   catcomp.py catalog NAME.cd LANG.ct OUT.catalog
#   catcomp.py check NAME.cd LANG.ct       every string translated, the same
#                                          %-codes as the English one
#
# NAME.cd: lines "MSG_NAME (id//)" followed by the English text; ';' starts
# a comment. Escapes in texts: \n, \t, \\, \e. LANG.ct: "## version $VER:
# ...", "## codeset N", "## language name", then "MSG_NAME" and its text.
# Both are UTF-8 here; the catalog gets the codeset its language needs
# (4 Latin-1, 5 Latin-2, 10 Greek).
# A string missing from a catalog falls back to the built-in English.
import re
import struct
import sys

ESCAPES = {"n": "\n", "t": "\t", "\\": "\\", "e": "\x1b", '"': '"'}


def unescape(s):
    out, i = [], 0
    while i < len(s):
        c = s[i]
        if c == "\\" and i + 1 < len(s) and s[i + 1] in ESCAPES:
            out.append(ESCAPES[s[i + 1]])
            i += 2
        else:
            out.append(c)
            i += 1
    return "".join(out)


def read_lines(path, encoding):
    with open(path, encoding=encoding) as f:
        return [line.rstrip("\n").rstrip("\r") for line in f]


def parse_cd(path):
    """[(name, id, english)] in the order of the file."""
    strings, lines, i = [], read_lines(path, "utf-8"), 0
    pattern = re.compile(r"^(MSG_[A-Z0-9_]+)\s*\((\d+)/\d*/\d*\)\s*$")
    seen = set()
    while i < len(lines):
        line = lines[i]
        i += 1
        if not line.strip() or line.startswith(";"):
            continue
        m = pattern.match(line)
        if not m:
            sys.exit(f"{path}:{i}: not a string: {line}")
        name, number = m.group(1), int(m.group(2))
        if name in seen or number in {s[1] for s in strings}:
            sys.exit(f"{path}:{i}: {name} or its id is there twice")
        seen.add(name)
        text = []
        while i < len(lines) and not lines[i].startswith(";"):
            part = lines[i]
            i += 1
            if part.endswith("\\") and not part.endswith("\\\\"):
                text.append(part[:-1])
                continue
            text.append(part)
            break
        strings.append((name, number, unescape("".join(text))))
    return strings


def parse_ct(path):
    """(version, codeset, language, {name: text})."""
    info, texts = {}, {}
    raw = open(path, "rb").read()
    codeset = 4
    m = re.search(rb"^## codeset (\d+)", raw, re.M)
    if m:
        codeset = int(m.group(1))
    encoding = {4: "latin-1", 5: "iso-8859-2", 10: "iso-8859-7",
                106: "utf-8"}.get(codeset, "latin-1")
    lines = raw.decode("utf-8").split("\n")
    i, name = 0, None
    while i < len(lines):
        line = lines[i].rstrip("\r")
        i += 1
        if line.startswith("##"):
            key, _, value = line[2:].strip().partition(" ")
            info[key] = value.strip()
            continue
        if not line.strip() or line.startswith(";"):
            continue
        if re.match(r"^MSG_[A-Z0-9_]+\s*$", line):
            name = line.strip()
            text = []
            while i < len(lines) and not lines[i].startswith(";"):
                part = lines[i].rstrip("\r")
                i += 1
                if part.endswith("\\") and not part.endswith("\\\\"):
                    text.append(part[:-1])
                    continue
                text.append(part)
                break
            texts[name] = unescape("".join(text))
            continue
        sys.exit(f"{path}:{i}: not a string: {line}")
    for key in ("version", "language"):
        if key not in info:
            sys.exit(f"{path}: no ## {key}")
    return info["version"], codeset, encoding, info["language"], texts


def c_string(s):
    out = []
    for c in s:
        if c == "\n":
            out.append("\\n")
        elif c == "\t":
            out.append("\\t")
        elif c == "\x1b":
            out.append("\\033")
        elif c in '"\\':
            out.append("\\" + c)
        elif ord(c) < 32 or ord(c) > 126:
            out.append("\\%03o" % ord(c.encode("latin-1")[0]))
        else:
            out.append(c)
    return '"' + "".join(out) + '"'


def header(cd, out):
    strings = parse_cd(cd)
    guard = re.sub(r"\W", "_", out.split("/")[-1]).upper()
    with open(out, "w") as f:
        f.write(f"/* Made by tools/catalogs/catcomp.py from {cd}: do not edit. */\n")
        f.write(f"#ifndef {guard}\n#define {guard}\n\n")
        for name, number, _ in strings:
            f.write(f"#define {name} {number}\n")
        f.write("\nstruct bts_string { long id; const char *text; };\n\n")
        f.write("static const struct bts_string bts_strings[] = {\n")
        for name, _, text in strings:
            f.write(f"    {{ {name}, {c_string(text)} }},\n")
        f.write("};\n\n#endif\n")


def codes(s):
    return re.findall(r"%[-+ 0#]*\d*(?:\.\d+)?l?[a-zA-Z%]", s)


# The controls of each window that has keys; the preferences have every
# string that is in no other window. A string may be in more than one.
WINDOWS = {
    "Say": {"MSG_SAY_TEXT", "MSG_SPEAK", "MSG_STOP", "MSG_HELP_BUTTON",
            "MSG_PREFERENCES", "MSG_PREFS_VOICE", "MSG_VOICE", "MSG_RATE",
            "MSG_PITCH", "MSG_PHONEMES", "MSG_TEXT_PHONEMES", "MSG_SAY_EFFECT"},
    "About": {"MSG_THANKS_BUTTON", "MSG_CLOSE"},
}
ONLY_ELSEWHERE = {"MSG_SAY_TEXT", "MSG_SPEAK", "MSG_HELP_BUTTON", "MSG_PREFERENCES",
                  "MSG_PREFS_VOICE", "MSG_THANKS_BUTTON", "MSG_CLOSE",
                  "MSG_TEXT_PHONEMES", "MSG_SAY_EFFECT"}


def keys(texts, path):
    """Warns when two controls of one window would have the same key."""
    windows = dict(WINDOWS)
    windows["preferences"] = set(texts) - ONLY_ELSEWHERE
    for window, names in windows.items():
        seen = {}
        for name, text in texts.items():
            if name not in names or name == "MSG_OK" or "_" not in text:
                continue
            key = text[text.index("_") + 1:][:1].lower()
            if key in seen:
                print(f"{path}: {window}: {name} and {seen[key]} both use "
                      f"the key {key}")
            seen[key] = name


def check(cd, ct):
    strings = parse_cd(cd)
    keys({name: text for name, _, text in strings}, cd)
    _, _, encoding, language, texts = parse_ct(ct)
    keys(texts, ct)
    known = {name for name, _, _ in strings}
    bad = 0
    for name in texts:
        if name not in known:
            print(f"{ct}: {name} is not in {cd}")
            bad = 1
    for name, _, english in strings:
        if name not in texts:
            print(f"{ct}: {name} not translated, English is used")
            continue
        if codes(english) != codes(texts[name]):
            print(f"{ct}: {name}: the %-codes differ from the English text")
            bad = 1
        try:
            texts[name].encode(encoding)
        except UnicodeEncodeError:
            print(f"{ct}: {name}: a character the codeset has not")
            bad = 1
    return bad


def chunk(kind, data):
    out = kind + struct.pack(">I", len(data)) + data
    return out + (b"\0" if len(data) % 2 else b"")


def catalog(cd, ct, out):
    strings = parse_cd(cd)
    version, codeset, encoding, language, texts = parse_ct(ct)
    if check(cd, ct):
        sys.exit(1)
    strs = b""
    for name, number, _ in strings:
        if name not in texts:
            continue
        data = texts[name].encode(encoding) + b"\0"
        data += b"\0" * (-len(data) % 4)
        strs += struct.pack(">II", number, len(texts[name].encode(encoding)) + 1)
        strs += data
    body = b"CTLG"
    body += chunk(b"FVER", version.encode("latin-1") + b"\0")
    body += chunk(b"LANG", language.encode("latin-1") + b"\0")
    body += chunk(b"CSET", struct.pack(">I", codeset) + b"\0" * 28)
    body += chunk(b"STRS", strs)
    with open(out, "wb") as f:
        f.write(b"FORM" + struct.pack(">I", len(body)) + body)


def main():
    if len(sys.argv) == 4 and sys.argv[1] == "header":
        header(sys.argv[2], sys.argv[3])
    elif len(sys.argv) == 5 and sys.argv[1] == "catalog":
        catalog(sys.argv[2], sys.argv[3], sys.argv[4])
    elif len(sys.argv) == 4 and sys.argv[1] == "check":
        sys.exit(check(sys.argv[2], sys.argv[3]))
    else:
        sys.exit(__doc__ if __doc__ else "usage: see the top of catcomp.py")


if __name__ == "__main__":
    main()
