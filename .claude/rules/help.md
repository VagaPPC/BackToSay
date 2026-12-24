Help texts of BackToSay: the Help window of Say and the AmigaGuide.

- Two texts with one content: the Help window of Say (catalog strings) is a
  short summary of the "Say" part of the AmigaGuide; the AmigaGuide is the
  full manual of the whole package (menu Guide, Help key on a control).
- Every change to Say's controls, its in-text commands, effects, languages
  or phonemes updates both texts in the same commit, in every language
  that has a guide (English, Italian, French, German, Spanish, Polish,
  Greek: all those of the catalogs).
- The source of the AmigaGuide is Markdown in docs/guide/<language>.md,
  converted by a script at `make dist`; never edit a .guide by hand. It is
  installed as HELP:<language>/BackToSay.guide.
- The tables of phonemes are the same in both texts, and match our table
  in src/core/narrator_phonemes.c and section 6 of the contract: change
  them together.
- Descriptions and examples are our own words: never text from the
  Commodore manuals or from Devitt's documentation.
- English is the reference; translations are drafts until a native
  speaker has read them, and say so.
