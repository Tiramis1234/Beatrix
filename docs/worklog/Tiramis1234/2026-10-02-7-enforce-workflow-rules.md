# chore: enforce workflow rules server-side

- **Date:** 2026-10-02
- **Author:** @Tiramis1234
- **Issue:** #7
- **PR:** #8

## What was done

- Set up the `main` ruleset on GitHub: pull requests only, the `conventions` check required, branch up to date, code-owner review for protected files, no squash merges.
- `scripts/check-conventions.sh` now fails a PR whose description does not close the issue named in its branch, and recognises more AI tools in attribution lines.
- Claude Code settings deny `--no-verify` and ask before force pushes, `git reset --hard` and `rm -rf`.
- Recorded the decision in ADR-0006.

## Interesting code

`scripts/check-conventions.sh` — the issue number comes from the branch name, so a PR cannot forget to close its issue.

```bash
# The PR description must link the issue named in the branch (CI only; the hook has no body).
if [[ $has_body -eq 1 && "$branch" =~ ^[a-z]+/([0-9]+)- ]]; then
  issue=${BASH_REMATCH[1]}
  if ! grep -qiE "(close[sd]?|fix(e[sd])?|resolve[sd]?) #$issue\b" <<< "$body"; then
    fail "PR description must contain 'Closes #$issue' to link the branch's issue"
  fi
fi
```
