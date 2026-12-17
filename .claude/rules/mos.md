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
