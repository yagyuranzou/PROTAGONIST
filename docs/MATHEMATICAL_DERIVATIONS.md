# PROTAGONIST — Analytic Derivation Notes

本文件補足 Master Spec 中可直接解析完成的導數、敏感度與結構性質。它不包含長軌跡數值實驗；該研究包依專案決定延後。

## 1. RCS-01 state Jacobian

令 u=x+alpha z、y1=y+K sin(u)、x1=x+y1、v=z+beta x1、w1=w+L sin(v)、z1=z+w1。依 storage order (x,y,z,w)，

J_A = [[1,0,0,0],[K cos(u),1,alpha K cos(u),0],[0,0,1,0],[0,0,0,1]].

J_B = [[1,1,0,0],[0,1,0,0],[0,0,1,0],[0,0,0,1]].

J_C = [[1,0,0,0],[0,1,0,0],[0,0,1,0],[beta L cos(v),0,L cos(v),1]].

J_D = [[1,0,0,0],[0,1,0,0],[0,0,1,1],[0,0,0,1]].

Each is triangular with determinant 1. By the chain rule J_F=J_D J_C J_B J_A, hence det(J_F)=1. This establishes local volume preservation. It does not establish preservation of a canonical two-form.

## 2. RCS-01 parameter sensitivity

Treat the input state as fixed and differentiate the one-step output with respect to each parameter. Let c_u=cos(u), s_u=sin(u), c_v=cos(v), s_v=sin(v). In output storage order (x1,y1,z1,w1):

- dS'/dK = (s_u, s_u, L beta c_v s_u, L beta c_v s_u).
- dS'/dL = (0, 0, s_v, s_v).
- dS'/dalpha = (K z c_u, K z c_u, L beta K z c_v c_u, L beta K z c_v c_u).
- dS'/d beta = (0, 0, L x1 c_v, L x1 c_v).

These are state-dependent derivatives. A component may vanish at particular states (for example sin(u)=0 or cos(v)=0); therefore no parameter is guaranteed to alter every output coordinate at every step. Multi-step sensitivity follows the chain rule through the state Jacobians and these per-step parameter derivative vectors.

## 3. RCS-02 canonical symplectic proof

Use canonical order X=(q,p)=(x,z,y,w), with q=(x,z), p=(y,w), and J=[[0,I],[-I,0]].

For a potential kick p'=p-grad(V(q)), its Jacobian is M_K=[[I,0],[-H,I]], where H is the Hessian of V and is symmetric. Block multiplication gives M_K^T J M_K=J.

For a coordinate-selective drift q'=q+Bp, p'=p, its Jacobian is M_D=[[I,B],[0,I]]. Block multiplication gives M_D^T J M_D=J exactly when B is symmetric. RCS-02 uses B_X=diag(1,0) and B_Z=diag(0,1), both symmetric.

RCS-02 kick potentials:

- V_A=K cos(x+alpha z), with Hessian H_A=-K cos(u) [[1,alpha],[alpha,alpha^2]].
- V_C=L cos(z+beta x), with Hessian H_C=-L cos(v) [[beta^2,beta],[beta,1]].

Both Hessians are symmetric. Each kick and drift is therefore symplectic under the same J. A composition of symplectic maps is symplectic, so RCS-02 satisfies M^T J M=J analytically. In particular det(M)=1 for this connected canonical map.

## 4. RCS-02 parameter sensitivity recursion

Rather than expanding long expressions, use an exact forward derivative recursion for any parameter theta in {K,L,alpha,beta}. Initialize dx=dy=dz=dw=0 for a parameter derivative at fixed input state. Then:

1. u=x+alpha z; du=dx+alpha dz+[theta=alpha]z.
2. a=K sin(u); da=[theta=K]sin(u)+K cos(u)du.
3. yA=y+a; dyA=dy+da.
4. wA=w+alpha a; dwA=dw+[theta=alpha]a+alpha da.
5. xB=x+yA; dxB=dx+dyA.
6. v=z+beta xB; dv=dz+beta dxB+[theta=beta]xB.
7. c=L sin(v); dc=[theta=L]sin(v)+L cos(v)dv.
8. yC=yA+beta c; dyC=dyA+[theta=beta]c+beta dc.
9. wC=wA+c; dwC=dwA+dc.
10. zD=z+wC; dzD=dz+dwC.

The output derivative is (dxB,dyC,dzD,dwC). The bracket [condition] is 1 when the condition holds and 0 otherwise. This is an analytic chain-rule procedure and can be implemented without finite differences.

## 5. What is not established by these derivations

These derivations do not prove bounded trajectories, chaos, ergodicity, mixing, global numerical stability, or audio-output reversibility. RCS-01 is analytically bijective and volume-preserving. RCS-02 is analytically symplectic under its declared canonical structure. The deferred numerical research package will investigate finite-precision behavior over explicit domains without changing these mathematical definitions.
