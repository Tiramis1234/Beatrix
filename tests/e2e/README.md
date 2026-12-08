# End-to-end tests

Headless tests of a whole flow, run by `beatrix_e2e_tests` (CTest label `e2e`).

- `PlaybackRenderTests.cpp` renders a known pattern of two in-memory samples and checks where each starts.
- `GoldenRenderTests.cpp` loads `projects/golden.btx`, renders it like Export WAV and compares it with `golden/golden.wav` within the tolerance in `GoldenRender.h` ([ADR-0053](../../docs/adr/0053-golden-wav-render-test.md)).

The tests never write golden files. After a change that is meant to alter the sound, regenerate them and commit the result with the reason:

```bash
scripts/render-golden.sh
```

Add each new test file to `beatrix_e2e_tests` in [tests/CMakeLists.txt](../CMakeLists.txt).
