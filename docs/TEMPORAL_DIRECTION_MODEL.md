# PROTAGONIST — Temporal Direction Model

**Status:** Architecture contract for RCS-01 temporal traversal  
**Principle:** Forward and backward are two directions of computation in one reversible system.

## 1. The central distinction

PROTAGONIST must not define backward computation as an Undo operation.

- Temporal computation starts from the state currently held and calculates an adjacent state in the selected time direction.
- History navigation moves a cursor to a previously stored snapshot.
- Replay recomputes a stored sequence from its origin.
- Checkpoint restoration loads a validated saved representation.

Only the first item is the time-direction behavior described by the project. The other three are supporting data-management operations.

## 2. Discrete-time definition

Let S_t=(x_t,y_t,z_t,w_t) be the state at integer time position t.

For constant parameters Theta:

S_(t+1) = F_Theta(S_t)

S_(t-1) = F_Theta^(-1)(S_t)

The system can begin at any known state and move either toward larger or smaller time indices. A direction change is allowed at any reached state; it is not restricted to returning to a previously recorded origin.

This is a mathematical model of reversible state evolution. It does not assert physical time travel or reverse causality.

## 3. Time-varying parameters

If parameters vary with time, define one parameter snapshot for each transition boundary:

S_(t+1) = F_Theta_t(S_t)

The matching backward operation is:

S_t = F_Theta_t^(-1)(S_(t+1))

Therefore, when traversing from time T toward the past, the engine must use snapshots in the order Theta_(T-1), Theta_(T-2), ..., Theta_0.

Using the current/latest parameter values for every backward step is generally wrong. A reversible time-varying trajectory requires the parameter history, or an exactly reproducible rule that can recover the snapshot belonging to each boundary.

The temporal engine API deliberately receives the boundary's parameter snapshot on each step. Parameter scheduling and storage remain separate responsibilities until their own contracts are designed.

## 4. RCS-01 relation

RCS-01 already defines a bijective map in exact real arithmetic for every finite parameter snapshot. Its forward execution order is A -> B -> C -> D; its inverse order is D^-1 -> C^-1 -> B^-1 -> A^-1.

The temporal layer does not invent a second inverse formula. It selects forward() when moving from t to t+1, and inverse() when moving from t to t-1.

Floating-point calculations remain approximate. Long reverse traversals can accumulate numerical error; reversibility in the mathematical model does not mean bitwise restoration in finite precision.

## 5. C++ implementation boundary

cpp/include/protagonist/temporal.hpp introduces:

- TemporalDirection::TowardFuture
- TemporalDirection::TowardPast
- TemporalState, containing a current state and signed integer time position
- step(direction, boundary_params), which computes one adjacent state and updates the time position

The caller supplies the parameter snapshot for the boundary being crossed. This is intentional: the temporal state object does not silently assume that parameters are constant or own a hidden parameter scheduler.

The API permits changing direction at any state. It does not require a pre-existing History record.

## 6. What this does not mean

This first temporal layer does not yet provide a parameter timeline database or deterministic parameter function; arbitrary jumps across many time positions; a graph of multiple possible histories; event scheduling or external-input capture; a claim that arbitrary audio signals or physical processes can be reversed; or a claim of chaos, symplecticity, or bounded trajectories.

Those require separate mathematical and structural specifications.

## 7. Required tests and acceptance

The C++ temporal tests cover:

1. forward traversal followed by backward traversal with constant parameters;
2. a changing parameter snapshot at every transition boundary, consumed in reverse order;
3. changing direction at an arbitrary intermediate state.

Acceptance requires the state and time index to return within declared floating-point tolerance. These tests validate the temporal wrapper against the RCS-01 map; they do not replace the independent RCS-01 core tests.

## 8. Architectural decision

- Forward / Toward Future: compute S_(t+1) from S_t.
- Inverse / Toward Past: compute S_(t-1) from S_t.
- Undo / Redo: navigate stored history snapshots only.
- Replay: recompute a stored transition sequence from its origin.
- Temporal position: the signed index identifying the current discrete-time position.
- Boundary parameters: the parameter snapshot associated with the transition t <-> t+1.

**Design invariant:** temporal direction belongs to the mathematical computation layer, not the user-interface or history-navigation layer.
