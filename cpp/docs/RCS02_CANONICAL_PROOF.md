# RCS-02 — Canonical Symplectic Map

## Canonical coordinates

The public state storage order is (x,y,z,w). The canonical order is X=(q,p)=(x,z,y,w), where q=(x,z) and p=(y,w). The standard matrix is J=[[0,I],[-I,0]]. A differentiable map is symplectic when M^T J M=J in this canonical order.

## Elementary maps and analytic proof

RCS-02 composes four canonical shears.

1. A* kick: let V_A(q)=K cos(x+alpha z). Its gradient is (-K sin(u),-alpha K sin(u)), u=x+alpha z. The update p'=p-grad(V_A) gives y'=y+K sin(u), w'=w+alpha K sin(u).
2. X drift: x'=x+y', z'=z, with momentum unchanged.
3. C* kick: let V_C(q)=L cos(z+beta x'). Its gradient is (-beta L sin(v),-L sin(v)), v=z+beta x'. Thus y''=y'+beta L sin(v), w''=w'+L sin(v).
4. Z drift: z'=z+w'', x' unchanged.

A potential kick p -> p-grad(V(q)) has Jacobian block form [[I,0],[-H(V),I]]. Since the Hessian is symmetric, direct block multiplication gives M^T J M=J. A drift q -> q+Bp has block form [[I,B],[0,I]], where B is symmetric. The X drift uses B=diag(1,0), and the Z drift uses B=diag(0,1); both satisfy the same identity. Products of symplectic matrices are symplectic. Therefore the complete map is symplectic for the stated canonical structure.

This analytic proof does not imply bounded trajectories, chaos, or floating-point exact reversibility.

## Implementation status

cpp/include/protagonist/rcs02.hpp is an independent C++17 implementation. It shares finite-value State and Params types but does not call or modify RCS-01. Basic C++ tests check both round-trip directions and non-finite input rejection. Broader numerical stress and finite-difference symplectic profiles remain in the deferred numerical-validation work package.
