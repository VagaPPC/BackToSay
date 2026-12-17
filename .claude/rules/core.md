---
paths:
  - "src/core/**"
  - "src/narrator/common/**"
  - "src/libc/**"
---
Hot paths: audio synthesis, phoneme conversion, the narrator worker.

- No memory allocation inside audio loops; allocate per request or per
  language load, from the exec memory pool.
- 68020/030 have tiny caches: keep inner loops small and data contiguous;
  compare -O2 and -Os with a measurement before choosing.
- Integers where the FPU is not guaranteed. Never call sin/cos/exp/log/pow
  from 68k audio code: 68040/060 emulate them in software. Use tables or
  integer approximations built at start-up.
- Read binary data only through the endian-safe helpers.
- Code here must build and pass its tests on Linux (`make test-host`), with
  sanitizers on. Input text is untrusted: bound every buffer.
- Any optimisation states the bench result that justifies it in the commit
  message.
