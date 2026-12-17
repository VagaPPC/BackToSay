---
name: compat-rule
description: Add or update a rule in docs/compat-contract.md with its code, source and test. Use when a behaviour of narrator, translator, SPEAK: or Say must be fixed in writing.
---

1. Pick the section (1-10) and the next free code: NAR-xxx (narrator),
   TRN-xxx (translator), SPK-xxx (SPEAK:), SAY-xxx (Say), U1-xxx (unit 1).
2. Write the rule: one behaviour, testable, in our own words.
3. Source, in order of strength: official header or documentation; observed
   behaviour of the original (oracle test, local only); a real program.
   If documentation and real behaviour disagree, the real behaviour wins and
   the rule says so.
4. Link the test that checks it (`tests/compat/...`); create the test if
   missing. Oracle-only tests are marked "local".
5. Never paste Commodore or Devitt text; describe facts.
