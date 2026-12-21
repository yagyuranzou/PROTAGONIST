# Phase 06 — External Modulation Routing (Offline)

**Status:** Implemented neutral C++ routing graph and deterministic contract tests. This is an offline/post-production dataflow graph, not a real-time modulation bus.

## 1. Purpose

Phase 06 connects PROTAGONIST processing to existing automation/control material from external sound systems. The direction is post-production: import existing lanes or parameter histories, process them through a graph, then export new lanes for later use in a DAW or other tool. PROTAGONIST is not a live LFO, plugin-sidechain controller, CV generator or performance-time modulation source.

The implementation is in `cpp/include/protagonist/modulation_routing.hpp`.

## 2. Graph contract

A graph consists of:
- immutable source `AutomationLane` inputs identified by stable lane IDs;
- processing nodes with stable node ID, processor ID/version and output-lane metadata;
- explicit input references to source lanes or upstream nodes;
- an explicit scalar transform callback for each node;
- an explicit merge policy when a node receives multiple lanes.

The graph is a directed acyclic graph (DAG). Duplicate node/output IDs, self-dependencies and cycles are rejected. Nodes are evaluated deterministically in stable node-ID order whenever dependencies are ready. Each output is newly materialized; input lanes are never mutated.

## 3. Three topologies

### Serial
A node consumes one source or upstream output. Its result feeds the next node. Example: imported cutoff automation → RCS-derived transform → range mapping → new cutoff lane.

### Parallel
Two or more nodes consume the same immutable source lane and independently produce separate outputs. No automatic summing or branch collapse occurs. This preserves branch comparison and avoids silently destroying alternative trajectories.

### Hybrid
Independent branches feed a later node. The receiving node must declare a merge mode:
- `Add`
- `Multiply`
- `Average`

Merge requires exact agreement on target, interpolation mode, point count and every timeline tick. There is no implicit resampling, time alignment, interpolation conversion, priority selection or hidden normalization. Incompatible lanes fail explicitly. A subsequent serial node may process the merged lane.

## 4. Determinism and failure behavior

- Source and output automation values must be finite.
- Ticks must be strictly increasing.
- Unknown interpolation/merge values are rejected.
- A multi-input node without an explicit merge is rejected.
- A missing source lane, incompatible timeline, cycle or non-finite transform result fails the render.
- Each render returns a new output collection; no source object is modified.
- Processor callbacks are runtime objects, not serialized executable code. A persistent routing graph format must store processor identifiers/versions and declarative parameters, then resolve implementations from a trusted registry. That persistence/registry is not part of this phase.

## 5. Relation to RCS core

Routing topology is not a new RCS equation and does not modify RCS-01 or RCS-02. A routing node may later wrap a reversible module or a declared non-reversible mapping. The routing layer must record that distinction. The current generic scalar callback does not itself assert bijectivity, volume preservation or symplecticity.

## 6. Acceptance tests

`cpp/tests/test_modulation_routing.cpp`, registered as `phase06_modulation_routing_tests`, covers:
- serial composition;
- parallel fan-out with independent outputs and source immutability;
- hybrid parallel branches, explicit average merge and serial continuation;
- cycle rejection;
- rejection of implicit multi-input merging;
- rejection of mismatched timeline points.

## 7. Deferred work

- DAW project/session and automation-lane import/export adapters.
- MIDI SMF and tempo-map conversion.
- Audio asset decoding/rendering and resampling.
- Persisted graph schema and trusted processor registry.
- Rich processors that consume full RCS state vectors and parameter timelines.
- Time-domain resampling, interpolation and alignment policies.
- JUCE/AU/VST3/Reaktor integration and real-time operation (not the target of this phase).

**Completion boundary:** Phase 06 establishes and tests serial, parallel and hybrid offline routing semantics. It does not claim external DAW connectivity until actual file-format adapters and round-trip tests exist.
