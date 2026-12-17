---
name: oracle-test
description: Run the compatibility tests against the original Commodore narrator and translator in the emulator. Local only; the original files never enter the repository.
context: fork
agent: test-runner
---

- The original narrator.device and translator.library come from the owner's
  Workbench disks, in a local path outside the repository (see
  CLAUDE.local.md). If they are missing, stop and say so.
- Run the oracle suite; for each contract rule report: original behaviour,
  our behaviour, match or not.
- Never copy the original files, or output that contains their code, into
  the repository.
