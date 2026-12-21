# Phase 03 — Numerical Validation Package

**Status:** Implemented research profiles; C++ build and all 15 CTest targets passed on Ubuntu, macOS and Windows in GitHub Actions run #210, including analytic sensitivity checks and long-horizon/scale profiles for both RCS maps.  
**Scope:** RCS-01 and RCS-02 numerical behavior. This package does not alter either mathematical definition.

## 1. Validation policy

The mathematical claims and numerical observations are separate. RCS-01 is analytically bijective and volume-preserving; RCS-02 is analytically symplectic in canonical coordinate order (x,z,y,w). Numerical tests check whether the current double-precision implementations behave consistently on stated finite test profiles. They do not prove global boundedness, chaos, ergodicity, universal stability, or exact reversibility in floating-point arithmetic.

No clamp, normalization, parameter rewrite, or state projection may be added to make a test pass.

## 2. Executable test package

cpp/tests/test_numerical_validation.cpp is a deterministic, fixed-seed research runner registered as phase03_numerical_validation_tests.

| Profile | Method | Current acceptance rule |
|---|---|---|
| Random round trips | 10,000 states per model across four finite parameter profiles | Maximum coordinate error < 2e-10 |
| RCS-01 volume diagnostic | Central finite-difference Jacobian and pivoted determinant | max |det(J)-1| < 3e-5 on five declared states |
| RCS-02 symplectic diagnostic | Finite-difference Jacobian in canonical order and residual MᵀJM-J | max element residual < 5e-5 on five declared states |
| Parameter sensitivity | Analytic one-step derivatives for all four parameters in RCS-01 and RCS-02 compared against central finite differences over 128 seeded states | Maximum absolute derivative disagreement < 2e-8 |
| Long changing-parameter trajectory | 2,048 forward steps per model with every boundary snapshot retained, then reverse in exact reverse order | All forward states finite; each model's final max-coordinate error < 2e-8 |
| Scale profile | RCS-01 and RCS-02 round trips at state scales 1e-6, 1, 1e3, 1e6 | Error < 5e-10 × (1 + scale) |

The thresholds apply only to these explicitly stated profiles. The test runner prints worst observed errors so CI logs preserve evidence rather than only a pass/fail bit.

## 3. Interpretation

- The finite-difference determinant is a numerical diagnostic; the analytic shear proof remains the source of the RCS-01 determinant claim.
- The finite-difference symplectic residual is a numerical diagnostic; the canonical kick/drift proof remains the source of the RCS-02 symplectic claim.
- Analytic one-step parameter sensitivities for both maps are compared with finite differences. This validates the implemented first-order formulas on the declared profile; it is not a proof of higher-order or long-horizon sensitivity behavior.
- The long trajectory is a selected bounded-parameter experiment, not evidence that all trajectories remain bounded.
- Scale tests do not define a supported global state domain.

## 4. Reproduction

From repository root:

```sh
cmake -S cpp -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

The new test target is independent of the existing 13 targets. A passing local or CI run is implementation evidence for that build environment only.

## 5. Remaining numerical research

The following are deliberately not claimed complete by this package:

1. Multi-step tangent propagation and long-horizon parameter-sensitivity growth studies.
2. Lyapunov/finite-time separation studies with careful non-chaos terminology.
3. Parameter/state-domain sweeps, overflow boundary characterization and conditioning analysis.
4. Long-horizon error-growth curves over multiple seeds and parameter regimes.
5. Cross-compiler and cross-architecture reproducibility matrix, including ULP distributions.
6. Performance and memory benchmarks with compiler, CPU, build mode and workload recorded.
7. Statistical reporting over repeated randomized batches and archived raw result artifacts.

These require separate, reproducible experiments and should not be collapsed into a single universal tolerance. The current package is a first executable numerical acceptance layer, not a proof of global numerical stability.
