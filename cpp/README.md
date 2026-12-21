# PROTAGONIST — C++17 RCS-01 Core (Phase 1–3)

This directory contains a dependency-free C++17 implementation of the original PROTAGONIST RCS-01 reversible map and an in-memory transition history engine.

**Design invariant:** `Reversibility First. Complexity Follows.`

## Scope

- RCS-01 mathematical core only; coordinate order is `(x, y, z, w)`.
- `forward()` runs A → B → C → D.
- `inverse()` runs D⁻¹ → C⁻¹ → B⁻¹ → A⁻¹.
- State and parameters use `double` and are checked for finite values.
- No state clamping, normalization, audio processing, GUI, JUCE, DAW, or Reaktor dependency.
- `History` stores a full parameter snapshot plus before/after states for every transition.
- History supports apply, undo, redo, fork-at-current-cursor, reset, and truncation of the abandoned future when applying after undo.
- Forks are independent in-memory copies. A fork copies the prefix through its current cursor and does not consume or mutate the parent's redo future.
- The independent history tests cover seeded randomized sequences, 400-step undo/redo, and mid-cursor fork behavior.

## Build and test

Requirements: CMake 3.16+, a C++17 compiler.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Or run the test executables directly:

```sh
./build/test_rcs01
./build/test_history
```

See `docs/SOURCE_AUDIT_2026-12-21.md` for the baseline source audit and `TEST_REPORT.txt` for the test record.
