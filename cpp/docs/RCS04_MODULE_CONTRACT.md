# RCS-04 — Generic Reversible Module Contract

## Contract

The C++17 contract defines a module by a stable module ID and version, input/output state dimension, parameter dimension, forward and inverse maps, and separately declared bijective, volume-preserving, and symplectic properties. A symplectic declaration also names its canonical structure identifier. A declaration is metadata, not proof: each module must provide its own analytic proof and conformance tests.

## Composition

A ModuleChain accepts only bijective modules with matching adjacent state dimensions and parameter-vector sizes. Forward evaluation follows declaration order. Inverse evaluation traverses the same modules in reverse order. When two adjacent modules both claim symplecticity, their structure identifiers must match; otherwise composition is rejected rather than silently claiming preservation.

## Limits

The initial implementation uses dynamic vectors for finite-dimensional state and parameters. It does not provide dynamic library loading, schema migration, automatic proof discovery, or a universal coordinate transform. A module with a different dimension cannot be connected by padding, truncation, or projection unless a separately specified reversible adapter preserves all information. Module implementations are owned by the caller and must outlive a ModuleChain that references them.

## Implementation

See cpp/include/protagonist/module.hpp and cpp/tests/test_module.cpp. RCS-01 and RCS-02 adapters can be added after their contract metadata and coordinate conventions are formally bound; this generic interface intentionally does not falsely label arbitrary callbacks as analytically symplectic.
