# Regression tests

One Catch2 test per fixed bug, reproducing it so it can never return (see [AGENTS.md](../../AGENTS.md#test-driven-development)). Add each new file to `beatrix_tests` in [tests/CMakeLists.txt](../CMakeLists.txt), or to `beatrix_gui_tests` when the bug is in the GUI (it needs the JUCE GUI runner).
