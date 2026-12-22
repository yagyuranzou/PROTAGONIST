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


## 10. STAKE & BAKER PLUS — Higher Mathematical Research

**Status:** Extended research proposal / not part of the canonical PROTAGONIST core

STAKE & BAKER PLUS is a proposed higher-mathematics research layer built on the original STAKE and BAKER operators. The original definitions remain unchanged. PLUS investigates the algebraic structures generated by their composition, commutators, and possible future extensions.

The goal is not to make the formulas complicated for appearance. The goal is to discover which deeper mathematical structures are already implied by the operators, and which new structures require additional definitions.

### 10.1 Matrix representation

Using the coordinate order \((x,y,z,w)\), write the operators as:

\[
S_{\lambda}=I+\lambda A,\qquad
B_{\mu}=I+\mu B
\]

where

\[
A=
\begin{pmatrix}
0&0&0&0\\
1&0&0&0\\
0&0&0&0\\
0&0&0&0
\end{pmatrix},
\qquad
B=
\begin{pmatrix}
0&0&0&0\\
0&0&0&0\\
0&1&0&0\\
0&0&0&0
\end{pmatrix}.
\]

Both generators are nilpotent:

\[
A^2=B^2=0.
\]

Therefore their matrix exponentials terminate exactly:

\[
e^{\lambda A}=I+\lambda A=S_{\lambda},
\qquad
e^{\mu B}=I+\mu B=B_{\mu}.
\]

This connects the original operators directly to Lie theory.

### 10.2 Lie algebra and the first generated operator

Define the Lie bracket by the convention:

\[
[A,B]=AB-BA.
\]

For the two generators above:

\[
[A,B]=
-
\begin{pmatrix}
0&0&0&0\\
0&0&0&0\\
1&0&0&0\\
0&0&0&0
\end{pmatrix}
=-C,
\]

where \(C=E_{31}\).

The corresponding coordinate operation is a direct coupling from \(x\) into \(z\):

\[
C(x,y,z,w)=(0,0,x,0)
\]

as a linear generator, or, as a finite transformation,

\[
K_{\nu}(x,y,z,w)=(x,y,z+\nu x,w).
\]

This is the algebraic source of the order-dependent term already observed in Section 5.

The sign depends on the stated bracket convention and on the order in which the group commutator is written. The measurable coordinate difference remains:

\[
(B_{\mu}S_{\lambda}-S_{\lambda}B_{\mu})S
=(0,0,\lambda\mu x,0).
\]

### 10.3 A three-dimensional nilpotent Lie algebra

The generated bracket closes:

\[
[A,B]=-C,\qquad [A,C]=0,\qquad [B,C]=0.
\]

Thus the Lie algebra generated by \(A\) and \(B\) is three-dimensional and two-step nilpotent. It is isomorphic to the three-dimensional Heisenberg Lie algebra.

This is a significant structural result: the two original operators generate a third independent direction through their non-commutativity, and that new direction is central in the generated Lie algebra.

The fourth coordinate \(w\) remains unchanged in this initial representation. The embedding is therefore a particular representation inside \(4\times4\) real matrices, not a claim that the full four-dimensional state space is dynamically active.

### 10.4 Baker–Campbell–Hausdorff (BCH) structure

For Lie algebra elements \(X\) and \(Y\), the BCH formula expresses the product of exponentials as one exponential:

\[
e^Xe^Y=e^Z,
\]

with

\[
Z=X+Y+\frac12[X,Y]
+\frac1{12}[X,[X,Y]]
+\frac1{12}[Y,[Y,X]]+\cdots.
\]

For this particular generated algebra, all brackets beyond the first commutator vanish because \(C\) is central. The series therefore terminates:

\[
e^{\lambda A}e^{\mu B}
=
\exp\left(
\lambda A+\mu B-\frac{\lambda\mu}{2}C
\right).
\]

Reversing the order changes the sign of the central term:

\[
e^{\mu B}e^{\lambda A}
=
\exp\left(
\lambda A+\mu B+\frac{\lambda\mu}{2}C
\right).
\]

This gives a compact algebraic description of order dependence. In this case BCH is not merely an infinite formal expansion: it reduces to a finite exact expression.

### 10.5 Group commutator

A group commutator measures the residual transformation produced by applying two operations and then their inverses in a specified order.

Using the convention

\[
G(\lambda,\mu)=
S_{\lambda}B_{\mu}S_{\lambda}^{-1}B_{\mu}^{-1},
\]

the centrality of \(C\) gives:

\[
G(\lambda,\mu)=e^{-\lambda\mu C}=K_{-\lambda\mu}.
\]

Changing the commutator convention changes the sign. The important property is that the residual operation is generated entirely by the interaction between STAKE and BAKER.

### 10.6 Research extensions

The following subjects are proposed investigations, not established properties of the current operators:

- **Dynamical systems:** fixed points, periodic orbits, stability, bifurcations, Lyapunov exponents, and long-run parameter schedules.
- **Symplectic geometry:** determine whether a meaningful symplectic form can be defined for these operators, or whether an extended state representation is required. Unit determinant alone does not establish symplecticity.
- **Differential geometry and topology:** study invariant structures, group actions, orbit spaces, and the geometry of extended operator families.
- **Parameter dynamics:** investigate whether \(\lambda\) and \(\mu\) can become state variables while preserving invertibility of the complete transformation. Updating parameters irreversibly would not qualify.
- **Numerical analysis:** compare exact algebraic identities with finite-precision implementations, including accumulated error and conditioning.

### 10.7 Verification programme

Before any PLUS result is treated as an implementation fact, the research should include:

1. Symbolic verification of the matrix products and bracket identities.
2. Tests of the finite transformations against their matrix representations.
3. Verification of the BCH identities for this nilpotent algebra.
4. Verification of the group-commutator sign under the documented convention.
5. Numerical tests over parameter ranges and repeated compositions.
6. A clear separation between analytically proven properties, numerically tested properties, and proposed extensions.

### 10.8 Status and relationship to PROTAGONIST

| Item | Status |
|---|---|
| Original STAKE and BAKER definitions | Unchanged |
| Matrix representations | Analytically derived |
| Nilpotent generators | Analytically established |
| Three-dimensional generated Lie algebra | Analytically established |
| Heisenberg Lie algebra identification | Analytically established |
| BCH truncation for this algebra | Analytically established |
| Group-commutator identity | Analytically established; convention specified above |
| Symplectic formulation | Open research question |
| Parameter-state extension | Proposed |
| C++ implementation and conformance tests | Not implemented |
| Canonical-core integration | Not approved |

STAKE & BAKER PLUS remains an experimental mathematical research layer. It does not modify RCS-01 or RCS-02, and it does not imply any Tezos protocol functionality.

---

**Design note:** The names borrow a conceptual vocabulary from Tezos, but the mathematics is independent of Tezos. STAKE expresses weighted coupling; BAKER expresses state composition. Their most interesting shared property is that both are reversible individually while their order of composition generally matters.


## 11. STAKE & BAKER PLUS — Temporal / Ether Mathematics

**Status:** Extended mathematical research proposal / not part of the canonical PROTAGONIST core  
**Scope:** Additive dimensional extension from the existing four-dimensional state  
**Principle:** Preserve all previous definitions. This section adds research structures; it does not replace, rename, or reinterpret the original coordinates.

### 11.1 Mathematical and aesthetic doctrine

STAKE & BAKER PLUS may use an intentionally expansive, cosmological vocabulary—TIME, PHASE, ACTION, ETHER, FIELD, CONTINUUM—while maintaining strict mathematical standards.

The terminology is an aesthetic and conceptual layer, not evidence for a physical theory. In particular, “ETHER” is not a claim that a luminiferous or other physical ether exists.

The research follows five rules:

1. **Mathematical integrity:** definitions, derivations, and theorems must be internally consistent and independently checkable.
2. **Structural necessity:** every added coordinate must have a declared mathematical role; a decorative coordinate does not increase the system's true degrees of freedom.
3. **Reversibility:** every proposed transformation must state its domain, inverse, parameter requirements, and any information that must be retained.
4. **Geometric honesty:** volume preservation, symplecticity, contact geometry, and physical conservation are distinct properties and must not be conflated.
5. **Symbolic aesthetics:** notation and terminology may be expressive, but must never conceal an undefined operation or an unproved claim.

The intended result is mathematically serious work presented through a distinctive symbolic and cosmological vocabulary.

### 11.2 Dimensional ladder: 4D → 5D → 6D → 7D

The original state remains:

\[
S_4=(x,y,z,w)\in\mathbb{R}^4.
\]

No original coordinate or operator is removed.

#### 5D — TIME: Temporal Continuum

Add a time coordinate:

\[
S_5=(x,y,z,w,t)\in\mathbb{R}^5.
\]

The coordinate \(t\) is part of the mathematical state, rather than merely an external log timestamp. This permits explicitly time-dependent operator families, for example:

\[
\operatorname{STAKE}_{\lambda(t)}:
y'=y+\lambda(t)x,
\]

\[
\operatorname{BAKER}_{\mu(t)}:
z'=z+\mu(t)y.
\]

A time-dependent coefficient is not, by itself, a loss of reversibility. For a fixed time \(t\), each shear still has its corresponding inverse using the same coefficient evaluated at that same time.

A temporal advance can be included as an additional map:

\[
T_\tau(x,y,z,w,t)
=(x,y,z,w,t+\tau).
\]

A complete step must specify the order of the temporal shift and the time-dependent operators. Its inverse must undo those maps in reverse order and evaluate the coefficients at the recovered time. This makes the time convention explicit and prevents an ambiguous use of \(\lambda(t)\) or \(\mu(t)\).

Research topics: non-autonomous dynamical systems, time-dependent flows, temporal composition, and reversible time-coordinate transformations.

#### 6D — PHASE: Extended Temporal Phase Space

Add a coordinate conjugate to time:

\[
S_6=(x,y,z,w,t,p_t)\in\mathbb{R}^6.
\]

Here \(p_t\) is a formal temporal conjugate variable. In extended Hamiltonian mechanics it is commonly associated, subject to sign and convention choices, with negative energy. It is not simply another clock reading or an independently assumed physical quantity.

If the original four coordinates are equipped with a suitable symplectic pairing, a candidate extended symplectic form is:

\[
\Omega_6=
dx\wedge dy+
dz\wedge dw+
dt\wedge dp_t.
\]

This form is non-degenerate and closed on \(\mathbb{R}^6\). It defines a six-dimensional symplectic space.

Important qualification: defining \(\Omega_6\) does not prove that every existing STAKE or BAKER map preserves it. Each operator, and each proposed extension to \((t,p_t)\), must be tested against:

\[
F^*\Omega_6=\Omega_6.
\]

If this identity fails, the map is not symplectic with respect to this form, even if its Jacobian determinant is one. A symplectic extension may require a redesigned lift or additional coupled coordinate transformations; the original four-dimensional formulas remain unchanged.

Research topics: extended phase space, Hamiltonian flows, canonical transformations, temporal conjugacy, and symplectic invariants.

#### 7D — ACTION / ETHER: Contact-Geometric Extension

Add an action-like coordinate \(\sigma\):

\[
S_7=(x,y,z,w,t,p_t,\sigma)\in\mathbb{R}^7.
\]

A candidate contact one-form is:

\[
\alpha=
d\sigma-y\,dx-w\,dz-p_t\,dt.
\]

This is the standard contact form on a seven-dimensional space with three coordinate-momentum pairs and one additional action coordinate. It satisfies the contact condition:

\[
\alpha\wedge(d\alpha)^3\neq 0.
\]

The seventh coordinate \(\sigma\) is proposed as an action / generating-phase coordinate. Its precise interpretation and units must be fixed by the chosen mathematical model; “phase” and “action” are related concepts in some formulations but are not interchangeable without a declared convention.

A transformation \(F\) is contact with conformal factor \(g\neq0\) when:

\[
F^*\alpha=g\,\alpha.
\]

The stricter special case \(g=1\) preserves the contact form itself. A future STAKE & BAKER PLUS contact lift must specify which condition it targets and prove the corresponding identity. Merely adding \(\sigma\) does not make a transformation contact.

Research topics: contact transformations, contact Hamiltonian systems, Reeb dynamics, generating functions, action evolution, and the relationship between symplectic and contact geometry.

### 11.3 ETHER FIELD — a field over the state space, not an eighth dimension

ETHER is proposed as a mathematical field layer defined over the seven-dimensional state space, not as an additional coordinate:

\[
\mathcal{E}:\mathcal{M}_7\rightarrow\mathbb{R}.
\]

At the initial stage, \(\mathcal{E}\) may be a scalar field. More elaborate alternatives—vector fields, differential forms, tensor fields, or sections of suitable bundles—must be introduced only when their mathematical role is specified.

Possible research vocabulary:

- **Ether Potential:** a scalar potential or other explicitly defined field quantity.
- **Field Gradient:** the differential \(d\mathcal{E}\), or a gradient after a metric has been specified.
- **Phase Coupling:** a defined interaction between field data and phase-space coordinates.
- **Temporal Curvature:** curvature of a specified connection or geometric structure; not an informal synonym for changing time.
- **Geometric Invariants:** quantities proven invariant under a stated class of transformations.
- **Reversible Field Transformation:** an invertible map acting on the base space and, where relevant, a compatible transformation of the field.

A scalar field alone does not define a metric, connection, curvature, physical medium, or conservation law. Those require additional structures and explicit definitions.

### 11.4 Cross-dimensional operator research

The research objective is to investigate compatible extensions of the original operators across the dimensional ladder:

\[
F_4
\longrightarrow
F_5
\longrightarrow
F_6
\longrightarrow
F_7.
\]

Each arrow denotes a proposed extension, not an automatic consequence of adding a coordinate.

For every extension, document:

1. The complete domain and codomain.
2. The forward transformation.
3. The explicit inverse transformation.
4. Whether the added coordinates are independent degrees of freedom.
5. Whether the map preserves volume, a symplectic form, a contact structure, or none of these.
6. Required parameter snapshots, auxiliary data, and numerical precision.
7. Analytic proof and separate computational conformance tests.

A higher-dimensional extension must not silently change the original four-dimensional STAKE and BAKER definitions. A lifted operator may act on new coordinates while restricting to the original map on the original coordinates, but that compatibility must be demonstrated.

### 11.5 Research programme

| Layer | Principal mathematical subjects | Main question |
|---|---|---|
| 5D — TIME | Non-autonomous dynamics, temporal maps, reversible flows | How does explicit time participate in an invertible evolution? |
| 6D — PHASE | Symplectic geometry, Hamiltonian mechanics, canonical transformations | Can the extended operators preserve a declared symplectic structure? |
| 7D — ACTION / ETHER | Contact geometry, contact Hamiltonians, differential forms | Can the operators admit a coherent contact lift and action coordinate? |
| Cross-dimensional | Lie theory, noncommutative algebra, invariants, numerical analysis | Which structures survive composition and dimensional extension? |

### 11.6 Verification and claim discipline

The following distinctions are mandatory in all future documentation:

- **Defined:** a mathematical object has been specified precisely.
- **Analytically established:** a property has been proved from the definitions.
- **Symbolically verified:** an independent symbolic calculation confirms an identity.
- **Numerically tested:** a finite-precision implementation has been tested under stated conditions.
- **Implemented:** working software exists and is identified by version or commit.
- **Proposed:** a research direction has not yet been established.

In particular:

- The standard form \(\Omega_6\) defines a candidate symplectic structure; it does not establish that the current operators are symplectic.
- The form \(\alpha\) is a candidate contact form on the proposed 7D space; it does not establish that a current operator preserves it.
- ETHER is a mathematical field proposal, not a physical discovery.
- A reversible real-arithmetic formula does not guarantee bitwise reversibility in floating-point computation.
- Higher dimension does not automatically mean greater complexity, more information, or additional independent degrees of freedom.

### 11.7 Status

| Component | Status |
|---|---|
| Original 4D STAKE and BAKER | Existing experimental definitions; unchanged |
| 5D temporal state | Proposed extension |
| Time-dependent STAKE / BAKER | Proposed operator families |
| 6D extended phase space | Candidate geometric structure defined |
| Symplecticity of extended operators | Open; requires proof |
| 7D action coordinate | Proposed extension |
| 7D contact form | Standard candidate form defined |
| Contact lift of STAKE / BAKER | Open; requires construction and proof |
| ETHER field | Conceptual mathematical research proposal |
| Higher-dimensional implementation | Not implemented |
| Canonical PROTAGONIST integration | Not approved |

The dimensional expansion is an additive research programme. The original four-dimensional system and all earlier PLUS material remain intact. No result in this section changes the canonical PROTAGONIST core.

### 11.8 Design statement

> The mathematics must remain exact. The structure may become immense. The notation may evoke a universe. None of these permissions allows an unproved statement to become a theorem.

STAKE & BAKER PLUS aims to combine rigorous mathematics with a distinctive symbolic universe: scientific in its definitions, expansive in its geometry, and unapologetically elaborate in its presentation.

---

## 12. MATHEMATICAL & ALGORITHMIC RESEARCH SPECIFICATION — Formalization Layer

This section defines the documentation requirements for evolving STAKE & BAKER PLUS from a mathematical research specification toward a conformable algorithm specification. It is additive: it does not alter the original 4D operators or declare the proposed 5D–7D extensions implemented.

### 12.1 Specification layers

The project distinguishes four layers:

1. **Mathematical Definition** — objects, spaces, domains, assumptions, parameters, and properties stated in mathematical terms.
2. **Algorithm Specification** — deterministic, ordered procedures for forward and inverse evaluation, including inputs, outputs, constraints, and failure behavior.
3. **Reference Implementation** — executable realization identified by language, version, and commit; implementation details must not silently redefine the mathematics.
4. **Conformance Tests** — independent test vectors and properties used to check that an implementation follows the specification.

A document may contain all four layers, but each claim must identify which layer supports it. A research proposal is not an implementation, and passing finite tests is not an analytic proof.

### 12.2 Required operator record

Every operator intended to be part of an algorithm specification shall include, at minimum:

- **Identifier and version** — stable name and specification revision.
- **State schema** — ordered coordinates, types, units where meaningful, and interpretation conventions.
- **Domain and codomain** — exact admissible input and output spaces.
- **Parameter schema** — parameter names, types, admissible ranges, and whether parameters are fixed, time-dependent, or state-dependent.
- **Forward procedure** — explicit equations and an unambiguous evaluation order.
- **Inverse procedure** — explicit inverse equations and required order; no reliance on an informal “undo” description.
- **Composition semantics** — convention for notation and execution order when operators are composed.
- **Validity conditions** — assumptions under which the map is well-defined and invertible.
- **Auxiliary information** — any parameter snapshot, side information, or state needed for reconstruction.
- **Numerical contract** — arithmetic model, precision expectations, tolerance policy, and known sources of numerical loss.
- **Failure behavior** — defined response to invalid inputs or parameters; behavior must not be left implicit.
- **Verification record** — analytic properties, symbolic checks, numerical tests, and test-vector references, each labeled by evidence type.

### 12.3 Reversibility and numerical contract

For a declared forward map \(F:D\rightarrow C\), the specification must identify an inverse \(F^{-1}:C\rightarrow D\) and state the conditions under which:

\[
F^{-1}(F(s))=s,\qquad F(F^{-1}(u))=u.
\]

These identities are mathematical claims over the declared spaces. A floating-point implementation may only satisfy them within a stated tolerance, or may fail to recover bit-identical values due to rounding. If information is discarded, quantized, compressed, or otherwise lost, exact reversibility requires a declared reconstruction mechanism or side information; otherwise the operation must not be labeled exactly reversible.

### 12.4 Composition and reproducibility

A specification shall define composition explicitly. For example, \(G\circ F\) means that \(F\) is evaluated first and \(G\) second. The inverse composition is:

\[
(G\circ F)^{-1}=F^{-1}\circ G^{-1}.
\]

Reproducible evaluation requires recording the operator order, parameter values or parameter snapshots, specification version, and numerical environment where applicable. Time-dependent operators must also specify the temporal sampling or evaluation convention.

### 12.5 Conformance test requirements

A conforming test suite should include:

- Forward/inverse round-trip vectors with inputs, parameters, expected outputs, and precision/tolerance.
- Boundary and invalid-input cases for the declared domain.
- Composition-order tests, including noncommuting operator pairs where applicable.
- Tests for each claimed invariant or preserved geometric structure.
- Deterministic replay tests when reproducibility is claimed.
- Separate labels for analytic proof, symbolic verification, and finite numerical evidence.

Test vectors must be versioned with the specification. Numerical test success must not be presented as proof of a universal mathematical property.

### 12.6 Current specification maturity

| Layer | Current maturity |
|---|---|
| Original 4D STAKE / BAKER equations | Explicit experimental mathematical definitions with forward and inverse formulas |
| 4D composition and Lie/BCH research | Mathematical derivations documented; claims remain subject to their stated conventions |
| 5D TIME operators | Proposed; complete operator records not yet established |
| 6D PHASE operators | Candidate geometric structure documented; symplectic preservation remains unproved |
| 7D ACTION / ETHER operators | Candidate contact structure documented; contact lift remains open |
| Reference implementation | Not established by this research document |
| Conformance test vectors | To be authored as a separate, versioned test artifact |
| Canonical PROTAGONIST integration | Not approved by this specification |

This formalization layer establishes a disciplined path toward a full algorithm specification. It does not change the mathematical core, promote proposed extensions to established results, or imply software implementation.
