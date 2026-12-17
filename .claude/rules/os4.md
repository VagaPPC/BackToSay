---
paths:
  - "src/**/os4/**"
---
AmigaOS 4.1 shell (native PPC).

- Every library and device keeps 68k entry points for legacy 68k programs
  running under emulation; follow the amiga-abi skill for every new or
  changed function.
- Interfaces are generated from the XML description with the SDK tools;
  do not hand-edit generated files.
- clib4 only where the C library is allowed (Say, prefs); never inside the
  device or the library.
