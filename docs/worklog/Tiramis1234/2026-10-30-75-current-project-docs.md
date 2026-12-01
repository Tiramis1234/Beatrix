# docs: document the current state of the project

- **Date:** 2026-10-30
- **Author:** @Tiramis1234
- **Issue:** #75
- **PR:** #77

## What was done

- Wrote the documentation index `docs/README.md`, one document per module (`model`, `engine`, `app`), and guides for getting started, testing and working with agents.
- Added `docs/status.md`: what is done and what is planned, with issue numbers.

## Interesting code

`docs/status.md` — every feature row links its issue, so the status page doubles as a map of the backlog.

```md
| Area        | Feature                                         | Status   | Issue / PR      | Notes                                                       |
| ----------- | ----------------------------------------------- | -------- | --------------- | ----------------------------------------------------------- |
| Model       | Tempo and 16-step patterns, up to 8 channels    | Done     | #53             | `Project`, `Channel`, `Pattern`, see [model](modules/model.md) |
| Model       | Save and open `.btx` projects                   | Planned  | #45, #46        |                                                             |
| GUI         | Main window layout, minimum size                | Done     | #28, #70        | Areas are empty placeholders, see [app](modules/app.md)     |
```
