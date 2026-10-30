<!-- Copy to docs/modules/<module>.md. Links are written for that location. -->

# Module: `<module>`

- **CMake target:** `<target>` (`src/<module>/CMakeLists.txt`)
- **Namespace / include path:** `beatrix::...`, `beatrix/<module>/...`

## Purpose

What this module is responsible for and what it deliberately leaves to other modules. Two or three sentences.

## Public API

| Type / function   | Header                                         | Does                    |
| ----------------- | ---------------------------------------------- | ----------------------- |
| `beatrix::Example` | `src/<module>/include/beatrix/<module>/Example.h` | One line on behaviour |

Notes on invariants, value ranges and error handling that a caller must know.

## Dependencies

| Depends on      | Why                    |
| --------------- | ---------------------- |
| `<target>`      | What it is used for    |

Used by: modules that link against this one.

## Threading and real-time rules

Which functions may run on the audio thread, which only on the message thread, and how data crosses between them. Write "Not used on the audio thread." if that is the case.

## Tests

| Test file                       | Covers                  |
| ------------------------------- | ----------------------- |
| `tests/unit/ExampleTests.cpp`   | What behaviour it pins  |

## Status and open issues

What is implemented today, and the open issues that will change this module (#N – title).
