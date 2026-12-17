---
name: espeak-update
description: Update our espeak-ng fork from upstream - review issues, CVEs and Debian patches, merge, rebuild data, run the regression. Started only by the user.
disable-model-invocation: true
---

1. explorer: summarise upstream changes since our last merge, open issues
   and CVEs touching our languages, big-endian systems, crashes or memory
   safety, and the patches Debian carries for espeak-ng. Short report.
2. Update `docs/third-party.md` with what affects us.
3. Merge upstream into the fork's backtosay branch (in the fork repository,
   never under `third_party/` here). Pick up Debian's big-endian and
   security patches if upstream lacks them.
4. Update the submodule pointer; rebuild data and language packs.
5. test-runner: `make check` and the phoneme regression on the test texts.
   If any phoneme output changes, stop, show the differences per language
   and ask the user whether to accept them.
6. Language packs declare the new engine version.
