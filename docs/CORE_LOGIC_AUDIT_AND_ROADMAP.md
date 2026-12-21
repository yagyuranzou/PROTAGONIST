# PROTAGONIST — Core Logic Audit & Architecture Roadmap

**Audit date:** 2026-12-21  
**Scope:** Mathematical definitions, Python reference, C++17 RCS-01 core, History/checkpoint engine, and research-tool boundaries.

## 1. Executive conclusion

PROTAGONIST has a coherent mathematical baseline in RCS-01: a four-dimensional state, four reversible shear maps, a fixed forward order, a fixed inverse order, and an analytically established unit Jacobian determinant.

The next task is not product feature development. Complete the pre-product mathematical and architectural foundations first. The extensive numerical validation package is intentionally postponed and will be handled carefully afterward.

Keep three kinds of claims separate:

1. **Mathematical property:** follows from equations and proof.
2. **Implementation property:** demonstrated by tests on a specific implementation and environment.
3. **Product property:** demonstrated only after integration into a real host or runtime.

A test in one layer must never silently become a claim about another layer.

## 2. Canonical RCS-01 mathematical model

### 2.1 State and parameters

State:

\[
S=(x,y,z,w)\in\mathbb R^4
\]

Parameter snapshot:

\[
\Theta=(K,L,\alpha,\beta)\in\mathbb R^4
\]

The current specification requires finite real parameters but does not define global parameter bounds. Do not add arbitrary clamps or silently normalize state values.

### 2.2 One complete forward step

\[
\begin{aligned}
y_1 &= y+K\sin(x+\alpha z) && (A)\\
x_1 &= x+y_1 && (B)\\
w_1 &= w+L\sin(z+\beta x_1) && (C)\\
z_1 &= z+w_1 && (D)
\end{aligned}
\]

\[
F_\Theta(x,y,z,w)=(x_1,y_1,z_1,w_1)
\]

The order is part of the definition. Reordering B and C changes the map because C reads the updated x coordinate.

### 2.3 Exact inverse in real arithmetic

\[
\begin{aligned}
z &= z_1-w_1 && (D^{-1})\\
w &= w_1-L\sin(z+\beta x_1) && (C^{-1})\\
x &= x_1-y_1 && (B^{-1})\\
y &= y_1-K\sin(x+\alpha z) && (A^{-1})
\end{aligned}
\]

Each inverse step must use coordinate values restored by the later inverse steps. The inverse order is D⁻¹ → C⁻¹ → B⁻¹ → A⁻¹.

### 2.4 Why parameters can influence the whole state

A parameter does not directly overwrite every coordinate. It changes one calculation, and that result becomes input to later calculations.

Let \(u=x+\alpha z\), \(v=z+\beta x_1\). For one step:

\[
\frac{\partial y_1}{\partial K}=\sin u,\qquad
\frac{\partial y_1}{\partial\alpha}=Kz\cos u
\]

Because \(x_1=x+y_1\), these sensitivities also affect \(x_1\).

\[
\frac{\partial w_1}{\partial K}
=L\beta\cos v\,\sin u
\]

\[
\frac{\partial w_1}{\partial\alpha}
=L\beta Kz\cos v\cos u
\]

\[
\frac{\partial w_1}{\partial L}=\sin v,\qquad
\frac{\partial w_1}{\partial\beta}=Lx_1\cos v
\]

Since \(z_1=z+w_1\), these sensitivities also affect \(z_1\).

Interpretation:

- K and α enter A, affect y₁ and x₁, and can then affect C and D.
- L and β enter C, directly affect w₁ and z₁, and affect later iterations through the new state.
- On the next iteration, all four updated coordinates become inputs to the next A/B/C/D sequence.

This is the mathematical reason a parameter can have system-wide consequences: changes propagate through the dependency chain and across iterations. The effect is state-dependent. Derivatives can be zero at particular states; no parameter is guaranteed to visibly change every coordinate on every step.

**Important:** RCS-01 currently has four independent parameters. It does not define one master scalar that controls all four. A master control would be a new parameterization layer, not a description of the existing equations.

### 2.5 Established properties and non-claims

- Each elementary operation is a shear with an explicit inverse.
- The composition is bijective for every finite real parameter snapshot, in exact real arithmetic.
- Each elementary Jacobian has determinant 1; therefore the complete map has determinant 1.
- The map preserves four-dimensional volume locally.
- Unit determinant does not establish symplecticity, chaos, ergodicity, boundedness, or long-term numerical stability.
- Floating-point forward/inverse round trips are approximate, not bitwise identities.

## 3. System architecture and responsibility boundaries

The intended dependency direction is:

**Mathematical Core → Validation → History/Persistence → Research and Mapping → Future Product**

| Layer | Responsibility | Must not own |
|---|---|---|
| Mathematical Core | State, parameters, forward/inverse maps, mathematical invariants | UI, DAW, audio device, file format |
| Validation | Reference vectors, round trips, Jacobian/sensitivity checks, stress tests | Changing core equations to make tests pass |
| History Engine | Parameter snapshots, timeline cursor, undo/redo, fork, replay | Redefining the mathematical inverse |
| Persistence | Versioned serialization, load validation, compatibility rules | Mathematical interpretation of coordinates |
| Research instruments | Plot trajectories, derivatives, determinants, errors, export experiments | Becoming the source of truth for equations |
| Control mapping | Map core state to bounded/domain-specific controls | Clamping or changing core state |
| Sound engine | Generate samples from mapped controls | Claiming audio output is automatically reversible |
| Product integration | Host, GUI, presets, MIDI, lifecycle and real-time constraints | Changing the mathematical definition without a new model version |

## 4. Current implementation inventory

| Area | Current status | Boundary |
|---|---|---|
| RCS-01 equations | Analytically specified | Master spec is mathematical source of truth |
| Python reference | Implemented and tested | Reference behavior, not product integration |
| C++17 RCS-01 | Implemented | Independent core and tests |
| C++ History | Implemented | Linear RCS-01 timeline with cursor and parameter snapshots; navigation is not temporal inversion |
| Temporal direction layer | Implemented in C++ | Computes adjacent future/past states from the current state; distinct from History cursor navigation |
| Parameter timeline / TemporalEngine | Implemented and tested | Boundary-indexed snapshots, strict missing-boundary behavior, versioned text persistence v1 |
| C++ checkpoint v1 | Implemented | Validated History timeline persistence; separate from temporal schedule and branch graph formats |
| Temporal advanced infrastructure | Implemented and tested | Deterministic scheduler, branch graph v1 persistence, arbitrary-time navigation and interval recomputation |
| Shared conformance vectors | Implemented | Versioned TSV consumed by C++, Python and browser runner |
| Visual Lab | RCS-01 Mathematical Lab + RCS-02/RCS-05 Research Lab + shared-vector runner | Independent JavaScript calculations; RCS-02 analytic sensitivity and RCS-05 control/FM preview; shared TSV currently validates RCS-01 only |
| RCS-02 | Analytic derivation, Python reference and independent C++17 map | Separate canonical symplectic model with its own inverse and basic tests |
| RCS-03 EventStore | C++ v2 implemented | Immutable event IDs/ancestry, RED/BLUE records, branch cursor, replay validation, ordered RCS-01/RCS-02 composite dispatch and v1 import compatibility |
| RCS-04 ModuleChain | C++ contract/composition implemented | Dynamic state/parameter vectors, coordinate schemas, inverse order and RCS adapters; no dynamic loader or schema migration |
| RCS-05 Sonification | C++ mapping and polyphonic audio research engine implemented | Bidirectional mappings, sample-indexed event log, ADSR, polyphony, PolyBLEP and 4x oversampling/FIR; residual aliasing and real-time product integration remain open |
| JUCE / AU / VST3 / DAW / Reaktor | Not implemented in this phase | Product integration deferred |

## 5. Structural gaps to resolve

### G1 — Mathematical inverse versus history undo

These operations need different contracts:

- **Mathematical inverse:** calculate the previous state using inverse equations and the matching parameter snapshot. This is approximate in floating-point arithmetic and directly tests RCS-01 reversibility.
- **History undo:** move the timeline cursor to a previously recorded state. Each record already stores its before-state, so cursor undo can restore that snapshot exactly within the stored representation.
- **Replay:** recompute from the root using recorded events and compare against saved snapshots within a declared tolerance.

The C++ History implementation has now been corrected: undo and redo navigate using the stored before/after snapshots, while numerical inverse remains a separate mathematical-core operation. This avoids accumulating floating-point inverse drift during timeline navigation. A deterministic replay method is now implemented: it recomputes from the root through a selected cursor without mutating the active cursor. Tests cover both a mid-history cursor and the full history.

The project now also has a distinct temporal-direction layer. Its contract is not Undo: from the currently held state, it computes one adjacent state toward the future using F, or toward the past using F⁻¹, and updates a signed temporal position. It permits direction changes at any reached state without requiring a stored History record. ParameterTimeline and TemporalEngine now store parameter snapshots by transition-boundary index and select the correct snapshot automatically in either direction. The C++ implementation and tests are in temporal.hpp, temporal_engine.hpp, test_temporal.cpp and test_temporal_engine.cpp. The temporal infrastructure has since been extended with versioned timeline persistence, a pure deterministic scheduler, persistent branch graph serialization, arbitrary-time navigation and interval recomputation. See TEMPORAL_DIRECTION_MODEL.md and cpp/docs/TEMPORAL_ADVANCED_FORMAT.md.

### G2 — Linear history versus event graph

The C++ History implementation remains a linear record vector. Separately, TemporalBranchGraph now stores named temporal branches with parent IDs, anchor states/times, independent parameter timelines, and versioned import/export. This is distinct from the RCS-03 EventStore, which now provides an immutable event graph for the supported core maps.

Do not describe the current implementation as a complete immutable event-sourcing engine.

### G3 — Module contract

The C++ RCS-04 ModuleContract and ModuleChain now declare and enforce module ID/version, state dimension, coordinate schema, module-specific parameter names and dimensions, forward/inverse functions, and separate bijective/volume-preserving/symplectic declarations. RCS-01 and RCS-02 adapters are included. Dynamic loading, schema migration and automatic proof discovery are explicitly outside this core contract. A generic module does not assume that all modules share the same four parameters.

### G4 — Cross-implementation conformance

The C++ core, Python reference and browser Visual Lab remain separate implementations. They now consume the same versioned RCS-01 conformance TSV for fixed forward/inverse cases; broader randomized and long-trajectory cross-runtime profiles remain future work.

The browser page is not a substitute for C++ tests, and Python test results are not evidence that C++ or a product build has passed.

### G5 — Numerical behavior and domain policy

The current model has no declared global bounds on K, L, α, β or state coordinates. This is appropriate for the mathematical baseline, but the engineering contract still needs finite-input/output rules, overflow/NaN handling, test profiles distinguished from the mathematical domain, long-trajectory diagnostics, precision/tolerance policy, and no hidden clamping or normalization.

A finite result over a selected test trajectory is not proof of boundedness for all initial states and parameters.

### G6 — Persistence and reproducibility

Checkpoint v1 stores a linear history, cursor, initial/current state and per-record parameters/states. It does not provide event identity, a branch graph, cryptographic integrity, crash-safe file replacement, or schema migration.

The temporal parameter timeline and branch graph now have independent versioned text formats. The shared RCS-01 vector file is versioned and consumed by C++, Python and the browser runner. A future reproducibility record should additionally bind model version, numeric profile, scheduler version and source commit.

### G7 — Control and audio are downstream layers

RCS-05 now implements invertible interior sigmoid/tanh mappings, sample-indexed audio event capture, ADSR, polyphonic voice allocation, PolyBLEP waveforms, and a 4x oversampled FM reference engine with FIR decimation. It does not alter RCS-01 or RCS-02. Finite-precision mapping saturation is rejected. Oversampling reduces aliasing but does not guarantee zero FM sideband aliasing. Audio synthesis is not automatically invertible; the project's reversibility guarantee applies to the mathematical state engine unless a separate audio-level proof and complete input record are developed.

## 6. Decisions to freeze

1. RCS-01 remains the original baseline and is not silently modified.
2. RCS-02 remains a separate canonical symplectic model.
3. State coordinates and model parameters are distinct concepts.
4. Parameter influence propagates through the dependency chain; no master scalar control currently belongs to RCS-01.
5. Mathematical inverse, history undo, replay and checkpoint restoration are separate operations.
6. Every module declares its own state and parameter contract before joining a generic composition engine.
7. Research visualization is an observer, never the mathematical source of truth.
8. No audio/plugin/Reaktor implementation starts until the core and architecture gates are met.

## 7. Work sequence and acceptance gates

### Gate A — RCS-01 mathematical contract

- Freeze equation notation, coordinate order and step order.
- Publish analytic inverse derivation.
- Publish Jacobian and determinant derivation.
- Publish parameter sensitivity derivations, including state-dependent zero-sensitivity cases.
- Add shared reference vectors with expected forward and inverse results.

**Pass condition:** an independent reviewer can implement the map from the specification alone and reproduce the reference vectors.

### Gate B — Core conformance

- Test forward/inverse in both directions.
- Test analytic Jacobian against finite differences.
- Test determinant over deterministic and randomized states.
- Test finite inputs, overflow behavior and long trajectories.
- Run the same versioned vectors against Python, C++ and Visual Lab.

**Pass condition:** all implementations agree within declared tolerances, with no hidden clamping or formula drift.

### Gate C — History semantics

- Separate mathematical inverse from cursor undo.
- Define apply, undo, redo, fork, replay and restore precisely.
- Preserve original branch futures when forking.
- Validate records and parameter snapshots.
- Test exact snapshot navigation separately from numerical inverse reconstruction.

**Pass condition:** history operations are deterministic and their guarantees are not confused with floating-point inverse accuracy.

### Gate D — Module architecture

- Define module descriptors and module-specific parameter schemas.
- Define state-dimension and coordinate compatibility rules.
- Define composition order and inverse order.
- Keep RCS-01 and RCS-02 independently versioned.
- Test compatible and deliberately incompatible module combinations.

**Pass condition:** a new module can be specified and validated without editing RCS-01 equations.

### Gate E — Research evidence

- Expand parameter sensitivity experiments.
- Measure finite-time trajectory separation without prematurely labeling it chaos.
- Investigate boundedness and numerical stability over explicitly stated domains.
- If symplecticity is a goal, verify the correct canonical structure separately.

**Pass condition:** each mathematical claim is labeled analytically established, numerically tested, or still open.

Current gate status: Gate A's RCS-01/RCS-02 analytic definitions and parameter-sensitivity derivations are documented; Gate C's History/Temporal/EventStore contracts are implemented; Gate D's generic module contract and adapters are implemented. Gate B and the empirical part of Gate E form the deliberately deferred numerical research package. The remaining work outside that package is implementation/documentation integration and final acceptance, not product integration.

## 8. Completed temporal infrastructure stage

The five temporal/conformance tasks are implemented in the C++17 research core and documented:

1. Versioned shared RCS-01 conformance vectors are consumed by C++, Python and the browser Visual Lab runner.
2. ParameterTimeline has a versioned sparse-boundary persistence format with time-origin metadata and strict validation.
3. DeterministicScheduler is a pure function of seed and boundary index; generated snapshots can be persisted for cross-platform reproducibility.
4. TemporalBranchGraph stores parent/child relationships, anchors and independent parameter schedules with versioned serialization.
5. Arbitrary-time navigation and inclusive interval recomputation use the correct boundary snapshot in either direction.

Numerical research package 2 is deliberately deferred and will proceed slowly: long-trajectory stress profiles, precision/error growth, parameter sensitivity experiments, cross-platform scheduler conformance, and performance/memory measurements. The current branch first completes the other pre-product foundations: analytic derivations, RCS-02 C++ map, immutable event store, generic module contract/adapters, RCS-05 reference mapping, and synchronized documentation. None of the deferred numerical results should be mislabeled as a proof of global boundedness, chaos or symplecticity.

**Project principle:** preserve the mathematical object; make every surrounding system explainable; add complexity only after its contract can be tested.


## 9. Current roadmap extension — Phase 03 and Phase 05

The current project roadmap uses the following phase labels, which supersede the older episode-oriented labels above:

- **Phase 03 — Numerical Validation:** deterministic research runner and explicit finite test profiles are added in cpp/tests/test_numerical_validation.cpp. See cpp/docs/PHASE03_NUMERICAL_VALIDATION.md. The profiles cover random round trips, RCS-01 determinant and RCS-02 canonical symplectic finite-difference diagnostics, parameter perturbation finiteness, a 2,048-step changing-parameter reverse traversal and scale profiles. CI execution is the acceptance gate; broader sensitivity, long-horizon, cross-platform and performance research remains open.
- **Phase 05 — Post-Production Architecture:** a neutral offline timeline contract is added in cpp/include/protagonist/post_production.hpp with tests in cpp/tests/test_post_production.cpp. See cpp/docs/PHASE05_POST_PRODUCTION_ARCHITECTURE.md. It validates source assets/regions, automation, MIDI event ordering and generated output provenance while keeping source material immutable. DAW adapters, media codecs, MIDI SMF and PPI product UI are not part of this phase.
- **External Modulation Routing (Serial / Parallel / Hybrid)** remains a later phase. It is not part of Phase 05 and does not alter the mathematical core.

These phase documents and test targets are the authoritative scope for this roadmap extension. Passing their CI tests demonstrates only the declared finite implementation profiles, not universal numerical stability or external DAW compatibility.


## 10. Phase 03 / 05 / 06 completion record

The current phase status below supersedes earlier roadmap paragraphs that described numerical validation or external routing as wholly deferred.

### Phase 03 — Numerical Validation
Implemented in `cpp/tests/test_numerical_validation.cpp` and specified in `cpp/docs/PHASE03_NUMERICAL_VALIDATION.md`. The acceptance profile includes 10,000 round trips per map, finite-difference determinant/symplectic diagnostics, analytic one-step parameter sensitivities compared with finite differences, 2,048-step changing-parameter RED/BLUE traversal for both maps, and scale profiles. The declared test matrix passed on Ubuntu, macOS and Windows (15/15 CTest targets in the recorded run). Broader long-horizon tangent growth, parameter-domain sweeps, ULP matrices and performance studies remain separate research work; they are not required to claim this finite-profile phase complete.

### Phase 05 — Post-Production Architecture
Implemented in `cpp/include/protagonist/post_production.hpp`. The contract defines a canonical integer timeline clock, source assets, audio regions, automation lanes, ordered MIDI events and provenance-bearing generated automation. Validation rejects malformed metadata, invalid enum values, out-of-bounds source regions, non-finite/non-monotonic automation and malformed MIDI ordering/ranges. Outputs are new artifacts; source lanes are not modified. Audio codecs, MIDI SMF, tempo-map conversion and DAW project adapters remain deferred and are not claimed complete.

### Phase 06 — External Modulation Routing
Implemented in `cpp/include/protagonist/modulation_routing.hpp`. The graph is explicitly offline and post-production. It supports serial processing, parallel fan-out into independent outputs, and hybrid branch graphs with explicit Add/Multiply/Average merge semantics. Merge requires identical target, interpolation, point count and exact timeline ticks; no implicit resampling or hidden normalization is allowed. Cycles, implicit multi-input merges, invalid lanes and non-finite results fail explicitly. The graph does not modify RCS-01/RCS-02 equations and is not a real-time modulation source. See `cpp/docs/PHASE06_OFFLINE_MODULATION_ROUTING.md`.

### Overall boundary
Phases 03, 05 and 06 establish the numerical acceptance profile, post-production data contract and offline modulation-routing runtime. Actual external DAW connectivity still requires file-format adapters and round-trip tests. JUCE/AU/VST3/Reaktor product integration remains later work.
