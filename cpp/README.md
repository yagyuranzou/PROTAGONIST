# PROTAGONIST — C++17 RCS-01 Core (Phase 1–3)

This directory adds the first dependency-free C++17 implementation of the original PROTAGONIST RCS-01 reversible map.

**Design invariant:** `Reversibility First. Complexity Follows.`

## Scope

- RCS-01 mathematical core only; coordinate order is `(x, y, z, w)`.
- `forward()` runs A → B → C → D.
- `inverse()` runs D⁻¹ → C⁻¹ → B⁻¹ → A⁻¹.
- State and parameters use `double` and are checked for finite values.
- No state clamping, normalization, audio processing, GUI, JUCE, DAW, or Reaktor dependency.
- Changing-parameter history is represented in tests by retaining a full `Params` snapshot per step and applying snapshots in reverse order.

## Build and test

Requirements: CMake 3.16+, a C++17 compiler.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Or run the test executable directly:

```sh
./build/test_rcs01
```

See `docs/SOURCE_AUDIT_2026-12-21.md` for the baseline source audit and `TEST_REPORT.txt` for the test record.
