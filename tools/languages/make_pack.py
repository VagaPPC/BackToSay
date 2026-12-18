#!/usr/bin/env python3
# BackToSay - free speech stack for Amiga systems
# SPDX-License-Identifier: GPL-3.0-or-later
#
# make_pack.py SOURCE.txt OUT ENGINE: the pack file of one language, from
# data/languages/<code>.txt (UTF-8), in the character set it names, with the
# version of espeak-ng its dictionary was built with. The worker never reads
# it: the preferences list the languages that have one, and take SAMPLE.
import sys


def main():
    source, out, engine = sys.argv[1:4]
    keys = {}
    for number, line in enumerate(open(source, encoding="utf-8"), 1):
        line = line.rstrip("\n")
        if not line or line.startswith("#"):
            continue
        key, sep, value = line.partition("=")
        if not sep:
            sys.exit(f"{source}:{number}: not KEY=value")
        keys[key] = value
    for key in ("LANGUAGE", "CHARSET", "SAMPLE"):
        if key not in keys:
            sys.exit(f"{source}: no {key}")
    text = (f"# BackToSay language pack\nLANGUAGE={keys['LANGUAGE']}\n"
            f"CHARSET={keys['CHARSET']}\nENGINE={engine}\n"
            f"SAMPLE={keys['SAMPLE']}\n")
    try:
        data = text.encode(keys["CHARSET"])
    except UnicodeEncodeError as e:
        sys.exit(f"{source}: not all in {keys['CHARSET']}: {e}")
    with open(out, "wb") as f:
        f.write(data)


if __name__ == "__main__":
    main()
