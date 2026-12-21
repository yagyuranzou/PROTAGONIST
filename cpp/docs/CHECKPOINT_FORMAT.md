# RCS-01 Checkpoint Format

## Scope

The C++ checkpoint format persists the complete linear `History` timeline, including the current cursor and any redo future. It is independent from the browser Visual Lab JSON checkpoint.

## Text format, version 1

The format is UTF-8 text with whitespace-separated fields:

1. Magic token: `PROTAGONIST_RCS01_CHECKPOINT`
2. Schema version: `1`
3. Cursor and record count.
4. Initial state: four finite doubles in x, y, z, w order.
5. Saved current state: four finite doubles.
6. One line per record: K, L, alpha, beta, four before-state values, four after-state values.

Doubles are written with `std::numeric_limits<double>::max_digits10` precision so parsing can round-trip the binary double value on a compatible implementation.

## Validation

Import rejects an unknown magic/version, truncated fields, malformed or non-finite numbers, counts above 1,000,000, cursor values beyond the record count, trailing tokens, invalid parameters, inconsistent before/after record chains, and a saved current state inconsistent with the cursor.

History consistency uses a `1e-10` absolute max-coordinate tolerance to allow ordinary floating-point reconstruction differences. The checkpoint is fully validated before a `History` object is returned.

## Relationship to the temporal parameter timeline

Checkpoint version 1 serializes the C++ linear History object only. It does not serialize the separate `ParameterTimeline` used by `TemporalEngine`. A temporal parameter-schedule persistence format, including its time origin, sparse boundary indices, model version, and validation rules, has not yet been specified. Do not assume that saving a History checkpoint also saves the temporal engine's complete parameter schedule.

## Guarantees and limits

- Retains redo history after an undo.
- Retains each transition's parameter snapshot.
- Restored histories can continue, navigate undo/redo using stored snapshots, and fork. Numerical inverse calculations are a separate mathematical-core operation.
- Does not provide encryption, authentication, a cryptographic checksum, or crash-safe filesystem replacement.
- Version 1 is a C++ engine format; browser Visual Lab JSON remains a separate format until an explicit compatibility layer is designed.
