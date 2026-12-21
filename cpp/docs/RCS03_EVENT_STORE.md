# RCS-03 — Immutable Event Store and Replay

## Data model

Each CoreEvent has a unique event ID, parent event ID, root ID, module ID/version, complete parameter snapshot, RED/BLUE direction, transition boundary, before/after time, input/output state, and numeric profile. Events are append-only; historical correction is represented by a new branch or event, never by mutating an existing event.

## Branching and replay

An EventStore owns root states, branch heads, and an immutable event graph. Forking and checkout may select any retained event in the same root graph, including a previously abandoned future; cross-root selection is rejected. Branches share ancestry by event ID and can then append independent futures. A branch cursor can check out any retained event in its root graph without deleting other event records; appending after checkout creates a new child event while previous futures remain addressable for later forks. Replay starts from the root and verifies the time boundary, input state, module execution, and recorded output at every event.

RED applies the forward map at the current boundary and advances time by one. BLUE applies the inverse map at the preceding boundary and moves time back by one. This is a recorded temporal computation, not History Undo/Redo.

## Persistence

EventStore format v2 stores roots, branch heads, event records and, for MODULE-CHAIN events, the ordered list of module IDs/versions and each step's complete parameter snapshot. It uses max_digits10 double serialization. The importer remains backward-compatible with the earlier v1 single-module format. Import rejects malformed counts, missing parents, cross-root ancestry, invalid direction, non-finite values, duplicate IDs, inconsistent event chains, unsupported module IDs/versions and trailing data.

## Limits

Current event execution recognizes RCS-01, RCS-02 and ordered MODULE-CHAIN compositions of those modules. RED applies the chain in declared order; BLUE applies each inverse in reverse order. Each event stores the ordered module IDs/versions and independent parameter snapshots. The numeric profile is recorded as metadata; it does not yet select a runtime arithmetic backend. The store is an in-memory append-only graph with deterministic text serialization, not an authenticated database or crash-safe filesystem writer. Large-scale storage indexing and schema migration remain separate concerns.

See cpp/include/protagonist/event_store.hpp and cpp/tests/test_event_store.cpp.
