# Three-party sample alignment research artifact

An independent native implementation for the manuscript
*Privacy-Preserving Three-Party Sample Alignment for Vertical Federated Learning*.
Three processes hold A, B, C. Only P1 obtains A∩B∩C or (A∩B)\C.

The project follows a conventional research-artifact structure inspired by the
organization of PUPSI. **No PUPSI protocol code is used.** The cryptographic
dependencies are separately attributed public volePSI/libOTe/cryptoTools code.
No claim is made that the chosen libraries are globally fastest; native
VOLE/OKVS/OT implementations avoid Python cryptographic hot paths.

## Reproduce

Run from this repository root using Docker Desktop's Linux backend:

```powershell
docker build -t three-party-align:research .
New-Item -ItemType Directory -Force results | Out-Null
docker run --rm --mount "type=bind,source=$($PWD.Path)/results,target=/results" three-party-align:research -m alignbench.run --case partial --size 64 --mode intersection --output /results/demo-intersection
docker run --rm --mount "type=bind,source=$($PWD.Path)/results,target=/results" three-party-align:research -m alignbench.run --case partial --size 64 --mode difference --output /results/demo-difference
docker run --rm three-party-align:research -m unittest discover -s tests -v
```

Each output directory is new; existing records are never silently overwritten.
It contains synthetic inputs, seven-region counts, configuration and source
fingerprints, three role logs/metrics, P1's exact output, and oracle validation.
The suite verifies controlled overlaps and boundaries with both modes and
records repetitions, failures, means, SDs, medians and confidence intervals:

```powershell
docker run --rm --mount "type=bind,source=$($PWD.Path)/results,target=/results" three-party-align:research -m alignbench.suite --output /results/local --repetitions 5
```

For the literal protocol listing, add `--backend literal`; use small sizes.
The default `bucketed` profile is a documented concrete refinement rather
than a hidden claim of linear work for quadratic program lists. See
[implementation/paper correspondence](docs/IMPLEMENTATION.md) and the
[encoding/pivot argument](docs/UNIFORM_FIBER_PROOF.md).

## Layout

- `native/`: three roles, correlated OKVS, bOPPRF, bssPMT, ROT and reconstruction.
- `alignbench/`: deterministic input generation, role runner and statistics.
- `tests/`: Venn/oracle boundaries and exhaustive small-field lemma checks.
- `scripts/`: dependency adaptation and network configuration.
- `vendor/`: exact upstream dependency source archives with retained licenses.
- `docs/`: interfaces, accounting, proof conditions and remaining limitations.
- `evidence/`: selected actual raw runs and summaries once measured.
- `results/`: ignored local runs.

## Scope and interpretation

Real cryptographic operations are executed; there are no ideal-oracle or
analytical-runtime substitutions in native runs. This is a research prototype,
not an independently audited deployment. Correct output tests do not prove
privacy. The paper states the correlated-reduction completion bound and joint-view argument under the explicit base-encoding, independent-oracle and primitive conditions.
Network labels must refer to actual qdisc/ping records. Original lost-code
timing coordinates are not reproduced or adopted as new experimental evidence.
Published-baseline speedups require matched baseline implementations and are
not inferred merely by comparing two different papers' tables.

Original manuscript files, author identities, credentials and secret keys must
not be committed. No license for newly written project code is chosen on the
authors' behalf; third-party code retains its own licenses.

## Recorded revision evidence

The recorded supplementary study has 100 exact-output executions: 40 controlled
correctness cases and 60 repeated timing runs (256, 1024, 4096 inputs per party,
five runs per size/mode/network). `evidence/lan` and `evidence/wan` include each
individual result, mean/SD/median/t-based interval summaries, parameters and
input/output fingerprints. `evidence/network` records actual qdiscs and RTTs.
The supplementary experiment is distinct from the original paper's large-scale
figures. No old coordinate is relabeled as a new native measurement.

To repeat this supplementary study:

```powershell
docker run --rm --mount "type=bind,source=$($PWD.Path)/results,target=/results" three-party-align:research -m alignbench.suite --output /results/correctness --correctness-only
docker run --rm --cap-add NET_ADMIN --entrypoint bash --mount "type=bind,source=$($PWD.Path)/results,target=/results" three-party-align:research scripts/network.sh lan -m alignbench.suite --output /results/lan --sizes 256 1024 4096 --repetitions 5 --skip-boundaries --skip-extra
docker run --rm --cap-add NET_ADMIN --entrypoint bash --mount "type=bind,source=$($PWD.Path)/results,target=/results" three-party-align:research scripts/network.sh wan -m alignbench.suite --output /results/wan --sizes 256 1024 4096 --repetitions 5 --skip-boundaries --skip-extra
```

The generator plus recorded Venn counts/seeds regenerates synthetic input
lists; bulk lists are intentionally not committed. Local per-run logs and
outputs remain available in the execution output directory. The published
per-trial records and fingerprints permit inspecting the reported statistics;
regeneration/rerunning provides independent output verification.


The current 100 records use the revised independent-coordinate correlated
decoder. See `manifest.json` for its binary fingerprint and hash model.
All timings were rerun after that change. Earlier evidence versions remain
in repository history. The extra rank event is bounded in the independent
random-oracle model; base encoding/abort and primitive assumptions remain.

Baseline configuration references and inspected source versions are documented
in [docs/BASELINE_CONFIGURATIONS.md](docs/BASELINE_CONFIGURATIONS.md).
They are distinguished from the current implementation and retained plots.
