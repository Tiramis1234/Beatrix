# ADR-0009: Internal, unlicensed, private project

- **Status:** Accepted
- **Date:** 2026-10-11
- **Issue:** #20

## Context

The project is now **Beatrix**, an FL Studio–like step-sequencer DAW built with JUCE 8 (see [docs/architecture.md](../architecture.md)). JUCE 8 is available under AGPLv3 or a commercial license, neither of which combines cleanly with the MIT license the repository had. Beatrix is a team project for the course and is not meant to be distributed outside the team.

## Decision

- Beatrix is an internal project. Builds are not distributed outside the team.
- The repository has no license: `LICENSE` is removed.
- The repository is private and named `Beatrix`. The owner has GitHub Pro, so branch protection and rulesets stay enforced ([ADR-0006](0006-server-side-enforcement.md)).

## Alternatives Considered

- **Relicense to AGPLv3** — compliant with JUCE, but makes no sense for code that is never published.
- **Keep MIT and use the JUCE Starter license** — needs every developer to accept JUCE's commercial terms, for no benefit to an internal project.

## Consequences

- AGPLv3 obligations from JUCE do not apply as long as builds stay inside the team. Distributing a build outside the team (for example publishing it) needs a new ADR on licensing first.
- Earlier commits remain MIT-licensed in the history; they contain only documentation and scripts.
- GitHub Actions minutes are limited on a private repository; the CI plan in [docs/architecture.md](../architecture.md#ci) accounts for that.
