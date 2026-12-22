# BackToSay

Free speech stack for AmigaOS 3.x (68020+), AmigaOS 4.1 and MorphOS, built on
espeak-ng: narrator.device, translator.library, speak-handler (SPEAK:), Say and
the BackToSay preferences program. Goal: old programs (AMOS, Wordworth, SayToy,
scripts using Say) keep working unchanged, with a clear voice in many
languages.
License: GPL-3.0-or-later (see COPYING; MUI exception for the GUIs only,
see COPYING.MUI).

## Commands

- Full check (must pass before finishing any task and before every push): `make check`
- Build one target: `make PLATFORM=os3` (`mos` in Phase 5).
  One 68020 variant: `make os3 OPT=O2|Os FPU=0|1`
- AmigaOS 4, native PPC: `make os4` (ttsbench, backtosay.library,
  narrator.device, translator.library, Say, speak-handler, the
  BackToSay preferences; built by `make check` too); the
  bench drawer for the X5000: `make bench-os4`; the drawer of the native
  device asked by the 68k tests: `make try-os4`, then, with the drawer
  back in build/try-os4, `make try-os4-results`
- MorphOS, native PPC: `make mos` (ttsbench, backtosay.library,
  narrator.device, translator.library, Say, speak-handler, the BackToSay
  preferences; built by `make check` too); the bench drawer for the Mac
  mini: `make bench-mos`; the drawer of the native modules with the 68k
  tests: `make try-mos`, then, with the drawer back in build/try-mos,
  `make try-mos-results`
- Library and device functions: `src/<component>/common/<name>.sfd`, made
  into tables, gates and OS4 interfaces by sfdc at build time
- espeak-ng on Linux with sanitizers: `make test-host` (one file: `make test-host T=tests/host/<name>.c`)
- 68k tests with vamos, phonemes and audio against Linux: `make test-vamos`;
  only the tests of `tests/host`, which must also pass there: `make test-vamos-unit`
- Our narrator.device in vamos, with the silent AHI of `tests/compat/fake_ahi.h`,
  our translator.library and our Say: `make test-vamos-device`
- Drawer to hear our narrator.device on an Amiga with AHI, in `build/try`:
  `make try` (`SAY` in `local.mk`: drawer with the original Say)
- Benchmark drawer for Amiberry and real machines, in `build/bench`: `make bench`
- Big-endian voice data against the 68k compiler, slow, at every
  espeak-update: `make check-data`
- Questions to the original narrator and translator, local only (`ORACLE` in
  `local.mk` says where they are): `make oracle`. Its timing on an Amiga:
  `make timing` (`TIMING` in `local.mk`)
- `make V=1` shows every command. Paths of this computer (`ESPEAK_SRC`,
  `JOBS`) go in `local.mk`, ignored by git.
- The manual, docs/guide/<language>.md made into AmigaGuide in
  `build/guide`: `make guides` (also part of `make check`)
- Release archive, Linux only: `make dist` (`DIRTY=1` for a trial)

Compiler versions (read from the binaries on 2026-12-17; after an SDK update run
`$(M68K_CC) --version`, `$(OS4_CC) --version` and `$(MOS_CC) --version` again
and update this list):

- OS3: `m68k-amigaos-gcc (GCC) 6.5.0b 220613185627` (bebbo), binutils
  2.35.2.220616-192118, NDK 3.9
- OS4: `ppc-amigaos-gcc (adtools build 11.5.0) 11.5.0`, binutils 2.40,
  SDK 54.16, clib4 2.5
- MorphOS: `ppc-morphos-gcc (GCC/MorphOS) 9.5.0`, binutils 2.45.1,
  SDK 20260529 (gcc 15 only by explicit decision)

Changing a compiler version is a decision between phases, followed by a full
regression run.

## Compatibility

`docs/compat-contract.md` is the contract. Compatible means compatible in
syntax: request structures, accepted values, error codes, commands, timing of
replies, Say and SPEAK: options. The sound is the new espeak-ng sound.
Every behaviour change in narrator, translator, speak-handler or Say must cite
the contract rule it follows (e.g. NAR-012) or add a new rule with the
compat-rule skill. When documentation and the original's real behaviour
disagree, the real behaviour wins.

## Gotchas

- 68k and PPC are big-endian; AROS on PC is little-endian. Never read binary
  data with casts: use the endian-safe helpers in `src/core/`.
- espeak-ng is not reentrant: only the narrator worker process calls it, one
  request at a time. No mutable globals outside the worker.
- espeak-ng writes audio samples low byte first on every CPU: swap them
  before AHI on 68k and PPC.
- espeak-ng seeds its noise from the clock: call `espeak_ng_SetRandSeed`
  before comparing audio (breath voices).
- No standard C library inside device or library code: use our small libc on
  an exec memory pool (`src/libc/`), extended only with what espeak-ng needs.
- FPU build: never convert between `long long` and `double`, gcc gives wrong
  results (docs/espeak-libc.md). The Makefile refuses to link it.
- 68k stacks are small: no large local arrays, no deep recursion.
- 68040/060 have no FPU trigonometric instructions in hardware (emulated by
  68040/68060.library, very slow): never let the compiler emit them.
- Buffers in Fast RAM, never Chip RAM unless the hardware needs it.
- No self-modifying code, no busy waiting: time with timer.device.
- Legacy apps are 68k: native OS4 and MorphOS libraries and devices must keep
  68k entry points (see the amiga-abi skill).
- Detect speed by measuring, not by CPU type (PiStorm reports a 68040).
- Never write code from Devitt's translator.library or from Commodore: read
  their documentation, write our own. The owner's own projects may be reused.
- Never write the internal Gitea address in any file. Public files name
  GitHub only.
- `third_party/` is read-only here: espeak-ng changes go to our fork.

## Conventions

- C99. `src/core/` has no Amiga headers and builds and runs on Linux.
- Code layout: `src/<component>/{common,os3,os4,mos}`; `aros/` is reserved for
  the AROS collaborator.
- Names and comments in English; comments explain why. Write them together
  with the code.
- Every new source file starts with the GPL-3.0-or-later header.
- Versions: all components share `45.<public release>`; the build number only
  in the version string text: `$VER: name 45.0 (DD.MM.YYYY) build 123`.
- Optimise only hot paths (audio synthesis, phoneme conversion, worker) and
  only with a measurement. Size budget +10% per binary, speed budget +5%.
- GUIs: MUI on all systems, using only features that Zune also has.
- UI language comes from the system Locale; the voice language never changes it.

## Agents

- docs-writer: documentation, AmigaGuide, draft translations.
- github-ops: issues, labels, PR text, changelog, release notes.
- test-runner: runs tests and benchmarks, reports failures only.
- explorer: searches espeak-ng sources and old SDKs.
- compat-reviewer: read-only review of changes against the contract.
Ask agents for short summaries.
