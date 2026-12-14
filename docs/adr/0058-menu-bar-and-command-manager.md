# ADR-0058: Menu bar and one command manager

- **Status:** Accepted
- **Date:** 2026-12-15
- **Issue:** #166

## Context

File actions were spread out: Ctrl+O, Ctrl+S and Ctrl+Shift+S were handled in `MainComponent::keyPressed`, and Audio settings and Export WAV were buttons in the transport bar. The shortcuts only reached `MainComponent` through the focus, so they did nothing while an instrument editor window or the tempo field had the focus. #166 asks for a File menu and shortcuts that work in every window. #167, #168, #169, #170 and #174 add their own menu items and shortcuts on top of it.

## Decision

- **One `juce::ApplicationCommandManager`, owned by `MainComponent`.** `MainComponent` is the first and only command target. Every command has an id in `CommandId` (`AppCommands.h`, from the issue's contract). `getCommandInfo` gives the name, category and default key; `perform` runs it. The later issues add their ids to these two functions.
- **Key mappings instead of `keyPressed`.** The manager's `KeyPressMappingSet` is a key listener on `MainComponent`, on the main window and on every instrument editor window. JUCE passes a key the focused component does not use up through its parents, so a shortcut reaches one of these listeners from anywhere, including the tempo field while typing.
- **`MainComponent` is the `MenuBarModel`.** File, Edit, View and Help; File holds the seven file commands as command items, so the menu shows their shortcuts and the manager runs them. Edit, View and Help stay empty until their issues.
- **Injected handlers.** New takes its project from `setNewProjectFactory`; Export WAV, Audio settings and Quit call handlers set with `setExportHandler`, `setAudioSettingsHandler` and `setQuitHandler`. `Main.cpp` sets them to `createDefaultProject` over the shipped kit, the existing dialogs and `systemRequestedQuit`. Without them the commands do nothing, which keeps the tests free of real dialogs.
- **The menu bar is drawn by JUCE inside the window** on every platform (`DocumentWindow::setMenuBar`), so it looks the same on Windows, Linux and macOS.

## Alternatives Considered

- **Keep `keyPressed` and forward keys from each window to it:** no new class, but every new window and text field would need forwarding code, and the menu would still need commands of its own.
- **A command manager in `Main.cpp`:** closer to the application object, but the commands act on `MainComponent`'s document and editors, and the GUI tests create only `MainComponent`.
- **The native macOS menu bar** (`MenuBarModel::setMacMainMenu`): more native on macOS, but a second code path to test, and the app is mainly used on Windows.

## Consequences

- Shortcuts work in the instrument editor and while typing the tempo; the gap in `docs/status.md` is closed.
- The transport bar is shorter: Audio settings and Export WAV moved to the File menu.
- New issues register commands by adding a `CommandId` case to `getCommandInfo` and `perform` and a menu item.
- A new top-level window needs `addKeyListener(commandManager().getKeyMappings())` for the shortcuts to work in it.
