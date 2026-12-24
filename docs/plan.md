# BackToSay - project plan

*"Amiga speaks the way we always dreamed"* - free speech stack for
AmigaOS 3.x, AmigaOS 4.1 and MorphOS, built on espeak-ng.
Goal: old programs and scripts keep working unchanged, with a clear
voice in many languages.
This file summarises the decisions of the design sessions; the details of
compatibility are in `compat-contract.md`.

## Architecture

- narrator.device v45: unit 0 = narrator phonemes (classic), converted to
  espeak-ng; unit 1 = text + language (new). Worker process, audio via AHI,
  CMD_READ mouth shapes and sync.
- translator.library v45: Translate() compatible, Devitt v42/43 interface,
  new functions after the last slot.
- speak-handler (SPEAK:), Say, BackToSay prefs (SYS:Prefs/BackToSay).
- backtosay.library (private, decided 2026-12-17): the portable core (C99,
  espeak-ng + phoneme and parameter conversion), our small libc and the
  worker process. narrator.device and translator.library are thin shells on
  it: one copy of the engine in memory, one file that changes with the FPU.
- GUIs in MUI on all systems, native binaries, Zune-compatible subset.

## Compatibility

Syntax only: structures, values, error codes, commands, timing, options.
The sound is new. Parameters without equivalent are accepted and ignored.
Factory default rate/pitch/sex use the prefs voice. Robotic mode = Robot
effect. Narrator phonemes are always English.

## Languages and voices

- 1.0: English, Italian, French, German, Spanish, Greek, Polish (Russian
  later, 8 MB dictionary). English always installed; missing language data
  falls back to English (Say with LANG= warns, RC 5).
- Default voice: espeak-ng at 140 words per minute, with our softer
  variants `bts-male` and `bts-female` in `data/voices` (decided 2026-12-17
  after listening; the sound is synthetic by design).
- Prefs list: each language as male and female voice, plus "System
  language male/female" (default, follows the Locale).
- Priority: in-text language, Say LANG=, cautious detection (only when sure,
  installed languages only), prefs language.
- Effects: None, Robot, Retro, Alien, Elvish, Warrior, Beyond the grave,
  Monday morning, Rock Star. Heavy effects: warning on slow CPUs, disabled
  where real time is impossible (measured in Phase 0).
- Phonemes of any language between [[ ]] (espeak-ng notation); SSML in
  expert mode; one in-text command format based on Devitt's.
- Encodings: built-in tables (Latin-1, Latin-2, Greek, Cyrillic) and UTF-8.
- UI language always from the system Locale.

## Say and SPEAK:

- Say: original dash options unchanged; new keywords LANG=, VOICE=,
  CHARSET=. From Shell like echo; no text + pipe = read the pipe; no text, no
  pipe = usage. From Workbench: MUI GUI with status, optional phoneme
  window, DEMO, Prefs, animated mouth.
- SPEAK: one mount; Fritsch options (o, a, d) kept; language with opt/lit.

## Prefs

Language/voice, effect, rate/pitch/volume per voice, AHI unit (default 0),
Test and Stop buttons, Apply, factory-defaults trick switch, debug log. Settings
in ENV:BackToSay/ (ENVARC: copy).

## Platforms and performance

- Two 68k builds, both for 68020 instructions with -O2: one for systems with
  an FPU, one without; the installer picks by FPU (decided 2026-12-17: on the
  Vampire the FPU makes breath 3 times and Klatt 7 times faster). OS 3.1, also
  3.2, 3.9, ApolloOS checked by the owner; native OS4 and MorphOS binaries keeping 68k entry points. AROS by a
  collaborator from our sources.
- Minimum CPU (decided 2026-12-17, plan B): 68060, Vampire, PiStorm. Measured
  on the Vampire V4; PiStorm works (the owner, 2026-12-22); the 68060 is
  taken as fine, since a fast 68030 runs it and -m68020-60 has no
  instruction the 68060 lacks. Speed
  is measured, not deduced from the CPU type. Better systems may get more.
- Below the minimum, for example on a fast 68030, the programs start; the
  preferences warn, only then, when the plain voice takes more than 80% of
  the processor as the worker measures it (decided 2026-12-20: measured,
  not guessed from the CPU; no warning in the installer, which cannot
  measure before the restart). OS4 and MorphOS: BTS_LVO_SPEED needs its
  entry there too. Figures in `docs/espeak-libc.md`.
- RAM: measured; all used languages stay loaded, freed on low memory.
- Systems below the minimum get the warning but no support; no quality
  compromise.
- The FPU build has no instruction the 68040 and 68060 emulate (fmovecr,
  fintrz, reported by a beta tester): -m68020-60 since 2026-12-20. Not
  measured: the owner decided the speed is enough (a tester runs it even on
  a 68020, with much CPU). MUI stays needed for Say and the preferences.
- Before 1.0 (decided 2026-12-22, moved from "after the beta"): on OS3
  only, a cycle gadget in the preferences chooses the output, AHI (the
  default) or audio.device. With audio.device the voice is 8 bit at
  22050 Hz from small Chip RAM buffers, on the channels the request asks
  in nm_masks, with its priority, as the original narrator: programs that
  play on the other channels keep them. OS4 and MorphOS keep AHI (their
  audio.device is built on it). The installer writes audio.device in the
  preferences when DEVS:ahi.device is missing.

## Distribution

- One archive `BackToSay_45.<release>.lha` (drawer `BackToSay/`,
  `Install-BackToSay`), three systems, all language packs. Easy2Install
  reads the version from the archive name and the installed $VER.
- Installer: Expert level, system auto-detected, checks CPU speed, AHI unit
  0 configured, MUI version; mounts SPEAK: at once (no reboot); backs up
  originals only on first install; uninstall restores or removes; greeting
  in English at the end as audio test (decided 2026-12-19: in the Locale
  language it was spoken badly).
- Versions: `45.<public release>` for every component; build number only
  in the version string text.

## Roadmap

0. Feasibility: espeak-ng 68k speed (with/without FPU, -O2/-Os), big-endian
   data, C functions used, Klatt and effects cost, binary size.
   Thresholds: RTF ≤ 0.5 (medium sentence), latency ≤ 0.5 s (short phrase).
1. Core on Linux, interface tests (vamos).
2. Restricted beta: narrator + compatible Translate() + Say 68k, minimal
   installer. English only. Steps (approved 2026-12-17):
   1. engine on our small libc, same tests;
   2. timing of the original narrator in Amiberry (contract, section 11);
   3. narrator.device: worker, queue, AHI, mouths and events. Each phrase is
      made in memory faster than it is spoken, so that Translate() never
      waits for the speech to end. In two parts: first backtosay.library and
      the device with queue, voice and interruptions, tested in vamos with a
      silent AHI; then mouths, events and the test in Amiberry;
   4. translator.library, Translate() only;
   5. Say for the Shell: original options and pipe. It replaces the original
      in SYS:Utilities, whose windows come back with the GUI of Phase 3;
   6. minimal installer (backup, uninstall), tests on real machines.
3. translator Devitt/new functions, SPEAK:, languages, MUI GUIs. Steps
   (approved 2026-12-18), one beta for the testers at the end:
   0. debug log, first, so that the owner uses it in every step: the
      BackToSay-Debug icon in the drawer turns it on and off with a double
      click (ENV:BackToSay/ only: off again after a restart; off by
      default); its tooltypes say the file (default RAM:BackToSay.log) and whether
      the spoken texts go in it (TEXT, off by default, they are private).
      Since 2026-12-19 the preferences turn it on (the owner's decision):
      BackToSay-Debug is gone; without MUI, ENV:BackToSay/Debug by hand.
      narrator.device, translator.library, backtosay.library and Say follow
      it. In the log: versions, CPU, FPU, OS, AHI, free memory; every open,
      close and request with its fields and answer; every error with its
      reason; AHI, voice data and memory failures; holes in the sound and
      the speed measured. Kept in memory and written to disk in the pauses
      between sentences at low priority, so that it never changes the
      timing of the speech; limited in size;
   7. BackToSay preferences in MUI (Zune too), ENV:/ENVARC:, Locale
      catalogs, before the languages (decided 2026-12-18). First version:
      voice (male, female), rate, pitch and volume, AHI unit, the factory
      defaults trick switch, the debug log (on/off, file, TEXT; always in
      ENV: only, so a restart turns it off even after Save). Language,
      effect and whatever does not work yet are shown disabled until their
      step. Settings: a text file of KEY=value lines in ENV:BackToSay/
      (Use) and ENVARC:BackToSay/ (Save); the library reads it again at
      most once a second, between sentences, so a change counts from the
      next sentence without a restart. Without MUI the program says so and
      the file can be changed by hand. Done 2026-12-18 and tried on the
      Vampire: one rate and pitch for now; rate and pitch for each voice
      come with the list of languages and voices (step 1), the full About
      window with the Say GUI (step 8), shared by both;
   1. language packs: Italian, French, German, Spanish, Greek, Polish, with
      the prefs list of each language as male and female voice, each with
      its own rate and pitch,
      big-endian data and the fallback to English; memory and speed of each
      language measured on the Vampire; a test text for each language
      (numbers, dates, accents) for the owner to hear. Done 2026-12-18 with
      step 2 and heard on the Vampire; every voice starts at 140 words per
      minute, as chosen in Phase 0. Still to do: the memory and speed of
      each language from the debug log of the Vampire;
   2. narrator.device unit 1: text and language (contract, section 10).
      Done together with step 1, so that the owner hears every language
      (decided 2026-12-18): the language is in an extended request
      (NDF_BTSIORB, include/devices/narrator_bts.h), the text in the usual
      8-bit set of its language until the tables of step 3; the language
      of the preferences for old programs (Translate(), unit 0) is decided
      in step 3, with Devitt's accents;
   3. translator.library: the interface of Devitt's 42.4/43.1 (Translate,
      TranslateAs, LoadAccent, SetAccent, accent names, ENV:Sys/Translator.prefs,
      the in-text accent commands), from its documentation only (Aminet
      util/libs/translator42.lha and Tran43pch.lha), and our new functions
      after the last slot; the character tables (Latin-1, Latin-2, Greek,
      Cyrillic, UTF-8). Decided 2026-12-18: Translate() speaks the
      language of the voice of the preferences (its "system language"
      follows Locale), SetAccent() changes it for one opening, as Devitt's
      library bases do; in-text commands only in the 43.1 form (each after
      the character 7F), with Devitt's accent names; Devitt's .accent files
      and ENV:Sys/Translator.prefs are not read (espeak-ng does the work).
      Other languages keep their real voice through the narrator: the
      library keeps the text of its last translations that are not
      English only, and unit 0 speaks that text when exactly those
      phonemes come back; changed phonemes are spoken as phonemes. Done
      2026-12-18 (TRN-016 to TRN-021); the character tables move to
      step 4, with CHARSET= (decided 2026-12-18);
   4. Say: LANG=, VOICE=, CHARSET=, the order in which the language is
      chosen, cautious detection, Ctrl-C; the character tables (Latin-1,
      Latin-2, Greek, Cyrillic, UTF-8) for CHARSET= and a character set
      field of unit 1. Decided 2026-12-19: the cautious detection works
      wherever nothing chose the language (Translate(), so every old
      program, and unit 1 with no language), with a switch in the
      preferences, on by default; Say reads UTF-8 when the text holds valid
      UTF-8 sequences of more than one byte, unless CHARSET= says
      otherwise; the Cyrillic table comes with Russian, after 1.0. Done
      2026-12-19 (SAY-012 to SAY-014, TRN-022, U1-009, U1-010);
   5. SPEAK:, one mount, Fritsch options o, a, d, language with opt/lit.
      Decided 2026-12-19, after the answers of speak-handler 37.4
      (tests/compat/speak_oracle.c): whole sentences, spoken when they are
      complete or at Close, which reply when they have been spoken; the
      bugs of 37.4 are not copied (last character of each Write, one
      character in 510, letters above 127, "opt" alone female); options
      in the text (o1) at the start of each line, as Fritsch's readme says;
      opt/l<language> with the names of LANG=, and UTF-8 recognised;
   6. effects: Robot first, then the others, measured, with the warning on
      slow CPUs. Decided 2026-12-19: voice parameters of espeak-ng plus a
      light integer filter after the synthesis (ring modulator, echo, low
      fidelity, soft clipping), and Klatt or breath where they help, those
      marked heavy: warned in the preferences and left out by the worker
      when its measured speed is not enough; the effect follows the voice
      of the preferences (the programs that use it), robotic mode is the
      Robot effect; tuned first with WAV files on the PC, then on the
      Vampire;
   8. Say from Workbench: MUI window with status, phonemes, mouth, DEMO.
      Decided 2026-12-19: inside Say (from Workbench, and from the Shell
      with no text, as the original opened its windows), the console window
      without MUI; text, Speak, Stop, voice, status, Preferences button,
      animated mouth, phonemes, DEMO, rate and pitch sliders behind a "voice
      of the preferences" switch (on: the factory request, so the voice and
      effect of the preferences); a full MUI About window shared with the
      preferences; text files opened with Say or dropped on its window are
      read. After the Vampire test (2026-12-19): the phonemes can be edited
      and spoken as written, and a "the text is phonemes" switch speaks the
      text field as phonemes; the mouth sits on the right of the voice; the
      About shows the VagaPPC logo (LIBS:BackToSay/VagaPPC.iff), the Thanks
      window the boing ball; the preferences get Apply (Use without
      closing) and keep Test; the full thanks list comes from the owner
      before publishing; later (2026-12-20): effects also from the text and the
      phonemes, with the in-text commands of TRN-018 (7F \robot, NAR-089);
      the preferences keep their Effect for the old programs, Say gets an
      Effect list, cycling as in the preferences, that writes \robot in the
      field where the cursor is and replaces it while turning, the field
      showing the text of what was chosen and typed,
      EFFECT= from the Shell (SAY-016); then a Help button in place of
      Demo opens a window that sums up use, commands and phonemes (in the
      catalog, English and Italian), the Help key too; the Guide menu, in
      Say and the preferences, opens the manual of the whole package in
      MultiView: docs/guide/<language>.md, English and Italian (draft),
      made into AmigaGuide by tools/guide/md2guide.py at make check and
      make dist (.claude/rules/help.md); the window stays within 640 pixels;
   9. installer: language packs, MUI check, SPEAK: mount. Decided
      2026-12-19: the languages are chosen in the installer, English
      always, ticked the language of the Locale (BTSCheck LANGUAGE, since
      the Installer runs in English) and those installed already; without
      MUI 3.8 the installer asks whether to go on or stop; SPEAK: is
      mounted at once (done in step 6); the closing greeting is in English
      whatever the Locale, as the owner chose;
   Then the owner's test on the Vampire, and the beta goes to the testers.
   Done 2026-12-20, tested on the Vampire. Left for the beta, small: the
   drawer name of Greek on OS 3.2 (a tester asks), the full Special Boing
   Thanks list and the author's name.
4. OS4 native. Steps (decided 2026-12-20), each tried on the X5000 before
   the next:
   0. feasibility: our small C library on OS4 (start, memory, files through
      the interfaces of exec and dos), espeak-ng and ttsbench native PPC,
      speed and memory on the X5000. Built 2026-12-20: files.c and the
      pool now in src/libc/common for every Amiga system, only opening and
      start per system; -fsigned-char; `make bench-os4`. Run on the X5000
      2026-12-20: real-time factor 3-8 per thousand, 0.8-0.9 MB of RAM;
   1. backtosay.library, narrator.device and translator.library native,
      with the 68k entry points of the amiga-abi skill, so that the old 68k
      programs speak on OS4; AHI 6. Built 2026-12-20: the functions of the
      three in src/<component>/common/<name>.sfd, from which sfdc (68k
      toolchain) makes tables, gates, interface and 68k stubs at build
      time (decided: sfdc, not a generator of ours); the OS3 glue uses them
      too, with the vamos tests unchanged; the offsets written by hand in
      backtosay.h are checked against the .sfd at make check. On OS4 each
      opening of translator.library is a library of its own made with
      CreateLibrary (TRN-016); narrator.device writes its two 68k doors by
      hand, as sfdc's look for a main interface that a device has not.
      `make try-os4` and `make try-os4-results`. Run on the X5000
      2026-12-21: the 68k oracle programs get from the native device and
      library the answers of narrator 37.7 and translator 37.1. The device
      finds its manager in IDevice (ILibrary is NULL for a device); the
      68k test programs ask for the device by name and take their own
      request off the port, as WaitIO does;
   2. Say and SPEAK: native. Built 2026-12-21: the same sources, with a
      start of their own (src/say/os4, src/speak/os4) and the memory and
      port calls of OS4 (src/say/common/exec_calls.h); translator.library
      through its main interface, or in the emulator when the one
      installed is for 68k. Say has no MUI window until step 3: its
      console window takes its place (SAY-015). RunTryOS4 runs both, with
      SPEAK: mounted as BTSPEAK:. Run on the X5000 2026-12-21: the
      return codes expected, Italian heard right; the 68k test programs
      now free their ports at exit, as the Shell of OS4 checks;
   3. the preferences and the window of Say in MUI, the Guide menu.
      Built 2026-12-21: the same sources; gui.h gives the dispatchers and
      hooks of both systems, the types of the bases and the interfaces
      (gui_interfaces); MUI from its SDK. Say keeps no C library; the
      preferences use clib4 (decided 2026-12-21, after hearing that it
      needs LIBS:clib4.library 2.5, which a plain OS4.1 has not: the
      installer of step 4 installs it). RunTryOS4 WINDOWS opens both by
      hand. Run on the X5000 2026-12-21: both windows work in Italian
      (voice, mouth, Test, Guide, About, a dropped file); the text field
      now shows the sentence of a dropped file while it is spoken, on
      every system;
   4. the installer: one archive for OS3 and OS4, the installer picks the
      files by the version of the system; the voice data, big-endian, once;
      on OS4 clib4.library 2.5 for the preferences, unless a newer one is
      there. Built 2026-12-21: make dist puts the native files in
      Files/OS4 and the licences of clib4 in Licenses/clib4; the installer
      takes them when exec is 50 or newer and there is no MOSSYS: (MorphOS
      has exec 50 too), and skips the check of the 68k processor there.
      Installed on the X5000 and on AmigaOS 3, 2026-12-21. The Installer
      of OS4 stops at a Shell command that fails: such commands (Delete
      of drawers, Mount of SPEAK:) go through a script that ends with 0,
      and SPEAK: is mounted from its DOSDrivers file by its path;
   5. the animated Boing in the About window (rule gui.md), which MorphOS
      then reuses. Done 2026-12-21: src/gui/common/boing.c, the scene of
      Boing.c of VagaFileManager (the owner's) as a MUI class in the
      Special Boing Thanks window: ARGB with WritePixelArray on screens of
      15 bits or more, pens on a palette; the field grows with the window;
      the thanks shuffled at each opening. The 68k keeps the still ball
      (decided 2026-12-21). MorphOS: pens only until cybergraphics'
      WritePixelArray is added in Phase 5. Tried on the X5000.
   Tests: no emulator of OS4 on Linux. `make check` builds OS4 without
   running it; `make try-os4` makes a drawer with the 68k tests of always
   (oracle and device questions, run under emulation against the native
   device: the 68k entry points) and native ones, run on the X5000 with a
   script that writes one file of results.
5. MorphOS native, on the Mac mini G4 (MorphOS 3.19 or newer), which sees
   the same share as the X5000. Three steps:
   0) Benchmark: our small C library starts on MorphOS (src/libc/mos:
      __start first, __abox__, a 256 KB stack through NewPPCStackSwap,
      exec and dos called as on OS3); `make bench-mos` adds ttsbench-mos
      and RunBenchMOS to build/bench.
   1) All modules together: backtosay.library, narrator.device and
      translator.library with 68k trap gates from sfdc, Say, SPEAK:, the
      MUI windows, the boing in ARGB through cybergraphics. `make try-mos`
      makes the drawer for the Mac mini, with the 68k tests of try-os4
      (tools/try/RunTryMOS).
   2) One installer and one archive for OS3, OS4 and MorphOS: the native
      files of MorphOS in Files/MOS, stripped keeping __abox__ and
      __start; the installer knows MorphOS by MOSSYS:. Installed and
      removed on the Mac mini.
6. Full installer, release 1.0.

After 1.0: Piper/Wyoming plugin, Russian, AMMX on 68080, singing mode
(phonemes + note + duration; demos Daisy Bell and Giro giro tondo, public
domain, with an original 90s pixel-art singer), optional Gitea Actions CI.

## Project

GPL-3.0-or-later (MUI exception for GUIs, `COPYING.MUI`; GUIs have an
"About MUI" menu item). Code on the internal Gitea,
mirrored to GitHub; issues and releases on GitHub, in English; testers
recruited on amigans.net. Documentation in Markdown (AmigaGuide generated),
user part translated, technical appendices in English.
