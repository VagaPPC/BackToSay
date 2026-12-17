---
paths:
  - "src/gui/**"
  - "src/say/**"
  - "src/prefs/**"
---
GUIs of Say and BackToSay prefs.

- MUI on all three systems, one shared code base; use only features that
  Zune also has, so AROS needs no rewrite. LGPL MUI classes (NList,
  TextEditor, BetterString…) are allowed.
- The GUIs never link espeak-ng: they talk to narrator.device and
  translator.library like any other program.
- All strings through the locale catalog; the UI language comes from the
  system Locale, never from the voice language.
- Without MUI, Say from Workbench shows a short message explaining what to
  install; Say from Shell and SPEAK: work without MUI.
- Say GUI: while speaking, an animated mouth driven by the CMD_READ mouth
  shapes (width, height); keep it light enough for a 68020.
- Prefs: language list holds every language as male and female voice plus
  "System language male/female"; a separate Effect field; Test and Stop
  buttons using the current, even unsaved, settings. Effect names are
  translated like every other string.
- About window: logo, name, $VER, author, license, contacts, "Special Boing
  Thanks" button. 68k: static boing ball picture and nick + reason list.
  OS4 and MorphOS: animated Boing demo, thanks in random order, precomputed
  ball, integer-only per frame, redraw only the changed area.
