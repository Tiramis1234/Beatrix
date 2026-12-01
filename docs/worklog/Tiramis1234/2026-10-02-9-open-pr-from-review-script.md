# chore: open a pr automatically when a card moves to in review

- **Date:** 2026-10-02
- **Author:** @Tiramis1234
- **Issue:** #9
- **PR:** #10

## What was done

- Added `scripts/review.sh`: from an issue branch it checks the conventions, pushes, opens a PR from the template with `Closes #<n>` (or reuses an open one) and moves the card to **In Review**. `--dry-run` previews it.
- Recorded in ADR-0007 why a local script and not a workflow: GitHub sends no project events for a board owned by a user.

## Interesting code

`scripts/review.sh` — the PR description is the template with the issue number filled in, checked before anything is pushed.

```bash
body=$(sed -e 's/\r$//' -e "s/^Closes #\$/Closes #$issue/" "$root/.github/pull_request_template.md")
bash "$conventions" --branch "$branch" --body "$body" || die "PR description would fail the conventions check"

existing=$(gh pr list --head "$branch" --state open --json url --jq '.[0].url // empty')
```

## Notes

Dragging a card to **In Review** on the board does not open a PR; the script is the supported path.
