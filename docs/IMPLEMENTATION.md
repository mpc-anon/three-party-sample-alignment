# Implementation and paper correspondence

This is an independent implementation. PUPSI was inspected solely as a model
for repository organization. No PUPSI protocol source is incorporated.

| Paper operation | Executed realization |
|---|---|
| Correlated OKVS original/refresh/aggregate | volePSI Baxos base plus an independent GF128 coordinate; common public base seed, coordinate salt and capacity; explicit uniform-fiber wrapper |
| PRG labels, correlation and canceling masks | cryptoTools AES PRNG; fresh OS seed each execution |
| bOPPRF membership shares | volePSI RsOpprfSender/Receiver; domain-separated query keys; independent alpha |
| bssPMT | RsOPPRF plus 128-bit GMW is-zero using real Silent OT triple generation |
| ROT | libOTe IKNP extension with real base OTs |
| Output | Only native role P1 writes selected identifiers |

`literal` materializes every (candidate, sender element) entry with bounded
memory chunks. Its total work remains quadratic. `bucketed` uses the concrete
construction in Section 5.3 of the manuscript:

1. P1 cuckoo-hashes candidates (labels for intersection; identifiers for
   difference) into library SSP40, three-hash, stashless bins. Seed is public;
   mapping stays local. An insertion failure aborts; it is never ignored.
2. A sender places each input at all three candidate locations. Keys include
   `(domain, bin, hash-function-index, identifier)` so repeated locations still
   create distinct keys. There are exactly 3n sender entries, independent of
   data overlaps, including repeated hash locations. An empty set uses one
   unreachable dummy namespace entry to accommodate the library interface.
3. One OPPRF privately evaluates every bin query. Real queries select the
   matching hash index; empty bins use random dummies. An independent alpha
   is sampled per bin. No intermediate membership result is disclosed.
4. In difference, both membership branches, secret membership-bit conversion,
   ROT and canceling masks use this same bin order. P1 privately maps final
   zero tests back to original input positions, ignoring dummy bins.

Both profiles implement the manuscript's roles, zero-sharing expressions and
designated output. Their programming lists, costs and transcripts differ.
Hashing/encoding aborts and finite-field accidental equalities enter the
error budget. Padding makes all XORed OKVS vectors compatible even when input
sizes differ. Dummy collisions and 128-bit hash collisions are additional
negligible events, not logically impossible events.

The native roles execute the cryptographic operations. After they finish, an
independent Python harness compares the output with plaintext set operations
and counts false positives and false negatives. The harness is outside the
protocol and checks output correctness, rather than transcript privacy.

## Security scope

Research prototype; at most one static semi-honest corruption; no collusion.
Localhost TCP is unauthenticated. Remote use assumes authenticated confidential
pairwise channels, including P2/P3 mask-seed transfer. Their establishment and
TLS overhead are outside these local benchmarks. The independent-coordinate and uniform-fiber lemmas state the correlated-view and matching arguments under the documented base-encoding, independent-oracle and primitive assumptions. Passing output tests is not treated as a proof of privacy.

Crypto uses OS entropy; dataset seeds only reproduce public synthetic inputs.
The pinned Baxos parallel randomized solver was adapted to derive independent
worker PRNGs before launching threads, avoiding concurrent mutation of one
PRNG pointer. The patch is retained verbatim in `scripts/adapt_dependencies.py`.
The published records use the binary fingerprint in `manifest.json`. Earlier
development records used a different binary and include a ROT-randomness
defect; they are not part of the published measurement set.
Field and computational parameter are 128 bits. Baxos/OPPRF/cuckoo internal
statistical setting is 40, as specified in the upstream implementation. An
overall statistical failure target requires combining all primitive and
encoding events; it is not automatically 2^-40 for the full execution.

## Cost accounting

Three concurrent processes execute on one machine. Each role records local
phase times, full protocol time including preprocessing and base OTs, actual
sent/received library traffic, and peak resident memory. The reported core
time is the maximum across roles; aggregate sent bytes count each transmission
once. Launch/connection and harness time are separate. The network records
include the applied traffic shaping and measured RTT for each setting.

For statistical reporting, each trial is a fresh full execution with new crypto
randomness; dataset seed varies by repetition and is matched between modes.
The suite runs serially in deterministic shuffled order, without dropping
outliers. Five-run means, sample SDs, medians and Student-t 95% intervals are
descriptive and assume approximate normality for the intervals. These runs
do not include matched baseline repetitions.


## Independent-coordinate encoding

The outer correlated OKVS has the base Baxos size plus one GF128 element.
`Okvs::column` hashes a dedicated domain, a fresh independent public salt
and the key; `decode` adds `column(key).gf128Mul(d.back())`. The base solve
encodes adjusted values and a zero final coordinate, followed by the fresh
uniform-fiber vector addition. Both original and refreshed vectors use this
same extension. See `UNIFORM_FIBER_PROOF.md` for the explicit rank bound,
random-oracle model, per-comparison versus total false-positive distinction,
and the base-primitive assumptions. The current evidence uses this encoder.


## Notation correspondence

The paper reserves rho(x) for `Okvs::column`; eta_j denotes an ideal
unprogrammed OPPRF value, not another implementation coordinate. Candidate
labels t_k correspond to `labels`; tau is used only for the baseline
corruption threshold. Paper branch shares r^B_{i,k} and r^{not C}_{i,k}
combine into the role vectors r1/r2/r3 before reconstruction masking.
V^B_k and V^{not C}_k are internal analytical sums, never separately
reconstructed to P1. beta denotes ROT words and e denotes XOR-shared bits.
L is the query count (the number of bins in the binned profile), and M
counts all programmed entries. Binning, the private mapping and the outer
independent coordinate use the same executed implementation as the current
100-run evidence. The documentation edits leave the executable source and
measurement records unchanged.

## Counts and measured costs

For balanced nonempty inputs, the binned intersection path programs 3n
entries, and the difference path programs 6n across its two branches.
[SCALING.md](SCALING.md) checks these counts against all 60 timing records
and relates the measured traffic and runtime to the complexity formulas.
Complete runtime includes preprocessing and base OT, so finite-range timing
ratios need not equal the growth ratio of the programming lists.
