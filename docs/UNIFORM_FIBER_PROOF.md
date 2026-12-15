# Correlated OKVS encoding and security conditions

Write G_x for the base Baxos row in F^m0. The correlated-reduction wrapper
uses H_x=(G_x,rho(x)) in F^(m0+1). rho is modeled as an independent random
oracle, separate from the base decoder. Its concrete implementation uses
cryptoTools RandomOracle (Blake2) with domain
`align-okvs-independent-column-v1`, an independently sampled public 128-bit
salt, and the 128-bit key. Outputs are 128-bit GF elements. A concrete hash
is not claimed to be information-theoretically random.

For a deterministic correct base encoder E0_X, define E_X(v)=(E0_X(v),0).
The implemented encoding is Z+E_X(v+H_X Z), with fresh uniform Z. For each
valid d and each w in F^N exactly one preimage is Z=d+E_X(v+w).
Thus encoding is uniform on the fiber; independent uniform values make
the whole vector uniform, conditional on full row rank and correct solving.
The code implements extended decoding with `gf128Mul`, adjusts the values
before the base solve, and verifies all programmed decodes.

## Pivot's complete joint view

For each fixed good public map, D1 is uniform and independent of D3.
Hence D2=D1+D3 is uniform independently of D3. Full row rank of G_C
implies full row rank of H_C. Uniform decoded values and fresh uniform-fiber
refresh make D3' uniform independently of D2. The pivot simulator samples
the joint pair (D2,D3'), computes its local refresh on B and all aggregates.
It includes local coins, both public seeds and the oracle in the view.
Bad maps and observable aborts are charged separately; public seeds are
not silently resampled conditional on input-dependent success.

## Independent-coordinate rank bound

Fix the N-row full-row-rank base matrix G_C and an off-key a. If G_a is outside
span(G_C), extension cannot make it dependent. Otherwise the coefficients
c such that G_a=c^T G_C are unique. Extended dependence requires
rho(a)=c^T rho(C), which has probability 1/|F| because the off-key oracle
value is independent uniform. Candidate/dummy key collisions are budgeted
separately. Distinct extended rows coincide with probability at most 1/|F|.
There is no assumption about N+1 base Baxos rows under unchanged parameters.

The equality residual at pivot b for candidate a is

    H_b D' - H_a D1 = (H_b-H_a) D1 + H_b (D3+D3').

For b!=a it is uniform when the rows differ. For b=a outside C it is
uniform when the augmented row is independent. In each case, charging the
exceptional event as well gives at most 2/|F| per false pair. Union bounding
at most nA*nB pairs and nA final zero tests gives

    error <= epsilon_base + epsilon_padding_hash_binning
             + (2*nA*nB+nA)/|F|

in the ideal-primitive/uniform-source/independent-oracle model. Concrete
primitive correctness errors and computational replacement terms are added
separately. At nA=nB=2^18 and |F|=2^128 the explicit term is below 2^-90;
this is one part of the total failure budget. Base rank, encoding and abort
conditions remain standard primitive requirements; SSP40 is not identified
with the whole-execution guarantee. Successful real matches are preserved
on successful executions. Accidental equality is a false-positive mechanism;
abort and true-match correctness are separate issues.

## Implementation and measurements

All roles use the extended vector length, encoding, decode and refresh.
Two salt transmissions and one extra field element per transmitted OKVS
vector are counted, as are all hashes and field products. The 100 supplementary
records use the binary fingerprint in `manifest.json`, which includes this
extended encoder. They are separate from measurements of an earlier wrapper. There are 10 passing
regression tests, including exhaustive GF(4) completion checks on 3120
base-matrix/query configurations. These small-field checks do not measure
concrete cryptographic failure probabilities or replace the proofs.

## Scope and literature

The complete protocol still requires secure OPPRF, bssPMT and ROT interfaces,
hidden-seed PRGs and authenticated confidential channels, with one static
semi-honest corruption. It does not establish malicious or collusion security.
The independent-coordinate refinement is derived here without a priority claim.

- Garimella et al. (CRYPTO 2021), Section 2.2, linear OKVS and uniform solutions:
  https://opencryptology.org/2021/883/versions/20210629T212138Z.pdf
- Raghuraman and Rindal (CCS 2022), structured rows and clustering:
  https://opencryptology.org/2022/320/versions/20220308T130022Z.pdf


The code also explicitly aborts on repeated pivot labels. On good maps,
D3' is uniform independently of the pivot refresh, so D' is uniform.
Full-row-rank H_B gives jointly uniform pivot labels. Their collision-abort
probability is at most nB*(nB-1)/(2*|F|), budgeted separately from a
false-positive output (the manuscript includes it in its hashing/bin budget).

## Party views and the simulation definition

For role i, the real view consists of its input Xi, random tape, public
setup information and ordered received transcript, including subprotocol
outputs. Its sent messages, derived local state and final output follow
from these data and the protocol. Public information includes parameters,
roles, mode, agreed sizes, independently sampled public seeds and bin
counts. The candidate-to-bin map stays private to P1. Observable aborts
are covered by the stated failure/simulation conditions; they do not
permit arbitrary input-dependent leakage.

For each admissible corruption set C of size at most one, there must be
one polynomial-time simulator Sim_C that works for every valid input
family. It receives the security parameter, the corrupted party's input,
public leakage and its prescribed output. P1 receives the selected set;
P2 and P3 receive no result. The quantifier order fixes the simulator
before the honest inputs are chosen. The construction's theorem retains
the encoding/rank, abort, random-oracle and subprotocol assumptions.
