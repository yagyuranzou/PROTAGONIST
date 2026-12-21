# PROTAGONIST — C++17 Mathematical Research Core

This directory contains the dependency-free C++17 research implementation of RCS-01 and the independent canonical symplectic RCS-02 map, temporal/history infrastructure, RCS-03 immutable event store, RCS-04 generic reversible module composition, and RCS-05 state-to-control mapping, deterministic FM reference oscillator, and event-driven polyphonic audio research engine, plus the offline post-production timeline and Phase 06 serial/parallel/hybrid modulation-routing graph.

**Design invariant:** `Reversibility First. Complexity Follows.`

## Scope

- RCS-01 and RCS-02 are independent mathematical maps; both use storage order `(x, y, z, w)`. RCS-02 uses canonical order `(x, z, y, w)` for its symplectic structure.
- `forward()` runs A → B → C → D.
- `inverse()` runs D⁻¹ → C⁻¹ → B⁻¹ → A⁻¹.
- State and parameters use `double` and are checked for finite values.
- No state clamping or normalization. The RCS-05 reference oscillator is isolated in its own layer; no GUI, JUCE, DAW, or Reaktor dependency.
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
- Shared RCS-01 conformance vectors are consumed by C++, Python and the browser runner. RCS-02 has its own C++ implementation and the Phase 03 numerical validation runner covers both maps with deterministic round-trip, structure, sensitivity, long-trajectory and scale profiles. Broader multi-runtime and parameter-domain studies remain open.
- RCS-03 EventStore provides immutable event records, event ancestry, RED/BLUE execution, branch forks, replay verification, versioned text serialization and ordered RCS-01/RCS-02 composite-module dispatch.
- RCS-04 ModuleContract and ModuleChain provide dimension/coordinate/parameter schemas, forward/inverse composition and concrete RCS-01/RCS-02 adapters.
- RCS-05 provides invertible interior sigmoid/tanh mappings, deterministic FM, sample-indexed input event logs, ADSR, polyphonic voice allocation, PolyBLEP saw/square, and 4x oversampling with FIR decimation. Residual aliasing is possible; this is not a real-time product engine.
- Phase 05 provides an offline timeline data contract for assets, audio regions, automation, MIDI events and generated artifacts.
- Phase 06 provides an offline DAG routing graph: serial chains, parallel branch fan-out and hybrid graphs with explicit Add/Multiply/Average merges. It is not a live modulation bus; all renders produce new automation lanes.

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
./build/test_rcs02
./build/test_event_store
./build/test_module
./build/test_module_adapters
./build/test_sonification
./build/test_audio_engine
./build/test_history
./build/test_checkpoint
./build/test_temporal
./build/test_temporal_engine
./build/test_temporal_advanced
./build/test_shared_conformance
./build/test_numerical_validation
./build/test_post_production
./build/test_modulation_routing
```

See `docs/PHASE03_NUMERICAL_VALIDATION.md`, `docs/PHASE05_POST_PRODUCTION_ARCHITECTURE.md`, and `docs/PHASE06_OFFLINE_MODULATION_ROUTING.md` for the numerical, post-production and routing contracts. See `docs/CHECKPOINT_FORMAT.md`, `docs/TEMPORAL_ADVANCED_FORMAT.md`, `docs/RCS02_CANONICAL_PROOF.md`, `docs/RCS03_EVENT_STORE.md`, `docs/RCS04_MODULE_CONTRACT.md`, `docs/RCS05_SONIFICATION.md`, `docs/RCS05_AUDIO_ENGINE.md`, and `../docs/TEMPORAL_DIRECTION_MODEL.md` for the mathematical and persistence contracts. See `docs/SOURCE_AUDIT_2026-12-21.md` for the baseline source audit and `TEST_REPORT.txt` for the test record.

GitHub Actions publishes the Visual Lab from `visual-lab/` after the Pages site is enabled; C++ core, RCS-02, event store, module contract/adapters, sonification/audio engine, history/checkpoint, temporal and shared-vector tests run in GitHub Actions alongside Python reference tests.
