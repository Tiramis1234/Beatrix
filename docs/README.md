# Documentation

Everything about Beatrix beyond the [README](../README.md). Working rules live in [AGENTS.md](../AGENTS.md).

## Project

| Document                                  | Contents                                                   |
| ----------------------------------------- | ---------------------------------------------------------- |
| [architecture.md](architecture.md)        | MVP scope, stack, modules, real-time rules, features, CI   |
| [status.md](status.md)                    | What is implemented and what is planned, with issues       |
| [ui/](ui/README.md)                       | UI mockup: colours, fonts, screens                         |
| [adr/](adr/README.md)                     | Architecture decision records                              |
| [worklog/](worklog/README.md)             | Work log: what each person did, per task                   |
| [CONTRIBUTORS.md](CONTRIBUTORS.md)        | People and roles                                           |

## Modules

| Document                          | Module                                              |
| --------------------------------- | --------------------------------------------------- |
| [modules/model.md](modules/model.md)   | `model`: project state                         |
| [modules/engine.md](modules/engine.md) | `engine`: step clock, instrument interface, render |
| [modules/app.md](modules/app.md)       | `app`: `beatrix_gui` library and the executable |

## Guides

| Guide                                                          | For                                          |
| -------------------------------------------------------------- | -------------------------------------------- |
| [guides/getting-started.md](guides/getting-started.md)         | Setup, build and run                         |
| [guides/testing.md](guides/testing.md)                         | Tests, coverage, mutation, format and lint   |
| [guides/contributing-with-agents.md](guides/contributing-with-agents.md) | Issue to pull request with AI agents |

## For contributors and agents

| Document                                  | Contents                                                   |
| ----------------------------------------- | ---------------------------------------------------------- |
| [agents/](agents/README.md)               | Agent roles: PM, Programmer, Quality gate, Technical writer |
| [templates/](templates/)                  | Templates for module docs, guides and the status page      |
