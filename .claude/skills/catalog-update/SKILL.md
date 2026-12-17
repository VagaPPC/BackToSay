---
name: catalog-update
description: Keep the locale.library catalogs of Say, prefs and installer in sync when program strings change. Use after any change to user-visible messages.
---

- The catalog description file is the source; add new strings at the end
  with a new ID, never renumber.
- Every language the package speaks gets the new strings: reuse existing
  translations (also of the owner's earlier projects, e.g. thanks texts),
  otherwise mark them as drafts to be reviewed.
- Strings missing from a catalog fall back to the built-in English.
- Report which languages now contain draft strings.
