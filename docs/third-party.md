# Third-party components

Updated at every espeak-update and before every release. "Effect on us" is
what matters: a bug that cannot reach our code is noted and closed.

| Component | Version | Where | License | Notes |
|---|---|---|---|---|
| espeak-ng | upstream master pinned at `fe4ad0aa` (2026-12-15, 1.53.0 in development); decided 2026-12-17, move to 1.53.0 when released | `third_party/espeak-ng` (submodule, our fork, branch backtosay) | GPL-3.0-or-later | see below |
| MUI classes (NList, TextEditor, BetterString…) | as used | system / SDK | LGPL-2.1 | only in GUIs |
| MUI | 3.8+ on OS3 (minimum *to verify*), system on MorphOS, OS4 | system | not free | GUIs only, covered by our exception, `COPYING.MUI` |
| AHI | user installed (OS3), system (OS4, MorphOS) | system | — | headers only at build time |
| clib4 | SDK | OS4 SDK | BSD-3-Clause | Say and prefs on OS4 only, never in device or library |

## espeak-ng: candidate versions

Checked on 2026-12-17 by reading the source of each version: "guarded" means
that the check is present in the code. Only master was also built and tested.

| Version | Date | CVE-2023-49990…49994 | Notes |
|---|---|---|---|
| 1.51.1 | 2022-06-21 | none of the fixes | also needs the big-endian wav patch; excluded |
| 1.52.0 | 2024-12-12 | upstream fix `58f1e0b6` included, but 49991, 49992 and 49994 still have unguarded paths | last release |
| master `fe4ad0aa` | 2026-12-15 | all five guarded | not a release; about 130 commits on `src/libespeak-ng` since 1.52.0, about half of them since August 2026 |

## espeak-ng: known issues and their effect on us

On Amiga there is no memory protection: an overflow can crash the whole
system, so a path that is only theoretical on Linux still matters here.
Debian marks the five CVEs as fixed in 1.52.0 because it tracks only
`58f1e0b6`, which upstream wrote for the published crash files; the table looks at the code.

| Item | 1.52.0 | master `fe4ad0aa` | Action |
|---|---|---|---|
| CVE-2023-49990 buffer overflow, SetUpPhonemeTable (synthdata.c) | `58f1e0b6`; stale pointers remain in `phoneme_tab` after a table switch (synthdata.c:369) | table cleared on switch, `bd2bfe9b` | needs master or a backport |
| CVE-2023-49991 buffer underflow, CountVowelPosition (synthdata.c) | `58f1e0b6`; `plist--` has no lower bound (synthdata.c:463) | bounded by `plist_start`, `8afe77ba` | needs master or a backport |
| CVE-2023-49992 buffer overflow, RemoveEnding (dictionary.c) | `58f1e0b6`; reads before the word (dictionary.c:2988, 2997) | guarded, `f6ec04a2` | needs master or a backport |
| CVE-2023-49993 buffer overflow, ReadClause (readclause.c) | fixed, `1a7ecfc2` | fixed, with later fixes (`f55e93b4`, `67a134f5`) | reachable from any input text: add to our tests |
| CVE-2023-49994 floating point exception, PeaksToHarmspect (wavegen.c) | `58f1e0b6`; integer division by `p->left>>8` and `p->right>>8` not guarded (wavegen.c:479, 481) | width clamped to at least 1, `b943edb4` | needs master or a backport. It is an integer division by zero: CPU exception on 68k with or without FPU, wrong result on PPC |
| Other memory-safety fixes after 1.52.0 | missing | about 20, e.g. `210dcced`, `196b070f`, `603cad47`, `cdc2d6b9`, `229d7cab`, `c7e10930`, `bbffc3f5`, `f3b4112d` | needs master or backports |
| Debian patch big-endian (wav loading, soundicon.c) | merged, `2c524ec8` | merged | none |
| Debian patch libsonic-bigendian (wavegen.c) | missing | merged, `992bf6ed` | only if we build with libsonic |
| Debian patch klatt-garbage (out-of-bounds read, klatt.c) | missing | merged, `938fea0a` | needed if we use Klatt voices |
| Part of the voice data is in host byte order: `phontab`, `phonindex` and the spectra in `phondata` (structures and shorts, compiledata.c). `intonations` and the dictionaries are byte sequences | yes | yes | made on Linux with `ESPEAK_DATA_BYTE_ORDER`, our change to compiledata.c (`7c98b2bd` in our fork, branch `backtosay`; to be offered upstream). `make check-data` compares them with those of the 68k compiler: identical on 2026-12-17, dictionaries included |
| A word of more than 199 phonemes in `[[ ]]` is written past the end of `word_phonemes`, `EncodePhonemes` (dictionary.c) | *not checked* | yes | fixed in our fork, branch `backtosay`, `5ea8386a`: the function takes the size of the buffer; test `tests/encode_phonemes_bounds.c`. Not reported upstream |
| Audio samples are written low byte first on every CPU (wavegen.c, klatt.c) | yes | yes | swap before AHI on 68k and PPC |
| `endian.h` needs `__has_builtin`, missing in gcc 6.5 | *not checked* | yes | our `src/engine/os3/endian.h`; candidate for a fix upstream |
| Language data, en it fr de es el pl | — | small changes to rules and lists, large new emoji lists | compare phonemes with 1.52.0; consider leaving emoji out to save RAM |
| Open issues on it, en, fr, de, es, el, pl | — | — | *to do*: list known pronunciation errors so testers do not report them again |

The crash files of upstream (`tests/crash_vectors/`, 5 in 1.52.0 and 22 in
master) run in `make test-host`, built with address and undefined-behaviour
sanitizers: all 36 cases pass on `fe4ad0aa`, the five CVEs included.
