from itertools import product
from collections import Counter
import json,unittest
from pathlib import Path
def mul(a,b):
    c=0
    for _ in range(2):
        if b&1:c^=a
        b>>=1;a<<=1
        if a&4:a^=7
    return c
def dot(a,b):
    v=0
    for x,y in zip(a,b):v^=mul(x,y)
    return v
def rank(rows):
    a=[list(x) for x in rows];r=0
    for j in range(len(a[0])):
        pivot=next((i for i in range(r,len(a)) if a[i][j]),None)
        if pivot is None:continue
        a[r],a[pivot]=a[pivot],a[r]
        inv=next(x for x in range(1,4) if mul(a[r][j],x)==1)
        a[r]=[mul(v,inv) for v in a[r]]
        for i in range(len(a)):
            if i!=r:
                c=a[i][j];a[i]=[v^mul(c,w) for v,w in zip(a[i],a[r])]
        r+=1
        if r==len(a):break
    return r
class IndependentColumn(unittest.TestCase):
    def test_exhaustive_augmented_rank_bound(self):
        checked=0;worst=0
        # Every full-rank 1- and 2-row matrix in GF(4)^2, every off-key row,
        # every independent completion coordinate on C and a.
        for n in [1,2]:
            for flat in product(range(4),repeat=2*n):
                rows=[flat[2*i:2*i+2] for i in range(n)]
                if rank(rows)!=n:continue
                for a in product(range(4),repeat=2):
                    fails=0;total=0
                    for rho in product(range(4),repeat=n+1):
                        augmented=[tuple(row)+(rho[i],) for i,row in enumerate(rows)]
                        fails+=rank(augmented+[tuple(a)+(rho[-1],)])==n
                        total+=1
                    assert fails*4<=total,(rows,a,fails,total)
                    if rank(rows+[a])==n:assert fails*4==total
                    else:assert fails==0
                    worst=max(worst,fails/total);checked+=1
        self.assertEqual(checked,3120)
        self.assertEqual(worst,0.25)

    def test_base_full_rank_does_not_imply_off_key_independence(self):
        self.assertEqual(rank([(1,0)]),1)
        self.assertEqual(rank([(1,0),(1,0)]),1)
