# Implementation and paper correspondence

This is an independent implementation. PUPSI was inspected solely as a model
for repository organization. No PUPSI protocol source is incorporated.

| Paper operation | Executed realization |
|---|---|
| Correlated OKVS original/refresh/aggregate | volePSI Baxos, GF(2^128), common public hash seed and capacity; randomized solve |
| PRG labels, correlation and canceling masks | cryptoTools AES PRNG; fresh OS seed each execution |
| bOPPRF membership shares | volePSI RsOpprfSender/Receiver; domain-separated query keys; independent alpha |
| bssPMT | RsOPPRF plus 128-bit GMW is-zero using real Silent OT triple generation |
| ROT | libOTe IKNP extension with real base OTs |
| Output | Only native role P1 writes selected identifiers |

`literal` materializes every (candidate, sender element) entry with bounded
memory chunks. Its total work remains quadratic. `bucketed` is an EXPLICIT
concrete refinement that must be incorporated into the paper's protocol:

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
   ROT and canceling masks use this SAME bin order. P1 privately maps final
   zero tests back to original input positions, ignoring dummy bins.

The branch topologies, zero-sharing expressions and designated output match
the manuscript. The original literal programming list and the bucketed
realization are not claimed to have identical costs or identical transcripts.
Hashing/encoding aborts and finite-field accidental equalities enter the
error budget. Padding makes all XORed OKVS vectors compatible even when input
sizes differ. Dummy collisions and 128-bit hash collisions are additional
negligible events, not logically impossible events.

No ideal cryptographic functionality calls or runtime cost estimates are used
inside these native executions. Plaintext set operations exist exclusively in
the independent harness AFTER the three role processes finish, to verify both
false positives and false negatives. This does not prove transcript privacy.

## Security scope

Research prototype; at most one static semi-honest corruption; no collusion.
Localhost TCP is unauthenticated. Remote use assumes authenticated confidential
pairwise channels, including P2/P3 mask-seed transfer. Their establishment and
TLS overhead are outside these local benchmarks. The correlated-OKVS joint
privacy and unintended-match properties remain construction-level proof
obligations. Library names and passing correctness tests do not discharge them.

Crypto uses OS entropy; dataset seeds only reproduce public synthetic inputs.
The pinned Baxos parallel randomized solver was adapted to derive independent
worker PRNGs before launching threads, avoiding concurrent mutation of one
PRNG pointer. The patch is retained verbatim in `scripts/adapt_dependencies.py`.
Development under a different binary fingerprint exposed malformed subsequent
ROT randomness; the final version is remeasured from scratch after this fix.
Field and computational parameter are 128 bits. Baxos/OPPRF/cuckoo internal
statistical setting is 40, as specified in the upstream implementation. An
overall statistical failure target requires combining all primitive and
encoding events; it is not automatically 2^-40 for the full execution.

## Cost accounting

Three concurrent processes execute on one machine. Each role records local
phase times, full protocol time including preprocessing and base OTs, actual
sent/received library traffic, and peak resident memory. The reported core
time is the maximum across roles; aggregate sent bytes count each transmission
once. Launch/connection and harness time are separate. No local run is called
LAN 10Gbps or WAN 200Mbps/96ms without actual traffic shaping and verification.

For statistical reporting, each trial is a fresh full execution with new crypto
randomness; dataset seed varies by repetition and is matched between modes.
The suite runs serially in deterministic shuffled order, without dropping
outliers. Five-run means, sample SDs, medians and Student-t 95% intervals are
descriptive; small-sample intervals depend on approximate normality. No
statistically unsupported superiority over published baselines is inferred.


## Independent-coordinate completion in the revised construction

The outer correlated OKVS now has base Baxos size plus one GF128 element.
`Okvs::column` hashes a dedicated domain, a fresh independent public salt
and the key; `decode` adds `column(key).gf128Mul(d.back())`. The base solve
encodes adjusted values and a zero final coordinate, followed by the fresh
uniform-fiber vector addition. Both original and refreshed vectors use this
same extension. See `UNIFORM_FIBER_PROOF.md` for the explicit rank bound,
random-oracle model, per-comparison versus total false-positive distinction,
and retained base primitive assumptions. Current evidence was freshly rerun.
