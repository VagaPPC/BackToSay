---
paths:
  - "src/**/os4/**"
---
AmigaOS 4.1 shell (native PPC).

- Every library and device keeps 68k entry points for legacy 68k programs
  running under emulation; follow the amiga-abi skill for every new or
  changed function.
- Interfaces, gates and 68k stubs are made from the .sfd by sfdc (68k
  toolchain) at build time, in build/gen; do not hand-edit generated files.
  A device has no main interface for sfdc's 68k stubs: narrator.device
  writes its two 68k doors by hand and finds its manager in IDevice
  (ILibrary is NULL for a device).
- clib4 only where the C library is allowed; never inside the device or
  the library. Today only the preferences use it (Say needs none): they
  need LIBS:clib4.library 2.5, which the installer puts there.
