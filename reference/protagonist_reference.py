"""PROTAGONIST RCS-01..05 reference implementation; not a production plugin."""
from __future__ import annotations
from dataclasses import dataclass
from math import sin, exp, log, pi, isfinite
from typing import Callable, Tuple
State = Tuple[float, float, float, float]

@dataclass(frozen=True)
class Params:
    K: float
    L: float
    alpha: float
    beta: float
    def validate(self):
        if not all(isfinite(v) for v in (self.K,self.L,self.alpha,self.beta)):
            raise ValueError("All parameters must be finite")

def _state(s):
    if len(s)!=4 or not all(isfinite(v) for v in s):
        raise ValueError("State must contain four finite values")

def rcs01_forward(s: State,p: Params)->State:
    _state(s); p.validate()
    x,y,z,w=s
    y1=y+p.K*sin(x+p.alpha*z)
    x1=x+y1
    w1=w+p.L*sin(z+p.beta*x1)
    z1=z+w1
    out=(x1,y1,z1,w1); _state(out); return out

def rcs01_inverse(s1: State,p: Params)->State:
    _state(s1); p.validate()
    x1,y1,z1,w1=s1
    z0=z1-w1
    w0=w1-p.L*sin(z0+p.beta*x1)
    x0=x1-y1
    y0=y1-p.K*sin(x0+p.alpha*z0)
    out=(x0,y0,z0,w0); _state(out); return out

def rcs02_forward(s: State,p: Params)->State:
    _state(s); p.validate()
    x,y,z,w=s
    u=x+p.alpha*z
    yA=y+p.K*sin(u); wA=w+p.alpha*p.K*sin(u)
    xB=x+yA
    yB,wB=yA,wA
    v=z+p.beta*xB
    yC=yB+p.beta*p.L*sin(v); wC=wB+p.L*sin(v)
    zD=z+wC
    out=(xB,yC,zD,wC); _state(out); return out

def rcs02_inverse(s1: State,p: Params)->State:
    _state(s1); p.validate()
    xB,yC,zD,wC=s1
    z=zD-wC
    v=z+p.beta*xB
    yB=yC-p.beta*p.L*sin(v); wB=wC-p.L*sin(v)
    x=xB-yB
    u=x+p.alpha*z
    y=yB-p.K*sin(u); w=wB-p.alpha*p.K*sin(u)
    out=(x,y,z,w); _state(out); return out

def jacobian(f: Callable[[Tuple[float,...]],Tuple[float,...]],x:Tuple[float,...],h=1e-6):
    n=len(x); cols=[]
    for j in range(n):
        xp=list(x); xm=list(x); xp[j]+=h; xm[j]-=h
        fp,fm=f(tuple(xp)),f(tuple(xm))
        cols.append([(fp[i]-fm[i])/(2*h) for i in range(n)])
    return [[cols[j][i] for j in range(n)] for i in range(n)]

def det(a):
    m=[list(map(float,row)) for row in a]; n=len(m); d=1.0
    for i in range(n):
        pivot=max(range(i,n),key=lambda r:abs(m[r][i]))
        if abs(m[pivot][i])<1e-15: return 0.0
        if pivot!=i: m[i],m[pivot]=m[pivot],m[i]; d=-d
        pv=m[i][i]; d*=pv
        for r in range(i+1,n):
            factor=m[r][i]/pv
            for c in range(i+1,n): m[r][c]-=factor*m[i][c]
    return d

def matmul(a,b):
    return [[sum(a[i][k]*b[k][j] for k in range(len(b))) for j in range(len(b[0]))] for i in range(len(a))]
def transpose(a): return [list(row) for row in zip(*a)]

@dataclass(frozen=True)
class Event:
    params: Params
    module_id: str="RCS-01"
    module_version: str="1.0"

@dataclass
class Branch:
    branch_id: str
    root_state: State
    events: Tuple[Event,...]
    def replay(self,through=None):
        state=self.root_state
        events=self.events if through is None else self.events[:through]
        for e in events:
            if e.module_id=="RCS-01": state=rcs01_forward(state,e.params)
            elif e.module_id=="RCS-02": state=rcs02_forward(state,e.params)
            else: raise ValueError(f"Unknown module: {e.module_id}")
        return state
    def fork(self,branch_id,cursor):
        if cursor<0 or cursor>len(self.events): raise IndexError("cursor out of range")
        return Branch(branch_id,self.root_state,tuple(self.events[:cursor]))
    def append(self,event):
        return Branch(self.branch_id,self.root_state,self.events+(event,))

class ReversibleModule:
    def __init__(self,module_id,forward,inverse):
        self.module_id,self.forward,self.inverse=module_id,forward,inverse

def compose_forward(state,modules,params):
    out=state
    for m in modules: out=m.forward(out,params)
    return out
def compose_inverse(state,modules,params):
    out=state
    for m in reversed(modules): out=m.inverse(out,params)
    return out

def sigmoid_map(z:float,lo:float,hi:float)->float:
    if not all(isfinite(v) for v in (z,lo,hi)) or not lo<hi: raise ValueError("Invalid mapping inputs")
    if z>=0: q=1/(1+exp(-z))
    else:
        ez=exp(z); q=ez/(1+ez)
    return lo+(hi-lo)*q

def logit_inverse(value:float,lo:float,hi:float)->float:
    if not lo<hi or not lo<value<hi: raise ValueError("Inverse exists only strictly inside (lo, hi)")
    q=(value-lo)/(hi-lo)
    return log(q/(1-q))

@dataclass
class Oscillator:
    sample_rate: float
    carrier_hz: float
    mod_hz: float
    mod_index: float
    amplitude: float
    carrier_phase: float=0.0
    mod_phase: float=0.0
    def next_sample(self):
        if self.sample_rate<=0 or self.carrier_hz<0 or self.mod_hz<0:
            raise ValueError("Invalid oscillator frequencies/sample rate")
        sample=self.amplitude*sin(self.carrier_phase+self.mod_index*sin(self.mod_phase))
        self.carrier_phase=(self.carrier_phase+2*pi*self.carrier_hz/self.sample_rate)%(2*pi)
        self.mod_phase=(self.mod_phase+2*pi*self.mod_hz/self.sample_rate)%(2*pi)
        return sample
