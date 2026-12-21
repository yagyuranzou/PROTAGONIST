# PROTAGONIST — C++17 RCS-01 Core (Phase 1–3)

This directory contains a dependency-free C++17 implementation of the original PROTAGONIST RCS-01 reversible map and a transition history engine with validated checkpoint persistence, plus a bidirectional temporal engine, versioned parameter-timeline persistence, deterministic parameter scheduling, persistent temporal branches, arbitrary-time navigation and shared conformance tests.

**Design invariant:** `Reversibility First. Complexity Follows.`

## Scope

- RCS-01 mathematical core only; coordinate order is `(x, y, z, w)`.
- `forward()` runs A → B → C → D.
- `inverse()` runs D⁻¹ → C⁻¹ → B⁻¹ → A⁻¹.
- State and parameters use `double` and are checked for finite values.
- No state clamping, normalization, audio processing, GUI, JUCE, DAW, or Reaktor dependency.
- `History` stores a full parameter snapshot plus before/after states for every transition.
- History supports apply, cursor-based undo/redo using recorded state snapshots, deterministic replay through any cursor, fork-at-current-cursor, reset, and truncation of the abandoned future when applying after undo.
- Mathematical inverse calculations remain separate from history cursor navigation and are tested in the core test suite.
- TemporalState provides bidirectional temporal traversal from the current state; this is mathematical computation, not History Undo.
- ParameterTimeline stores finite parameter snapshots by the integer boundary between t and t+1.
- TemporalEngine automatically reads boundary t when moving t→t+1 and boundary t-1 when moving t→t-1. Missing snapshots fail without changing state or time.
- TemporalBranchGraph persists named branches, parent IDs, anchor states/times and independent boundary-indexed parameter schedules (format v1).
- Versioned checkpoint import/export preserves the full timeline, cursor, redo future, and parameter snapshots; import validates the complete transition chain before returning a restored history.
- Forks are independent copies. A fork copies the prefix through its current cursor and does not consume or mutate the parent's redo future.
- The independent history tests cover seeded randomized sequences, 400-step undo/redo, and mid-cursor fork behavior.
- Temporal tests cover direction changes, changing parameter snapshots, boundary lookup, missing-boundary failure, deterministic scheduling, timeline/branch persistence, branch independence and interval recomputation.
- Shared RCS-01 conformance vectors are consumed by C++, Python and the browser runner.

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
./build/test_checkpoint
./build/test_temporal
./build/test_temporal_engine
./build/test_temporal_advanced
./build/test_shared_conformance
```

See `docs/CHECKPOINT_FORMAT.md`, `docs/TEMPORAL_ADVANCED_FORMAT.md` and `../docs/TEMPORAL_DIRECTION_MODEL.md` for the persistence and temporal contracts. See `docs/SOURCE_AUDIT_2026-12-21.md` for the baseline source audit and `TEST_REPORT.txt` for the test record.

GitHub Actions publishes the Visual Lab from `visual-lab/` after the Pages site is enabled; C++ core, history, checkpoint, temporal-engine, advanced temporal and shared-vector tests run in GitHub Actions alongside Python reference tests.
