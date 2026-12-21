# RCS-01 / RCS-02 Module Adapters

The generic RCS-04 ModuleChain now has concrete adapters for RCS-01 and RCS-02. Both expose the four-coordinate state and the ordered parameter vector (K,L,alpha,beta), while retaining separate module IDs and versions. RCS-01 is declared bijective and volume-preserving, not symplectic. RCS-02 is declared bijective, volume-preserving and symplectic under canonical structure ID canonical-x-z-y-w-v1.

Composition executes in declared order; inverse composition executes in reverse order. The adapter does not make RCS-01 symplectic and does not silently convert between different canonical structures.
