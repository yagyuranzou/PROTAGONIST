# Phase 07 — Time Model Implementation

**Status:** C++17 exact time primitives, PPQ SMF format 0/1 adapter, and a generic exact native Automation time adapter are implemented with deterministic tests. Vendor/DAW file-format adapters remain separate work.

## Implemented

Source: `cpp/include/protagonist/multi_domain_time.hpp`

- `Rational`: normalized signed numerator / positive denominator, exact arithmetic, explicit checked-overflow failure.
- Audio frame mapping: `audio_frame_to_seconds`, including source-frame origin and document placement.
- Generic native-unit mapping: `native_units_to_seconds`, used only when a source adapter can state an exact seconds-per-unit ratio.
- MIDI PPQ mapping: `TempoMap`, including the MIDI default tempo (500,000 microseconds per quarter note), ordered tempo events, same-tick source sequence, and piecewise exact conversion.
- Phase 05 compatibility: `to_timeline_ticks` reports Exact or Quantized, preserves the exact canonical time, records the selected rounding mode and signed quantization error, and can reject any non-exact conversion.
- Temporal State descriptor: stable document/time-origin/branch/module identity, exact canonical time, parameter snapshot identity, native source positions, mapping quality and parent provenance.
- Synchronization anchors: source identity validation and optional exact-only synchronization requirement; native Audio frame / MIDI tick nonnegative constraints and required sample-rate/PPQ validation.
- Generic native Automation adapter (`multi_domain_adapters.hpp`): import native points to exact canonical seconds using explicit source origin, seconds-per-unit ratio and document placement; export supports exact-only or explicit quantization with per-point error records, and rejects point collapse/reordering.
- MIDI SMF format 0/1 reader and serializer: PPQ division, delta-time VLQ, channel events, running-status expansion, Meta events and SysEx payload retention. A selected track's tempo Meta events can be extracted in source order; cross-track same-tick order is not guessed. Serialization writes explicit statuses and canonical delta times.

## Numeric contract

The canonical representation is a reduced rational number of seconds. No floating-point value is used as the authoritative timestamp. Floating-point conversion is only available as a presentation/convenience operation.

The current implementation stores numerator and denominator in signed 64-bit integers. Operations that exceed that range throw; there is no silent wrap, truncation or precision downgrade. A future arbitrary-precision backend may widen the supported range without changing the time semantics.

## Temporal State granularity

The implementation intentionally does not equate Temporal State with one audio sample, one MIDI tick, or one fixed-duration block. A descriptor identifies the mathematical transition boundary and references any relevant native positions. Event, automation-point, audio-block and state-transition granularities remain distinct.

## Synchronization contract

Every source keeps its own Native Position. Synchronization anchors provide a mapping to a shared document Canonical Time. An anchor marked Quantized or Approximate cannot satisfy an exact-only synchronization request. Unsupported source time cannot be synchronized. This implementation validates anchor semantics; it does not resample audio, rewrite MIDI, or interpolate automation.

## Tests

`cpp/tests/test_multi_domain_time.cpp` covers:

- rational normalization, arithmetic and overflow rejection;
- audio frame conversion and region offset;
- MIDI default tempo, tempo changes and same-tick event ordering;
- exact versus quantized Phase 05 tick conversion and rounding error;
- exact-only synchronization rejection, mismatched source identity, negative native Audio/MIDI positions and invalid source rates;
- SMF parsing of running-status events and parse → serialize → parse preservation of event ticks and bytes; tempo Meta extraction and invalid-tempo rejection;
- Temporal State identity and parameter-snapshot requirements.

`cpp/tests/test_multi_domain_adapters.cpp` covers exact import/export, quantization error, non-finite values, invalid interpolation and collapse prevention.\n\nCTest targets: `phase07_multi_domain_time_tests`, `phase07_midi_smf_tests`, and `phase07_multi_domain_adapters_tests`.

## Not yet implemented

- Broader SMF interoperability profiles (SMPTE division, format 2, malformed/noncanonical VLQ tolerance and application-specific extensions); format 0/1 PPQ events are implemented, but it is not yet a DAW-specific MIDI import/export integration.
- DAW tempo-map and meter-map import/export.
- DAW/vendor Automation file-format adapters and source-specific interpolation codecs (the generic time conversion contract is implemented).
- Audio codecs, resampling, file I/O and DAW region adapters.
- Persisted document schema, migration and crash-safe database.
- JUCE/AU/VST3/Reaktor integration.

**Boundary:** This phase now has an executable, tested time-domain foundation. It does not claim end-to-end DAW file interoperability.
