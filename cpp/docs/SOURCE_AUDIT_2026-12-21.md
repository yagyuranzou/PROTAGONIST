# PROTAGONIST Source Audit — 2026-12-21

**Scope:** Historical point-in-time audit of the GitHub `main` source set on 2026-12-21 for the first engineering phase. This is a baseline record, not a current inventory; subsequent commits added the C++ temporal direction and parameter timeline engine. This audit does not assess plugin or Reaktor integration.

## Files reviewed

- `docs/PROTAGONIST_MASTER_SPEC.md`
- `reference/protagonist_reference.py`
- `reference/test_protagonist.py`
- `reference/TEST_REPORT.txt`
- `README.md`

## Baseline consistency

- The specification correctly defines RCS-01 in `(x, y, z, w)` order and forward execution A → B → C → D.
- The Python implementation's RCS-01 forward and inverse functions follow the stated formulas and required reverse execution D⁻¹ → C⁻¹ → B⁻¹ → A⁻¹.
- RCS-02 is explicitly described as a separate symplectic variant; it is not substituted into RCS-01.
- The existing 9 Python tests correspond to round-trip checks, finite-difference determinant/symplectic checks, basic replay/fork, composition, and RCS-05 mapping/oscillator checks. They are reference tests, not C++ or product integration tests.

## Engineering gaps observed

1. The Python `Params.validate()` checks finiteness only. That is consistent with the current mathematical spec, which does not define parameter bounds; arbitrary clamps would be inappropriate.
2. Existing history coverage is a small replay/fork example. It does not yet exercise a long changing-parameter trajectory reversed by retrieving parameter snapshots in reverse order.
3. The current tests do not validate both round-trip directions for RCS-01 over randomized inputs, nor do they test a longer finite trajectory.
4. The Python `Branch` is a minimal in-memory reference model. It does not implement persistent event identity, checkpoint storage, crash recovery, or a complete branch graph; the specification already identifies these as unfinished product-level work.
5. The C++17 mathematical core and C++ independent tests did not exist in the reviewed repository baseline.

## Scope decisions

- Preserve the RCS-01 formula as the baseline. No parameter range, state clamp, alternate mapping, or sound design is introduced.
- Implement a dependency-free C++17 RCS-01 core first, then independently test it against round-trip, Jacobian, history reversal, invalid-input, and finite-trajectory checks.
- RCS-02 and RCS-03..05 remain reference-spec layers for this first C++ core increment; expanding their C++ implementations requires a separately reviewed step.
- JUCE, AU/VST3, DAW, and Reaktor work is explicitly out of scope.
