---
name: bench
description: Run the BackToSay benchmark texts on the Amiberry configurations (and on real hardware when available) and compare with previous results. Use before betas and releases, and after changes to hot paths.
context: fork
agent: test-runner
---

- Configurations: Amiberry 68020, 68030, 68040, 68060 without JIT (OS 3.1),
  plus any real machine available (Vampire, X5000, Mac mini, 060, PiStorm).
- Texts: for each language, short phrase, medium sentence, paragraph; each
  voice effect on the medium sentence.
- Measure: real-time factor, latency to first audio, peak RAM, language load
  time, binary size.
- Compare with `bench/results/` and flag: over +5% time or +10% size;
  configurations below the thresholds (RTF ≤ 0.5 on the medium sentence,
  latency ≤ 0.5 s on the short phrase); effects that must show a warning or
  be disabled on a configuration.
- Save the new results with date and build number.
