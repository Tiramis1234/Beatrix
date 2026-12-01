# chore: add priority, size and estimate to tasks

- **Date:** 2026-10-11
- **Author:** @Tiramis1234
- **Issue:** #15
- **PR:** #16

## What was done

- Every issue template now requires Priority (Must/Should/Could), Size (Planning Poker) and Estimate with a rationale.
- AGENTS.md describes the fields, Velocity, and how to pick up work: finish your own issues, then self-assign the highest-priority free one.
- Added the board field and option ids so agents can set them with `gh`; decision in ADR-0008.

## Interesting code

`.github/ISSUE_TEMPLATE/feature.yml` — Size is a required dropdown, so every issue counts toward Velocity.

```yaml
  - type: dropdown
    id: size
    attributes:
      label: Size
      description: Planning Poker difficulty, used for Velocity.
      options:
        - "1"
        - "2"
        - "3"
        - "5"
        - "8"
        - "13"
        - "20"
        - "40"
        - "100"
    validations:
      required: true
```
