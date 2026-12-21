# STAKE & BAKER — Experimental Operator Notes

**Status:** Research proposal / not part of the canonical PROTAGONIST core  
**Module family:** Reversible operator experiments  
**Inspiration:** Tezos terminology  
**Branch:** `research/stake-baker-operators`

---

## 1. Purpose and scope

STAKE and BAKER are proposed as two independent, composable reversible operators for experimentation within PROTAGONIST.

Their names are inspired by terms used in the Tezos ecosystem:

- **Stake** refers to delegated or self-bonded economic weight used in the protocol's proof-of-stake consensus and security model.
- **Baker** refers to a participant that performs block-production and validation duties in Tezos.

The operators specified here are mathematical abstractions. They do **not** implement Tezos consensus, token staking, block production, rewards, or blockchain functionality.

These operators are exploratory additions. They do not modify, replace, or redefine RCS-01, RCS-02, or any existing canonical transformation.

## 2. Shared state model

For the initial experiment, use the existing four-dimensional state representation:

\[
S = (x,y,z,w) \in \mathbb{R}^{4}
\]

The two operators act on selected coordinates while leaving the remaining coordinates unchanged.

Parameters are explicit inputs to each operation. A parameter value must be retained in the operation history so that the corresponding inverse can be evaluated with the same value.

## 3. STAKE — Weight Coupling

### 3.1 Forward operation

STAKE couples the value of one coordinate into another coordinate through a controllable weight parameter \(\lambda\):

\[
\operatorname{STAKE}_{\lambda}(x,y,z,w)
=
(x,\ y+\lambda x,\ z,\ w)
\]

Equivalently:

\[
\begin{aligned}
x' &= x \\
y' &= y + \lambda x \\
z' &= z \\
w' &= w
\end{aligned}
\]

Interpretation: \(x\) contributes a parameter-scaled amount to \(y\). No coordinate is discarded.

### 3.2 Inverse operation

\[
\operatorname{STAKE}^{-1}_{\lambda}(x',y',z',w')
=
(x',\ y'-\lambda x',\ z',\ w')
\]

The inverse uses the same \(\lambda\) that was used by the forward operation.

### 3.3 Basic properties

- Bijective for every finite real value of \(\lambda\).
- Inverse is explicit and exact over real arithmetic.
- Jacobian determinant is \(1\).
- The operation is a shear transformation.
- It preserves four-dimensional volume.

## 4. BAKER — State Forging

### 4.1 Forward operation

BAKER couples the value of \(y\) into \(z\) through a controllable parameter \(\mu\):

\[
\operatorname{BAKER}_{\mu}(x,y,z,w)
=
(x,\ y,\ z+\mu y,\ w)
\]

Equivalently:

\[
\begin{aligned}
x' &= x \\
y' &= y \\
z' &= z + \mu y \\
w' &= w
\end{aligned}
\]

Interpretation: the current value of \(y\) contributes a parameter-scaled amount to \(z\). The original state remains recoverable.

### 4.2 Inverse operation

\[
\operatorname{BAKER}^{-1}_{\mu}(x',y',z',w')
=
(x',\ y',\ z'-\mu y',\ w')
\]

The inverse uses the same \(\mu\) that was used by the forward operation.

### 4.3 Basic properties

- Bijective for every finite real value of \(\mu\).
- Inverse is explicit and exact over real arithmetic.
- Jacobian determinant is \(1\).
- The operation is a shear transformation.
- It preserves four-dimensional volume.

## 5. Composition and order dependence

The operators are individually reversible, but their composition is order-dependent.

### 5.1 STAKE followed by BAKER

\[
\operatorname{BAKER}_{\mu}
\circ
\operatorname{STAKE}_{\lambda}
\]

Applying STAKE first gives \(y_1=y+\lambda x\). BAKER then uses this updated value:

\[
(x,y,z,w)
\mapsto
(x,\ y+\lambda x,\ z+\mu(y+\lambda x),\ w)
\]

### 5.2 BAKER followed by STAKE

\[
\operatorname{STAKE}_{\lambda}
\circ
\operatorname{BAKER}_{\mu}
\]

BAKER first updates \(z\), while STAKE subsequently updates \(y\):

\[
(x,y,z,w)
\mapsto
(x,\ y+\lambda x,\ z+\mu y,\ w)
\]

### 5.3 Non-commutativity

In general:

\[
\operatorname{BAKER}_{\mu}
\circ
\operatorname{STAKE}_{\lambda}
\neq
\operatorname{STAKE}_{\lambda}
\circ
\operatorname{BAKER}_{\mu}
\]

The difference appears in the third coordinate:

\[
\Delta z = \mu\lambda x
\]

The operators commute in special cases, including when \(\lambda=0\), \(\mu=0\), or \(x=0\). They are not generally commutative.

### 5.4 Reverse traversal of a composed sequence

If the forward sequence is:

\[
S_0
\xrightarrow{\operatorname{STAKE}_{\lambda}}
S_1
\xrightarrow{\operatorname{BAKER}_{\mu}}
S_2
\]

then reverse traversal must apply the inverse operators in reverse order:

\[
S_2
\xrightarrow{\operatorname{BAKER}^{-1}_{\mu}}
S_1
\xrightarrow{\operatorname{STAKE}^{-1}_{\lambda}}
S_0
\]

This is mathematical inverse traversal, not playback reversal or a generic undo command.

## 6. Proposed experiment: BAKER CYCLE

A BAKER CYCLE is a finite, explicitly recorded sequence of STAKE and BAKER operations.

Example:

\[
S_0
\xrightarrow{S_{\lambda_1}}
\xrightarrow{B_{\mu_1}}
\xrightarrow{S_{\lambda_2}}
\xrightarrow{B_{\mu_2}}
S_4
\]

Each step must record:

1. Operator identity.
2. Parameter value.
3. Input state and output state (or sufficient checkpoint data).
4. Sequence index.
5. Numeric representation and precision profile.

A reverse traversal reads the operation history backward and applies the matching inverse for each step.

Potential research questions:

- How does operator order affect the resulting state?
- How do parameter sequences affect long-run trajectories?
- Which parameter schedules produce periodic or bounded behavior?
- How does floating-point error accumulate over long cycles?
- Can shared conformance vectors verify forward and reverse traversal across implementations?

No periodicity, stability, or useful signal-processing behavior is assumed. These are questions for numerical experiments.

### 6.1 A readable numerical example

The symbols above describe the general rule. Here is the same BAKER CYCLE with ordinary numbers.

Start with:

```text
(x, y, z, w) = (2, 3, 5, 0)
```

Choose STAKE with λ = 2:

```text
y becomes y + λ × x
  = 3 + 2 × 2
  = 7

State after STAKE: (2, 7, 5, 0)
```

Then choose BAKER with μ = 3:

```text
z becomes z + μ × y
  = 5 + 3 × 7
  = 26

State after BAKER: (2, 7, 26, 0)
```

So the complete forward cycle is:

```text
(2, 3, 5, 0)
  -- STAKE (λ = 2) --> (2, 7, 5, 0)
  -- BAKER (μ = 3) --> (2, 7, 26, 0)
```

To travel back, use the same parameters in reverse order:

```text
BAKER: z = 26 - 3 × 7 = 5
STAKE: y =  7 - 2 × 2 = 3

(2, 7, 26, 0)
  -- inverse BAKER --> (2, 7, 5, 0)
  -- inverse STAKE --> (2, 3, 5, 0)
```

In plain language: STAKE adds a weighted amount of x to y; BAKER adds a weighted amount of the updated y to z. To recover the starting numbers, subtract those same contributions in the opposite order. The example is deliberately small so the arithmetic can be checked by hand.

## 7. Numerical verification requirements

Before these operators are promoted beyond experimental status, implement tests for:

- Forward followed by inverse recovery.
- Both composition orders.
- The predicted order difference \(\Delta z=\mu\lambda x\).
- Zero-parameter and zero-coordinate edge cases.
- Large and small parameter magnitudes.
- Floating-point error over repeated cycles.
- Deterministic replay using recorded parameter snapshots.

The real-arithmetic inverse formulas do not guarantee bitwise-identical recovery in finite-precision arithmetic. Tests should report tolerances and error metrics rather than claim perfect floating-point reversibility.

## 8. Relationship to the canonical PROTAGONIST architecture

For now:

- STAKE and BAKER are experimental operators only.
- They must not silently alter the existing RCS-01 transformation.
- They must not be mixed into RCS-02's canonical symplectic formulation without a separate mathematical analysis.
- Their implementation, if approved, should use the project's existing reversible-module contract and conformance-test conventions.
- Audio, MIDI, and other data formats remain adapters or applications; these operators do not assign semantic meaning to their input coordinates.

Promotion into the canonical architecture requires mathematical review, implementation, shared tests, and explicit approval.

## 9. Current status

| Item | Status |
|---|---|
| STAKE forward and inverse definitions | Proposed |
| BAKER forward and inverse definitions | Proposed |
| Individual real-arithmetic bijectivity | Analytically established for the definitions above |
| Unit Jacobian determinant | Analytically established |
| Composition order difference | Analytically established |
| C++ implementation | Not implemented |
| Shared conformance tests | Not implemented |
| Numerical stability study | Not implemented |
| Canonical-core integration | Not approved |

---

**Design note:** The names borrow a conceptual vocabulary from Tezos, but the mathematics is independent of Tezos. STAKE expresses weighted coupling; BAKER expresses state composition. Their most interesting shared property is that both are reversible individually while their order of composition generally matters.
