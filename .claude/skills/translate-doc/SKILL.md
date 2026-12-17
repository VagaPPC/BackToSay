---
name: translate-doc
description: Draft a translation of the BackToSay user documentation into one of the languages the package speaks, marked as a draft to be reviewed. Use when the English user part changes or a new language is added.
context: fork
agent: docs-writer
---

Translate the user part of the English documentation into: $ARGUMENTS.

- Header: English version it is based on, and the line "Automatic draft, to
  be reviewed" in the target language.
- Use `docs/glossary/<language>.md` for Amiga terms; add new terms there.
- Keep the phoneme table of that language in the "Writing in phonetics"
  chapter.
- Technical appendices stay in English: do not translate them.
- Report the terms you were unsure about.
