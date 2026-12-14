"""Exact seven-region Venn counts; deterministic INPUT seeds, never crypto seeds."""
from hashlib import sha256
import random

REGIONS=('A','B','C','AB','AC','BC','ABC')
def generate(counts,seed=0):
    if set(counts)!=set(REGIONS) or any(type(v)!=int or v<0 for v in counts.values()):
        raise ValueError('Specify seven nonnegative integer Venn-region counts')
    sets={k:[] for k in 'ABC'}; seen=set(); idx=0
    for region in REGIONS:
        for _ in range(counts[region]):
            identifier=sha256(f'align-input-v1:{seed}:{idx}'.encode()).hexdigest()[:32];idx+=1
            if identifier in seen:raise RuntimeError('input hash collision')
            seen.add(identifier)
            for p in region:sets[p].append(identifier)
    for i,k in enumerate('ABC'):random.Random(f'{seed}:{i}').shuffle(sets[k])
    return sets

def configuration(kind,n):
    if n<0:raise ValueError('negative size')
    c=dict.fromkeys(REGIONS,0)
    if kind=='disjoint':c.update(A=n,B=n,C=n)
    elif kind=='identical':c['ABC']=n
    elif kind=='difference_full':c.update(AB=n,C=n)
    elif kind=='partial':
        q=n//4;c.update(A=n-3*q,B=n-3*q,C=n-3*q,AB=q,AC=q,BC=q,ABC=q)
    elif kind=='low_overlap':
        q=n//16;c.update(A=n-3*q,B=n-3*q,C=n-3*q,AB=q,AC=q,BC=q,ABC=q)
    elif kind=='high_overlap':
        common=3*n//4;pair=n//8;c.update(A=n-common-pair,B=n-common-pair,C=n-common,AB=pair,ABC=common)
    elif kind=='unequal':c.update(A=n,B=2*n,C=n//2,AB=n//2,AC=n//4,BC=n//8,ABC=n//4)
    elif kind=='nested':c.update(A=n//2,AB=n//4,ABC=n//4)
    elif kind=='empty_A':c.update(B=n,C=n//2,BC=n//2)
    elif kind=='empty_C':c.update(A=n//2,B=n//2,AB=n-n//2)
    else:raise ValueError(kind)
    return c

def oracle(sets,mode):
    a,b,c=(set(sets[k]) for k in 'ABC')
    if mode=='intersection':return a&b&c
    if mode=='difference':return (a&b)-c
    raise ValueError(mode)
