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

For unintended matches at b not in C, one additionally needs the augmented
row H_b outside span(H_C). A nonzero residual coefficient then leaves a uniform
field element, giving a 1/|F| pairwise equality probability. For b in C but not
equal to a tested a, the two decoding rows must be distinct. The union bound
over candidate/pivot pairs must add the probability of these rank/row failures;
ordinary OKVS correctness on programmed keys alone does not bound that event.
An instantiation-specific numerical bound on the augmented-row failure remains
to be established. Output tests and the accompanying exhaustive GF(2) toy
checks do not prove that bound or quantify cryptographic security.
