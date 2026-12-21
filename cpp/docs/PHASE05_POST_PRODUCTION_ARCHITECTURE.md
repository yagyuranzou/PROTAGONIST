# Phase 05 — Post-Production Architecture

**Status:** Neutral C++ timeline contract and validation tests implemented. DAW adapters, audio-file decoding/rendering and product interfaces are not implemented.

## 1. Product role

PROTAGONIST is an offline/post-production mathematical processing system. It operates on material that already exists: audio assets, arranged regions, automation curves, MIDI events and recorded parameter histories. It is not defined as a live LFO, real-time modulation source, performance controller or pre-production instrument.

The post-production interface is provisionally named **PPI — PROTAGONIST Post-Production Interface**.

## 2. Responsibility boundaries

1. **Media layer:** identifies original audio assets and their immutable source metadata.
2. **Timeline layer:** describes clip/region placement, automation points and MIDI events in an explicit integer timebase.
3. **Mathematical layer:** runs the selected RCS model and module chain on declared state/control data.
4. **Temporal layer:** records the boundary parameters, RED/BLUE direction, branch identity and recomputation range.
5. **Mapping layer:** translates processed state into destination parameter domains. Mapping saturation or clamping must be explicit and may be non-reversible.
6. **Artifact layer:** writes a new generated automation/MIDI/audio artifact with source and processor provenance. Original media and automation are never overwritten by the core.

The RCS core does not own audio codecs, DAW project formats, sample buffers, device callbacks or GUI state.

## 3. Canonical timeline model

The initial neutral contract is in cpp/include/protagonist/post_production.hpp:

- TimelineClock: positive integer ticks per second for one document.
- Asset: stable ID, source URI, source sample rate, channel count and frame count.
- AudioRegion: stable ID, source asset reference, timeline start tick, source start frame and frame count.
- AutomationLane: stable ID, target identifier, Step or Linear interpolation, strictly increasing integer-tick points and finite values.
- MidiEvent: integer tick, stable same-tick sequence order, channel and validated event payload.
- GeneratedAutomation: a new output lane with branch, processor/version and source provenance.

Audio source frame offsets remain in the source asset's sample domain. A timeline clock represents seconds as integer ticks. Exact sample alignment is guaranteed only when ticks_per_second is divisible by the source sample rate. Otherwise, an adapter must declare its conversion and rounding policy; it must never silently round or shift positions. MIDI PPQ ticks require a tempo map and explicit conversion before entering this canonical clock. Tempo-map conversion is not yet implemented in this contract.

## 4. Non-destructive processing transaction

A processing operation follows this logical transaction:

1. Validate the source document and its timebase.
2. Select an immutable source snapshot and a branch/anchor.
3. Select an explicit range and the exact parameter snapshots for every crossed transition boundary.
4. Run the chosen module chain offline.
5. Validate all generated values and time positions.
6. Store results as new artifacts with processor ID/version, branch ID, source document/asset identity and optional source digest.
7. Keep the original document and sibling branches unchanged.

A failed operation must not partially mutate the source document. Editing a historical parameter creates a new branch and invalidates downstream results only within that new branch's recomputation lineage.

## 5. RED / BLUE in post-production

RED and BLUE describe the direction of mathematical state evolution over recorded transition boundaries. They do not mean forward/reverse audio playback. The audio region remains in its timeline position unless an explicit, separate audio-edit operation requests otherwise.

For time-varying parameters, BLUE traverses boundary snapshots in reverse order. If a required boundary snapshot is missing, the operation fails without moving the temporal cursor or altering the input artifact.

## 6. Serial, parallel and hybrid operations

These are processing graph topologies, not RCS equations:

- **Serial:** output of one declared processing node becomes the input of the next.
- **Parallel:** multiple nodes receive the same immutable input snapshot and write independent branch outputs.
- **Hybrid:** branch outputs may be selected or combined under an explicit merge operator, then passed to a subsequent serial stage.

The existing RCS-04 ModuleChain remains a serial reversible-module composition primitive. The separate Phase 06 offline modulation-routing graph now provides serial, parallel and hybrid lane-level routing; see cpp/docs/PHASE06_OFFLINE_MODULATION_ROUTING.md. Routing topology does not alter the RCS equations.

## 7. Initial supported data semantics

The C++ contract validates source metadata, region bounds, finite and ordered automation points, MIDI channel/data ranges, stable same-tick event ordering and generated-artifact provenance. It does not yet parse or write MIDI SMF, read WAV/AIFF/FLAC, decode audio, represent arbitrary DAW automation metadata, or serialize complete sessions to a standard interchange format.

A future adapter must preserve:
- absolute timeline position and source-relative offset separately;
- event ordering for events sharing a timestamp;
- interpolation type and parameter identity;
- source document/asset identity;
- model/module versions and complete parameter snapshots;
- branch lineage and processing range;
- explicit conversion and quantization policy.

## 8. Acceptance tests

cpp/tests/test_post_production.cpp is registered as phase05_post_production_tests. It verifies a valid sample-clock document, source-region bounds, automation monotonicity and finiteness, MIDI channel/range/order validation, generated artifact provenance, and that creating a processed lane does not mutate source automation.

## 9. Deferred integrations

These are subsequent work, not claims of completion:

- MIDI Standard MIDI File import/export and tempo-map conversion.
- Audio file metadata/read/write adapters (e.g. WAV/AIFF/FLAC) and sample-rate conversion.
- DAW-specific session/automation adapters and round-trip tests.
- Non-destructive audio render/cache and generated media manifests.
- Automation merge/interpolation policies beyond Step and Linear.
- PPI GUI, JUCE plugin formats, DAW host lifecycle and Reaktor Ensemble.
- External Modulation Routing serial/parallel/hybrid graph runtime.

**Phase 05 completion boundary:** the post-production role, data semantics, source/output separation, processing transaction, time-direction rules and testable neutral timeline contract are defined and implemented. External format compatibility and host integration remain explicitly outside this phase.
