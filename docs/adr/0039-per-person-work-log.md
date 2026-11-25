# ADR-0039: Per-person work log

- **Status:** Accepted
- **Date:** 2026-11-25
- **Issue:** #131

## Context

Sprint reviews need to show who did what, when, and how. Issues and pull requests hold this, but scattered and without a short summary or a highlighted piece of code. Collecting it at the end of a sprint is slow and incomplete.

## Decision

We will keep a work log in `docs/worklog/`, built like the ADRs: one Markdown file per finished issue, copied from `docs/worklog/template.md`, and an index in `docs/worklog/README.md`.

- Entries live in one folder per person, `docs/worklog/<github-login>/YYYY-MM-DD-<issue>-short-title.md`, and the index has one table per person with the date, issue, task name and a link to the entry.
- Each entry records the date, author, issue, PR, what was done and one interesting code fragment.
- The entry is added in the same pull request as the work it describes, and is part of the Definition of Done in AGENTS.md.

## Alternatives Considered

- **Flat, numbered entries like ADRs** — contributors working in parallel would collide on the next number.
- **One folder per sprint** — sprint boundaries are not visible in branches, and finding one person's work needs every folder.
- **Only GitHub issues and PRs** — no short summary or code highlight, and nothing to read offline or put on a slide.

## Consequences

- Each pull request carries one more small file and one index row; per-person tables make index conflicts rare.
- Sprint reviews can be prepared from each person's table.
- Work merged before this ADR has no entries; each contributor backfills theirs in a separate issue.
