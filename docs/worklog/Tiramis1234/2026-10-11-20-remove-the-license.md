# chore: remove the license

- **Date:** 2026-10-11
- **Author:** @Tiramis1234
- **Issue:** #20
- **PR:** #21

## What was done

- Removed the MIT `LICENSE`: JUCE 8 is AGPLv3 or commercial, and Beatrix is an internal team project that is not distributed.
- Made the repository private and recorded the decision in ADR-0009.

## Interesting code

`docs/adr/0009-internal-unlicensed-private-project.md` — the decision and what would reopen it.

```md
- Beatrix is an internal project. Builds are not distributed outside the team.
- The repository has no license: `LICENSE` is removed.
- The repository is private and named `Beatrix`. The owner has GitHub Pro, so branch protection and rulesets stay enforced ([ADR-0006](0006-server-side-enforcement.md)).
```
