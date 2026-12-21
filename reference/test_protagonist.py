import math, random, unittest
from protagonist_reference import *

class TestRCS01(unittest.TestCase):
    def test_round_trip_random(self):
        rng=random.Random(1001); p=Params(0.73,-0.41,0.32,-0.27); worst=0.0
        for _ in range(5000):
            s=tuple(rng.uniform(-5,5) for _ in range(4))
            back=rcs01_inverse(rcs01_forward(s,p),p)
            worst=max(worst,max(abs(a-b) for a,b in zip(s,back)))
        self.assertLess(worst,2e-12)
    def test_jacobian_determinant(self):
        p=Params(0.73,-0.41,0.32,-0.27)
        for s in [(0.1,0.2,0.3,0.4),(-2.1,1.7,0.8,-3.2),(4,-4,2,-2)]:
            j=jacobian(lambda q:rcs01_forward(q,p),s,2e-6)
            self.assertAlmostEqual(det(j),1.0,delta=2e-5)

class TestRCS02(unittest.TestCase):
    def test_round_trip_random(self):
        rng=random.Random(2002); p=Params(0.73,-0.41,0.32,-0.27); worst=0.0
        for _ in range(5000):
            s=tuple(rng.uniform(-5,5) for _ in range(4))
            back=rcs02_inverse(rcs02_forward(s,p),p)
            worst=max(worst,max(abs(a-b) for a,b in zip(s,back)))
        self.assertLess(worst,2e-12)
    def test_symplectic_condition(self):
        p=Params(0.73,-0.41,0.32,-0.27)
        def canonical(q):
            x,z,y,w=q; xo,yo,zo,wo=rcs02_forward((x,y,z,w),p)
            return (xo,zo,yo,wo)
        J=[[0,0,1,0],[0,0,0,1],[-1,0,0,0],[0,-1,0,0]]
        for q in [(0.1,0.3,0.2,0.4),(-2.1,0.8,1.7,-3.2),(4,2,-4,-2)]:
            M=jacobian(canonical,q,1e-6); lhs=matmul(matmul(transpose(M),J),M)
            err=max(abs(lhs[i][j]-J[i][j]) for i in range(4) for j in range(4))
            self.assertLess(err,2e-5)

class TestHistoryAndComposition(unittest.TestCase):
    def test_history_replay_and_fork(self):
        s=(0.2,-0.3,0.4,0.1); p1=Params(0.1,0.2,0.3,0.4); p2=Params(-0.2,0.15,-0.1,0.25)
        root=Branch("main",s,tuple()); main=root.append(Event(p1)).append(Event(p2))
        at_one=main.replay(1); fork=main.fork("alt",1).append(Event(Params(0.9,0.8,0.7,0.6)))
        self.assertEqual(main.events,(Event(p1),Event(p2)))
        self.assertEqual(main.replay(1),at_one); self.assertNotEqual(fork.replay(),main.replay())
        self.assertEqual(main.replay(),rcs01_forward(rcs01_forward(s,p1),p2))
    def test_composition_inverse_order(self):
        p=Params(0.2,0.3,0.4,0.5)
        a=ReversibleModule("one",rcs01_forward,rcs01_inverse); b=ReversibleModule("two",rcs02_forward,rcs02_inverse)
        s=(0.4,-0.2,0.8,0.1); y=compose_forward(s,[a,b],p); back=compose_inverse(y,[a,b],p)
        self.assertLess(max(abs(x-z) for x,z in zip(s,back)),2e-12)

class TestSonification(unittest.TestCase):
    def test_sigmoid_logit_round_trip(self):
        for z in [-12,-5,-1,0,1,5,12]:
            v=sigmoid_map(z,20,20000); self.assertAlmostEqual(logit_inverse(v,20,20000),z,places=10)
    def test_mapping_endpoints_rejected_by_inverse(self):
        with self.assertRaises(ValueError): logit_inverse(20,20,20000)
        with self.assertRaises(ValueError): logit_inverse(20000,20,20000)
    def test_oscillator_deterministic_and_finite(self):
        a=Oscillator(48000,440,110,2.0,0.5); b=Oscillator(48000,440,110,2.0,0.5)
        xa=[a.next_sample() for _ in range(4096)]; xb=[b.next_sample() for _ in range(4096)]
        self.assertEqual(xa,xb); self.assertTrue(all(math.isfinite(x) and abs(x)<=0.5 for x in xa))
        self.assertNotEqual(len(set(xa[:100])),1)

if __name__=="__main__": unittest.main(verbosity=2)
