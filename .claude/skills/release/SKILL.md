---
name: release
description: Make a BackToSay beta build for testers or a public release - version strings, checks, review, changelog, archive, tag and GitHub release. Started only by the user.
disable-model-invocation: true
argument-hint: beta | public
---

Mode: $ARGUMENTS (beta or public).

1. Clean tree on main, otherwise stop and ask.
2. Version: beta keeps `45.<release>` and increments the build number;
   public increments `<release>`. Update every component's version string;
   all components share the same version.
3. In parallel:
   - test-runner: `make check` and `make bench`;
   - compat-reviewer: the diff since the last tag.
   Stop if anything fails, any blocking review item exists, or the bench is
   over budget (+5% time, +10% size). Show the report.
4. github-ops: changelog entry and release notes (requirements, known
   limits, where the sources are).
5. `make dist`: one archive `BackToSay_45.<release>.lha` with drawer
   `BackToSay/` and the `Install-BackToSay` script and icon, three systems,
   all language packs, docs, licenses.
6. Show the user: version, archive size, notes. Wait for confirmation.
7. Only after confirmation: tag (`v45.<release>-build<N>` for beta,
   `v45.<release>` for public), push to Gitea (GitHub follows through the
   mirror), create the GitHub release with the archive.
