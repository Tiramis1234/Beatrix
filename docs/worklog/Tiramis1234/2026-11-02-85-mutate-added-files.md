# chore(ci): mutate files added by a pull request

- **Date:** 2026-11-02
- **Author:** @Tiramis1234
- **Issue:** #85
- **PR:** #88

## What was done

- Found that Mull skips files missing from `gitDiffRef`, so a PR that only adds new source files passed with "No mutants found".
- The job now diffs against a temporary commit: the base branch plus an empty copy of every added file, so all their lines count as changed. Decision in ADR-0018.

## Interesting code

`.github/workflows/ci.yml` — building that commit in a separate index, without touching the checkout.

```bash
export GIT_INDEX_FILE="$RUNNER_TEMP/mull-base-index"
git read-tree "origin/$BASE_REF"
empty=$(git hash-object -w /dev/null)
git diff --name-only --no-renames --diff-filter=A -z "origin/$BASE_REF" HEAD |
  while IFS= read -r -d '' file; do
    git update-index --add --cacheinfo "100644,$empty,$file"
  done
tree=$(git write-tree)
unset GIT_INDEX_FILE
base=$(git -c user.name=ci -c user.email=ci@localhost commit-tree "$tree" -p "origin/$BASE_REF" -m "mull base")
```

## Notes

The workaround can go once Mull includes files missing from the ref; check when raising the Mull version.
