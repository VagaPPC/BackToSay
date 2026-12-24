---
paths:
  - "src/**/os3/**"
---
AmigaOS 3.x shell (68020+, target 3.1, also 3.2, 3.9 and ApolloOS).

- No startup code and no libnix in device or library code; our small libc on
  an exec pool.
- Use only OS 3.1 API unless the code checks the version first.
- Audio through AHI, or through audio.device when the preferences choose it
  (src/backtosay/os3/paula.c, NAR-090). Buffers in Fast RAM; only the two
  buffers of paula.c are in Chip RAM, and only while it speaks.
- Function tables and LVO offsets follow the .sfd file; never reorder or
  remove an entry. See the amiga-abi skill.
