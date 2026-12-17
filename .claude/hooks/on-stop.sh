#!/bin/sh
# BackToSay - Stop hook: Claude may not finish while make check fails.
# Runs only when tracked or new files changed, so plain conversation
# turns stay fast. Exit 2 sends Claude back to work with the output.
# SPDX-License-Identifier: GPL-3.0-or-later

cd "${CLAUDE_PROJECT_DIR:-.}" || exit 0

# Until Phase 0 creates the Makefile there is nothing to check.
[ -f Makefile ] && grep -q '^check:' Makefile || exit 0

if git diff --quiet HEAD -- && [ -z "$(git ls-files --others --exclude-standard)" ]; then
    exit 0
fi

out=$(make check 2>&1)
status=$?
if [ $status -ne 0 ]; then
    echo "make check failed - fix it before finishing:" >&2
    echo "$out" | tail -n 40 >&2
    exit 2
fi
exit 0
