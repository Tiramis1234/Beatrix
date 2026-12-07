# ADR-0046: Remembering the window size and position

- **Status:** Accepted
- **Date:** 2026-12-07
- **Issue:** #118

## Context

The main window always opened centred at the minimum size (1024 × 640), so a user who had enlarged or moved it had to do it again at every start. The audio device setup already lives in the user settings file ([ADR-0033](0033-audio-settings-in-user-settings.md)); the window state is the same kind of data: it belongs to the machine and its screens, not to the project, so it must never go into a `.btx` file ([ADR-0045](0045-btx-project-format.md)).

## Decision

- `beatrix/gui/WindowState.h` holds three free functions. `loadWindowState(PropertiesFile&)` returns the stored state or an empty string; `saveWindowState(PropertiesFile&, state)` stores it under the key `windowState` and writes the file at once with `saveIfNeeded()`, so a crash after closing loses nothing. They take the `PropertiesFile` as an argument, so the tests use a file in a temporary directory.
- The state is the string of `juce::ResizableWindow::getWindowStateAsString()` (position, size and a full-screen flag). JUCE already moves a window that would be off screen after a display change back onto a display, so the code does not repeat that.
- `restoreWindowState(window, state, minWidth, minHeight)` is an addition to the contract of the issue. It calls `restoreWindowStateFromString` and, when that succeeds, enlarges the window to at least the minimum size, because a stored state can be smaller than the layout allows. It returns `false` and leaves the window alone for an empty or invalid state, and `MainWindow` then centres the window at the default size as before. The addition was announced in a comment on the issue; the issue blocks no other issue.
- `MainWindow` restores the state in its constructor and saves it in its destructor. The destructor runs on every way out of the application (the close button and quitting through the system), because both end in `Application::shutdown`.

## Alternatives Considered

- **Save on every move and resize** — survives a crash, but writes the file many times a second while the user drags the window.
- **Store the bounds as four integers** — easier to read in the settings file, but loses the full-screen flag that JUCE's string already carries.
- **Enforce the minimum only through the constrainer** — it limits later resizing, but a restored state is applied without going through it for the size check, so the minimum would not be tested.

## Consequences

- A killed process (not a normal quit) keeps the state of the previous run.
- A state stored on a second monitor that is no longer connected is moved onto a display by JUCE.
- A user can reset the window by deleting `windowState` from `Beatrix.settings`.
