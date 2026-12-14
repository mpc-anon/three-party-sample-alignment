"""Exhaustive small-field checks of the linear-algebra lemma, not a privacy proof."""
import unittest,collections,itertools
def parity(x):return x.bit_count()%2
def decode(rows,z):return sum(parity(row&z)<<i for i,row in enumerate(rows))
def corrector(rows,v,m):
    return next(z for z in range(1<<m) if decode(rows,z)==v)
def sample(rows,v,z,m):return z^corrector(rows,v^decode(rows,z),m)
class UniformFiber(unittest.TestCase):
    def test_exact_uniformity_every_value(self):
        for rows in ([1],[3],[1,2],[3,6]):
            m=3
            for v in range(1<<len(rows)):
                counts=collections.Counter(sample(rows,v,z,m) for z in range(1<<m))
                want={z for z in range(1<<m) if decode(rows,z)==v}
                self.assertEqual(set(counts),want)
                self.assertEqual(set(counts.values()),{1<<len(rows)})
    def test_joint_pivot_view(self):
        distributions=[];m=3
        for rows in ([1],[3],[1,2],[3,6]):
            counts=collections.Counter()
            for d1,d3,z in itertools.product(range(1<<m),repeat=3):
                d2=d1^d3;ref=sample(rows,decode(rows,d3),z,m);counts[d2,ref]+=1
            distributions.append(counts)
        self.assertTrue(all(d==distributions[0] for d in distributions))
if __name__=='__main__':unittest.main()
