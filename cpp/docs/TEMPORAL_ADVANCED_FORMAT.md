# PROTAGONIST — Advanced Temporal Infrastructure

**Status:** Implemented in the C++17 research core; validated by dedicated temporal tests and shared RCS-01 vectors.
**Scope:** RCS-01 only. These facilities do not redefine the map or claim physical time reversal.

## 1. Parameter timeline persistence

serialize_parameter_timeline and deserialize_parameter_timeline implement the text format PROTAGONIST_PARAMETER_TIMELINE version 1.

Layout:
1. Magic string.
2. Schema version (1).
3. Signed time-origin metadata.
4. Number of boundary entries.
5. One sparse entry per line: boundary K L alpha beta.

Entries are emitted in ascending boundary order. Doubles use max_digits10 so a read/write round trip preserves their binary double value. Sparse gaps are retained; they are never filled by guessing. The loader rejects unknown versions, invalid magic, excessive entry counts, truncated records, duplicate boundaries, non-finite parameters and trailing tokens. The format is deterministic text, not a cryptographic integrity format and not an atomic filesystem writer.

The time_origin is metadata for the caller's chosen coordinate convention. Boundary indices remain signed absolute indices in this version.

## 2. Deterministic parameter scheduler

DeterministicScheduler(seed).at(boundary) is a pure function of its seed and signed boundary index. It has no mutable cursor, call-order dependency, random-device access or hidden state. Calling boundaries in any order produces the same snapshots for the same build/runtime.

The current reference scheduler uses a fixed 64-bit integer mixing stage followed by bounded trigonometric parameter curves. It is an example schedule, not part of RCS-01 itself. The schedule output is a complete Params snapshot. The scheduler does not clamp the mathematical state.

Floating-point transcendental functions can differ by a few ULPs across C++ standard libraries and hardware. Therefore the scheduler promises repeatability for the same implementation/runtime; exact cross-platform parameter interchange should persist the generated snapshots in ParameterTimeline instead of regenerating them.

## 3. Durable temporal branch graph

TemporalBranchGraph stores named branches. Each branch records:
- unique branch ID;
- parent branch ID (empty only for a root);
- anchor state and signed anchor time;
- its own complete boundary-indexed parameter timeline.

Forking copies the parent's parameter schedule by value. Editing a child schedule does not mutate its parent or siblings. A branch is a reproducible experiment, not a claim that two branches share mutable state.

serialize() and deserialize() implement PROTAGONIST_TEMPORAL_BRANCH_GRAPH version 1. Serialization is parent-first and stores every branch's anchor and parameter snapshots. The loader rejects invalid schema, unresolved parents, duplicate IDs/boundaries, non-finite data, truncated input and trailing tokens. Branch IDs are quoted strings.

The graph is an in-memory API with explicit text import/export; it does not yet provide concurrent editing, merge semantics, content-addressed storage, file locking, encryption or crash-safe replacement.

## 4. Arbitrary-time navigation and interval recomputation

state_at(branch_id, target_time) reconstructs a state from that branch's anchor. It walks forward using the parameter snapshot at boundary t or backward using the snapshot at boundary t-1. Missing snapshots fail explicitly. The implementation does not substitute a neighboring snapshot.

recompute_interval(branch_id, from_time, to_time) first computes the state at from_time from the anchor, then returns every state from from_time through to_time inclusive. The direction may be forward or backward. The current safety limit is one million total transitions from the branch anchor through the requested interval. Recalculation is deterministic for a fixed anchor, schedule, implementation and floating-point environment; it is not bitwise equivalent to loading previously stored intermediate states.

Changing a past boundary parameter changes the recomputed trajectory from that boundary onward. The graph keeps the previous branch intact when a separate child branch is used. A child fork validates that its anchor matches the parent trajectory at the selected time. Editing a boundary earlier than the branch anchor is rejected; create a new branch from an earlier known state instead. Failed recomputation does not commit a partial schedule edit. Do not edit a historical parameter and continue to treat old downstream states as valid.

## 5. Shared cross-language conformance vectors

visual-lab/rcs01_conformance_v1.tsv is the versioned source of truth for the initial shared vectors. Each row contains:
- initial state (x,y,z,w);
- parameters (K,L,alpha,beta);
- expected forward state;
- expected inverse of that forward state.

The same file is consumed by:
- cpp/tests/test_shared_conformance.cpp;
- reference/test_shared_conformance.py;
- visual-lab/conformance.html.

The accepted maximum absolute coordinate error is 2e-14 for these fixed vectors. This is a conformance tolerance for the listed cases, not a universal error bound for arbitrary long trajectories or all floating-point environments. New vector files require a new version rather than silently changing v1.

## 6. Build and validation

From the repository root:

    python -m unittest -v
    python reference/test_shared_conformance.py
    cmake -S cpp -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --parallel
    ctest --test-dir build --output-on-failure

GitHub Actions runs the Python reference suite, the shared-vector Python runner, and all C++ tests on pushes and pull requests.

## 7. Guarantees and non-guarantees

Established by implementation and tests:
- parameter timeline text round-trip and malformed-input rejection;
- pure seed/boundary scheduler behavior within one implementation/runtime;
- branch independence and branch graph serialization round-trip;
- arbitrary-time forward/backward recomputation over populated boundaries;
- Python, C++ and browser implementations checked against the same fixed RCS-01 vectors.

Not established:
- physical time travel or causal reversal;
- symplecticity, chaos, ergodicity or boundedness;
- universal numerical stability;
- bitwise equality across different math libraries;
- atomic, authenticated or encrypted persistence;
- audio/plugin/Reaktor product readiness.
