---
paths:
  - "src/**/mos/**"
---
MorphOS shell (native PPC).

- Every library and device keeps 68k entry points (trap gates) for legacy
  68k programs; follow the amiga-abi skill.
- No libnix inside device or library code.
- Release builds are stripped keeping `__abox__` and `__start`
  (`--strip-unneeded -K __abox__ -K __start`), or the binary will not start.
- Every library and device has one function table, FUNCARRAY_32BIT_NATIVE
  then sfdc's gates (`--target=ppc-morphos`), which read the 68k registers
  (REG_A6...): 68k programs and native ones use the same table. Calls to
  another library go through EmulCallDirectOS (backtosay.h, speech.c).
- Code is built with `-G 0 -fno-common`: no small data, and every
  variable of backtosay.library in the .data and .bss it resets.
- `__start` in `.text` itself, the first function of the link. Processes
  that run our code: `NP_CodeType, CODETYPE_PPC`. MUI classes and hooks:
  a TRAP_LIB entry (GUI_DISPATCHER, GUI_HOOK, GUI_ENTRY in gui.h).
- The preferences use libnix, as on OS3; nothing else does.
- Every file declares `const ULONG __abox__ = 1;` itself, as the SDK and
  ttsbench do. With only the bare symbol of `--defsym` (no type), Say got
  no command line, ran in a task named "ppc.library", and speak-handler
  hung (Mac mini, 22.12.2026; with the variable Say gets its line).
  `make mos` checks it.
- 68k test programs for the Mac mini are built for 68000: the emulation
  misreads at least one 68020 memory indirect form (Makefile, O68).
