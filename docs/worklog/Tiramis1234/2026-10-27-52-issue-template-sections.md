# chore(github): add contract and dependency sections to issue templates

- **Date:** 2026-10-27
- **Author:** @Tiramis1234
- **Issue:** #52
- **PR:** #62

## What was done

- Added Depends on, Blocks, Contract, Files and Test plan sections to the feature and task templates; bugs get Depends on, Files and a required regression test name.
- AGENTS.md explains the sections and that a contract change is agreed with the assignees of the blocked issues, so people and agents can work in parallel.

## Interesting code

`.github/ISSUE_TEMPLATE/feature.yml` — the Contract section, with a placeholder that shows the expected shape.

```yaml
  - type: textarea
    id: contract
    attributes:
      label: Contract
      description: Exact classes, functions and types this issue creates or relies on. Changes are agreed in a comment on this issue with the assignees of the issues under Blocks.
      placeholder: |
        ```cpp
        // beatrix/engine/Example.h
        namespace beatrix
        {
        class Example
        {
        public:
            void prepare(double sampleRate);
        };
        } // namespace beatrix
        ```
```
