# RCS-03 — Immutable Event Store and Replay

## Data model

Each CoreEvent has a unique event ID, parent event ID, root ID, module ID/version, complete parameter snapshot, RED/BLUE direction, transition boundary, before/after time, input/output state, and numeric profile. Events are append-only; historical correction is represented by a new branch or event, never by mutating an existing event.

## Branching and replay

An EventStore owns root states, branch heads, and an immutable event graph. Forking is allowed only at the root or an ancestor event on the selected parent branch. Branches share ancestry by event ID and can then append independent futures. A branch cursor can check out an ancestor or a descendant on its current lineage without deleting the event records; appending after checkout creates a new child event while the old future remains in the event graph. Replay starts from the root and verifies the time boundary, input state, module execution, and recorded output at every event.

RED applies the forward map at the current boundary and advances time by one. BLUE applies the inverse map at the preceding boundary and moves time back by one. This is a recorded temporal computation, not History Undo/Redo.

## Persistence

EventStore format v1 stores roots, branch heads, and event records with max_digits10 double serialization. Import rejects malformed counts, missing parents, cross-root ancestry, invalid direction, non-finite values, duplicate IDs, inconsistent event chains, unknown module IDs, and trailing data.

## Limits

Current event execution recognizes RCS-01 and RCS-02. The numeric profile is recorded as metadata; it does not yet select a runtime arithmetic backend. The store is an in-memory append-only graph with deterministic text serialization, not an authenticated database or crash-safe filesystem writer. Large-scale storage indexing and schema migration remain separate concerns.

See cpp/include/protagonist/event_store.hpp and cpp/tests/test_event_store.cpp.
