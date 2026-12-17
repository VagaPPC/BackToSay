---
name: language-pack
description: Build or check BackToSay language packs (espeak-ng data per language) with the engine version they need. Use when adding a language or after rebuilding espeak-ng data.
---

- A pack holds the compiled dictionary of one language, its phoneme data if
  separate, its sample sentence (used by Say's DEMO button and by the Test
  button in prefs) and a small header with language code, name and the
  espeak-ng version it was built with.
- Data is built big-endian for 68k and PPC; verify by loading it with the
  vamos test, never assume.
- English is always installed and cannot be deselected.
- Effects (Robot, Retro, Alien, Elvish, Klingon, Beyond the grave, Monday
  morning, Rock Star) are espeak-ng voice variants, not packs. espeak-ng takes
  one variant at a time, so the build generates every voice x effect
  combination (male and female, 16 files under 1 KB each).
- After building, report the size of every pack.
