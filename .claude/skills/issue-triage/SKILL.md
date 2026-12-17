---
name: issue-triage
description: Triage new BackToSay GitHub issues - check required fields and INFO output, propose labels and duplicates. Use when there are new or untriaged issues.
context: fork
agent: github-ops
---

- List untriaged issues.
- For each: template used, missing fields (system, hardware or emulator, AHI
  driver, BackToSay version from INFO, language, text, phonemes, audio for
  pronunciation; steps and crash log for crashes), proposed labels, possible
  duplicate or known upstream espeak-ng issue (see `docs/third-party.md`).
- Propose comments; post nothing until the user confirms.
