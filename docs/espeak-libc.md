# espeak-ng: C library and floating point

What espeak-ng needs at run time, as input for `src/libc/` and for the
Phase 0 measurements. Static reading of upstream `fe4ad0aa` on 2026-12-17,
then checked with the 68020 builds in vamos. Speed was
measured the same day, see the end. Repeat at every espeak-update.

## Files we need

- Run time: common, mnemonics, error, dictionary, encoding, intonation,
  langopts, numbers, phoneme, phonemelist, readclause, setlengths, ssml,
  soundicon, synthdata, synthesize, tr_languages, translate, translateword,
  voices, wavegen, speech, espeak_api; plus `ucd-tools` for Unicode.
- Optional: klatt (see below).
- Left out: mbrowrap, synth_mbrola, compilembrola, event, fifo,
  espeak_command (threads: USE_ASYNC off), sPlayer and speechPlayer (C++),
  libsonic, pcaudiolib.
- Only in the tool that builds the data on the PC: compiledata, compiledict,
  spect, ieee80. The run time uses two functions of compiledict, DecodeRule
  and print_dictionary_flags, for debug traces only: replace with stubs.

## C library functions used at run time

| Group | Functions |
|---|---|
| Memory | malloc calloc realloc free |
| Bytes and strings | memchr memcmp memcpy memset strcasecmp strcat strchr strcmp strcpy strdup strlen strncat strncmp strncpy strrchr strstr strtok |
| Characters | isalnum isalpha isspace tolower (the isw* functions come from ucd-tools) |
| Wide strings | wcschr wcslen wcsncmp wcsncpy; wcstod in ssml.c only |
| Numbers | atoi strtol |
| Formatting | sprintf snprintf: %s %d %c %x %ld with width and precision, no floating point |
| Parsing | sscanf: %d %x %c and %s with width, no floating point |
| Files, read only | fopen fclose fread fgets fgetc; fseek ftell in soundicon.c only; stat (size, is it a directory) |
| Directories | opendir readdir closedir (voice list in voices.c) |
| Messages and traces | fprintf printf fputc assert: stubs or debug log |
| Other | qsort getenv setlocale time (random seed) exit |
| SSML audio files only | mkstemp tmpnam remove close |
| Threads and waiting | usleep, only in code left out by USE_ASYNC and pcaudiolib off |

Notes:

- Data files are read whole into memory, so a few functions over
  dos.library are enough; no buffered stdio is needed.
- setlocale, getenv, time and exit must not reach a device: fixed values or
  removed in the fork.
- Without an audio device the fork accepts buffers down to 10 ms (upstream:
  60 ms at least). The worker uses 20 ms, to hear of AbortIO sooner: the
  sound is the same and it costs 0.06% more cycles.
- wchar_t is 32 bits on the three compilers.
- `char` is signed on 68k and unsigned on OS4 and MorphOS: same source,
  different behaviour if code relies on the sign. Compare phonemes on the
  three systems. OS4 is built with `-fsigned-char` (2026-12-20), so that it
  behaves as the 68k and Linux, where the references are made.
- gcc for 68k calls `__umoddi3` (64-bit remainder) for `espeak_rand`
  (common.c:390) on every CPU, and also `__muldi3` with -m68060.

## Floating point

| Where | When it runs | Voices | Cost (estimate) |
|---|---|---|---|
| wavegen.c:629-651, peaks advance | every 64 samples | all | about 24 additions and 24 conversions, 345 times per second |
| wavegen.c:1276-1297, SetSynth | every spectrum frame | all | about 24 divisions and more |
| speech.c:546, event time | every event | all | negligible |
| wavegen.c:671-699, resonator setup (exp, cos) | start-up; every 64 samples with breath | breath voices | 1 exp and 1 cos per breath formant |
| wavegen.c:718-737, ApplyBreath | every sample | breath voices | 5 operations per breath formant, plus `espeak_rand` |
| klatt.c, parwave | every sample | Klatt voices | 100-150 operations: 2-3 million per second |
| klatt.c, flutter (3 sin), resonator setup (exp, cos) | every frame | Klatt voices | high without FPU |
| wavegen.c:392 (cos) | start-up, only if the rate is not 22050 Hz | — | none |
| ssml.c:192 (pow), 175 (wcstod) | SSML prosody in semitones | — | rare |

All the rest, including the harmonic synthesis of normal voices, is integer.

- Our own voices, `bts-male` and `bts-female`, have no breath.
- Breath: variants f2 f3 f5 whisper whisperf Alicia caleb Demonic Reed
  sandro Storm victor. f1, f4 and m1-m7 have none. The voices of our seven
  languages do not use it by themselves.
- Klatt: klatt klatt2-6, robosoft robosoft2 robosoft3, UniRobot, adam,
  announcer, benjamin, caleb, david, edward edward2, mike2, Reed.

## FPU and compiler

Checked with a small test file of ours, gcc 6.5.0b:

- `-m68020 -m68881` calls the library for sin, cos and exp;
  `-ffast-math` emits `fcos` and `fetox`: never use it.
- Converting double to int emits `fintrz` with `-m68881`. The 68040 does not
  have it in hardware (*to verify in the manual*) and the peaks advance uses
  it all the time: one more reason to try fixed point there.
- Our own sin, cos, exp and pow (`src/libc/common/math.c`) have no such
  instruction.
- libgcc has no double precision arithmetic for the build without FPU: it comes
  from mathieeedoubbas.library (`src/libc/os3/softfloat.c`).
- With `-m68881`, functions of libgcc that return a floating point number, such
  as the conversion from `long long` to `double`, leave it in fp0 while the
  compiler reads d0/d1: wrong results without a warning. Seen on 2026-12-17
  with a test; espeak-ng has no such conversion. The Makefile stops the link if
  one appears.

## Stack

Large local data on 68k: 36 KB in MakePhonemeList (phonemelist.c:155), about
10 KB in TranslateClause, 6 KB in CalcPitches (intonation.c:936), and path
buffers of 4 KB each (N_PATH_BUF), up to two in the same function. The worker
process needs its own large stack. Measured in vamos with one English
sentence: 47 KB used. The tests of `tests/host`, with random and very long
texts, use at most 48.3 KB on 68k (`make test-vamos-unit` prints it), so 64 KB
is enough for our own calls but leaves little room for SSML.
The worker of backtosay.library has 96 KB and uses 46.7 KB
(`tests/vamos/test_narrator.c` checks it).
Our `limits.h` has a PATH_MAX of 256, so a path takes 256 bytes instead of 4 KB:
longer paths of the voice data are refused. The deepest chain of calls has no
paths, so the figures above did not change.

## Our C library (`src/libc`, 2026-12-17)

The engine, the tests and ttsbench use nothing else on 68k, headers included;
only the voice compiler of `make check-data` still needs libnix.

- `common/` is portable: `tests/host/test_libc.c` prints the same lines with
  the library of Linux, with ours on Linux and with ours on 68k.
- `os3/` has files over dos.library, memory on an exec pool (freed all at once,
  with what espeak-ng never frees), arithmetic without FPU, and the start of
  Shell programs.
- It is for one process only, and needs dos.library V39.
- Standard output and errors go nowhere, unless `start.c` gives them the Shell.
- There is no exit() for a library: it must not be needed. Open espeak-ng with
  `espeakINITIALIZE_DONT_EXIT`.
- Against libnix, 68k cycles counted in vamos on the medium English text: plain
  and our voices 0.5-1% fewer, phonemes alone 2.5% fewer, breath 1% more, Klatt
  with FPU 5% more (vamos counts an fsin as if every FPU had it). Work done
  inside mathieeedoubbas.library is not counted. Programs are 12-16 KB smaller.
- Not tested: too little memory, since vamos stops by itself when it ends.
- Differences wanted: time() is always 0, getenv() finds nothing, assert() does
  nothing, mkstemp() fails.

## First results of the 68020 builds (vamos, not a speed test)

- Programs of 417-424 KB with -O2 and 367-373 KB with -Os, stripped, with
  libnix and Klatt.
- Memory taken after loading the engine and English: about 905 KB, program
  excluded. Almost all of it is voice data.
- Phonemes are the same as on Linux in the seven languages, so the signed
  `char` of 68k makes no difference in the test sentences.
- Audio without FPU is identical to Linux, sample by sample, for a normal, a
  breath and a Klatt voice. With FPU the normal voice differs in about 200
  samples of 106750, by 17 at most.
- gcc 6.5.0b stops with an internal error on langopts.c at -O2; the Makefile
  turns off the peephole2 pass for that file.

## Speed (2026-12-17, `make bench`)

Real-time factor (RTF) of the medium sentences with -O2; below 1 is faster
than speech, the threshold is 0.5. Latency is the worst short phrase.

| Machine | Build | Normal voice, 7 languages | Breath (en+f5) | Klatt (en+klatt4) | Latency |
|---|---|---|---|---|---|
| Amiberry, 68030 + 68882, about 56 MHz | no FPU | 0.77-0.89 | 4.11 | 14.57 | 84 ms |
| the same | FPU | 0.72-0.83 | 1.07 | 1.87 | 79 ms |
| Vampire V4 | no FPU | 0.15-0.17 | 0.57 | 2.13 | 16 ms |
| Vampire V4 | FPU | 0.14-0.17 | 0.19 | 0.30 | 16 ms |

- The build without FPU still calls mathieeedoubbas.library, which may use an
  FPU: without one, breath and Klatt can be slower than in the table.
- -Os is 11% slower than -O2 on the 68030 and saves 51 KB.
- 95% of the cycles of a normal voice are in WavegenFill, about three quarters
  in the loop that adds the harmonics (46 for each sample in English).
  Prototypes with identical audio, cycles counted in vamos: 1.21 times faster
  in C, 1.31 in assembler. Not enough to bring that 68030 to 0.5.
- A voice asked by name (`en`) makes espeak-ng open all the voice files: 128
  files instead of 6 with the path (`gmw/en`). On the Vampire, over the
  network, it took 97 seconds. Our code must always use the path.
- The Vampire ran Kickstart 40.68 and Workbench 45.5 (AmigaOS 3.9 family);
  core version not noted.
- Not measured: 68060, 68040, PiStorm, a 68020 at 14 MHz.
