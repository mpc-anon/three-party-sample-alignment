# Three-party sample alignment

This research artifact implements the protocol in
*Privacy-Preserving Three-Party Sample Alignment for Vertical Federated Learning*.
Three native processes hold private sets A, B and C. Only P1 receives the
selected result: A∩B∩C or (A∩B)\C.

The repository layout follows the research-artifact organization of PUPSI.
The protocol implementation is independent and contains no PUPSI protocol
code. The cryptographic dependencies are public volePSI, libOTe and
cryptoTools sources, with versions and licenses retained in the artifact.

## Build and run

Use Docker Desktop with the Linux backend. Run these commands from the
repository root:

```powershell
docker build -t three-party-align:research .
New-Item -ItemType Directory -Force results | Out-Null
docker run --rm --mount "type=bind,source=$($PWD.Path)/results,target=/results" three-party-align:research -m alignbench.run --case partial --size 64 --mode intersection --output /results/demo-intersection
docker run --rm --mount "type=bind,source=$($PWD.Path)/results,target=/results" three-party-align:research -m alignbench.run --case partial --size 64 --mode difference --output /results/demo-difference
docker run --rm three-party-align:research -m unittest discover -s tests -v
```

Each run creates a new output directory containing the configuration,
source fingerprints, synthetic inputs, Venn-region counts, role logs and
metrics, P1's output and an independent correctness check. The runner refuses
to overwrite existing records.

To run the suite with repeated measurements:

```powershell
docker run --rm --mount "type=bind,source=$($PWD.Path)/results,target=/results" three-party-align:research -m alignbench.suite --output /results/local --repetitions 5
```

The default `bucketed` profile uses a private cuckoo layout. Each sender
programs three entries per element. Add `--backend literal` to execute the
logical reference listing, whose programming lists can be quadratic; use
modest input sizes for that profile. The profiles disclose the same result
but have different costs. See [implementation details](docs/IMPLEMENTATION.md)
and the [encoding and privacy argument](docs/UNIFORM_FIBER_PROOF.md).

## Recorded experiments

The artifact contains 100 supplementary executions: 40 controlled correctness
cases and 60 timing runs. Timing uses 256, 1024 and 4096 identifiers per party,
with five runs for each size, query and network setting. Every execution
returned the exact expected set. The records use the binary fingerprint in
`manifest.json`, including the independent-coordinate OKVS construction.

`evidence/lan` and `evidence/wan` contain per-run metrics and summaries with
means, sample SDs, medians and Student-t confidence intervals.
`evidence/network` contains traffic-control settings and measured RTTs.
[The scaling discussion](docs/SCALING.md) compares recorded entry counts and
sent bytes with the complexity formulas. `evidence/scaling-analysis.json`
contains the values derived from those records.

To repeat the recorded configurations:

```powershell
docker run --rm --mount "type=bind,source=$($PWD.Path)/results,target=/results" three-party-align:research -m alignbench.suite --output /results/correctness --correctness-only
docker run --rm --cap-add NET_ADMIN --entrypoint bash --mount "type=bind,source=$($PWD.Path)/results,target=/results" three-party-align:research scripts/network.sh lan -m alignbench.suite --output /results/lan --sizes 256 1024 4096 --repetitions 5 --skip-boundaries --skip-extra
docker run --rm --cap-add NET_ADMIN --entrypoint bash --mount "type=bind,source=$($PWD.Path)/results,target=/results" three-party-align:research scripts/network.sh wan -m alignbench.suite --output /results/wan --sizes 256 1024 4096 --repetitions 5 --skip-boundaries --skip-extra
```

The generator, public seeds and Venn-region counts reproduce the synthetic
identifier sets. Bulk identifier lists are omitted from the repository;
each local run retains its inputs and output for checking. Cryptographic
randomness comes from OS entropy and is independent of the dataset seed.

## Repository contents

| Directory | Contents |
|---|---|
| `native/` | Three-party protocol, correlated OKVS, bOPPRF, bssPMT, ROT and output recovery |
| `alignbench/` | Dataset generator, process runner, output checker and statistics |
| `tests/` | Input boundaries, native regressions and exhaustive small-field lemma checks |
| `scripts/` | Dependency adaptations and network setup |
| `vendor/` | Exact dependency source archives and upstream licenses |
| `docs/` | Implementation, assumptions, complexity and baseline reference configurations |
| `evidence/` | Published supplementary per-run metrics and summaries |
| `results/` | Local execution records, excluded from version control |

## Assumptions and interpretation

Native runs execute the cryptographic operations; they do not substitute
ideal oracles or runtime estimates. Python generates inputs, coordinates
the processes and checks outputs after the native protocol finishes.
Passing an output test does not establish privacy.

The analysis covers one static semi-honest corruption under the stated
base-encoding, abort, independent-oracle and subprotocol assumptions.
The local TCP transport is unauthenticated. Deployment requires confidential,
authenticated channels, whose establishment cost is outside these benchmarks.
The implementation is a research prototype and has not received an
independent security audit.

The manuscript presents comparison curves and a supplementary native study.
This repository provides the supplementary execution records, with exact
sizes, repetitions and full-execution timing. Published baseline reference
configurations and inspected source versions are listed in
[the baseline reference table](docs/BASELINE_CONFIGURATIONS.md).

Do not commit manuscript files, identifying author information, credentials
or secret keys. The authors have not selected a license for the independent
project code; dependencies retain their upstream licenses.
