# Explicit encoding and pivot argument

Let the common linear decoder for a fixed key list X be the full-row-rank map
H_X: F^m -> F^r. Let E_X(v) be any deterministic correct encoding such that
H_X E_X(v)=v. Define

    Enc_X(v;Z) = Z + E_X(v + H_X Z),    Z uniform in F^m.

The native OKVS wrapper implements this expression using Baxos for E and H.
It adds one batch decode and a vector XOR to a deterministic Baxos solve.

For any d with H_X d=v and any w in F^r, exactly one preimage is
Z=d+E_X(v+w); it satisfies H_X Z=w and Enc_X(v;Z)=d. Every valid d thus has
exactly |F|^r preimages. Enc is uniform on the fiber H_X^-1(v). This counting
argument does not require assuming that a library's unspecified free-variable
randomization samples that fiber uniformly. XOR is field addition here.

With independent uniform values v, the whole vector Enc_X(v;Z) is uniform in
F^m, independent of X, conditional on compatible full-rank maps and success.
Random dummy padding values preserve this statement.

In the uniform-source hybrid, D1 is therefore uniform independently of A.
The initial mask D3 is independent uniform, so D2=D1+D3 is uniform and
independent of D3. For any fixed C, the full-row-rank H_C sends uniform D3 to
uniform values; independently randomized uniform-fiber refresh makes D3'
uniform in F^m. Since D2 is independent of (D3, refresh randomness),
(D2,D3') is a pair of independent uniform vectors, independent of A and C.
The pivot simulator can sample those two vectors, compute its own randomized
refresh on B, and derive the remaining local aggregates/labels. Real PRG
outputs replace uniform sources computationally when the relevant seeds are
hidden from the pivot. OPPRF sender privacy is a separate composition step.

**Conditions and residual scope.** This is a conditional linear-algebra result,
not an unconditional proof about all Baxos failure events. Full row rank,
correct deterministic solve, common map/length, independence of randomness,
and negligible/appropriately simulated abort behavior are required. Public
hash seeds are not silently resampled until success. Whole-system privacy
also requires the leader/ordinary-party and primitive compositions.

## Refined unintended-match argument

For candidate a and pivot key b, programmed-key recovery at b gives

    H_b D' - H_a D1 = (H_b - H_a) D1 + H_b (D3 + D3').

D1 is uniform independently of (D3,D3') in the uniform-source hybrid.
If b != a and H_b != H_a, the first term is uniform even after fixing
(D3,D3'), regardless of whether b is in C. If b=a is a false candidate,
then a is in (A intersection B) minus C. Only these self-pairs need the
additional condition H_a outside span(H_C), including padded constraints.
Given H_C D3, this condition leaves H_a D3 uniform. Fresh independent dummy
values and refresh coins do not depend on that remaining uniform value.
Thus the residual is uniform in both cases, with equality probability 1/|F|.

Let delta_j(theta) bound rank deficiency for a fixed list of j distinct keys
under the SAME decoder parameters theta, over the independent public seed.
For N padded C constraints, each self-pair augmented-row failure is bounded
by delta_(N+1)(theta). Their union has bound s*delta_(N+1)(theta), where
s=|(A intersection B) minus C|. Distinct tested-row collisions and deficient
programmed-key maps must also be budgeted. A rank bound for N programmed
rows does not automatically certify N+1 rows with unchanged parameters.
No numerical value for this augmented-rank bound is established here.
In particular, a binary independent-matrix bound cannot simply be applied
to the structured GF128 Baxos decoder.

The pivot lemma is a fixed-good-map distribution argument. It does not
condition or resample the public seed according to an input-dependent
success test. Bad-map and observable-abort events require explicit failure
bounds or simulation. Whole-protocol primitive composition remains separate.

## Literature basis

- Garimella et al., Oblivious Key-Value Stores and Amplification for Private
  Set Intersection (CRYPTO 2021), Section 2.2: linear decoding and uniform
  solution sampling. DOI: https://doi.org/10.1007/978-3-030-84245-1_14
  Readable version: https://opencryptology.org/2021/883/versions/20210629T212138Z.pdf
- Raghuraman and Rindal, Blazing Fast PSI from Improved OKVS and Subfield
  VOLE (CCS 2022): structured sparse/dense rows and clustering.
  DOI: https://doi.org/10.1145/3548606.3560658
  Early version (March 8, 2022), Sections 2-3:
  https://opencryptology.org/2022/320/versions/20220308T130022Z.pdf

These sources motivate the primitive conditions; they do not, by citation
alone, prove the complete correlated refresh transcript or a numerical
failure bound for this implementation's unchanged decoder parameters.
