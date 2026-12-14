# Programming counts and measured costs

The complexity analysis distinguishes receiver queries L from programmed
entries M. A literal membership list has M=n_A n_B, or n_A|T'| after the
intersection reduction. Chunking limits memory use but leaves this total
work quadratic.

The binned implementation has one private candidate per occupied cuckoo bin.
Each sender programs all three possible locations for every input element,
with the hash index included in each key. For balanced nonempty inputs,
intersection uses M=3n and difference uses M=3n+3n=6n. An empty sender set
uses one disjoint dummy entry. Both difference branches, GMW bits, ROT and
reconstruction use the same bin order.

## Check against the recorded runs

Every timing record contains `logical_program_entries` and actual sent bytes.
The following values agree across all five repetitions and both networks at
each size. Traffic counts every sent library byte once; KiB is 1,024 bytes.

| Inputs per party | Intersection entries | Difference entries | Intersection KiB | Difference KiB |
|---:|---:|---:|---:|---:|
| 256 | 768 | 1,536 | 351.56 | 786.60 |
| 1,024 | 3,072 | 6,144 | 470.04 | 1,048.32 |
| 4,096 | 12,288 | 24,576 | 924.28 | 2,111.54 |

The entry counts grow fourfold at each size step, matching the binned
construction. Between 1,024 and 4,096 inputs, the incremental traffic is
about 151 bytes per added identifier for intersection and 354 for difference.
Between 256 and 1,024, the corresponding values are about 158 and 349 bytes.
These increments agree with a linear variable component plus setup and
batching overhead over this range. They are descriptive measurements, rather
than estimates of an asymptotic constant.

## Why full runtime grows differently

At fixed security parameters, the primitive-cost formulas account for the
linear entry lists, OKVS work, per-bin GMW circuits and ROT. Each fresh run
also performs base OTs, generates correlations and synchronizes the roles.
WAN runs wait between dependent protocol messages. Those costs need not
grow in proportion to the input size over the measured range.

LAN means at the three sizes are 0.026, 0.026 and 0.042 seconds for
intersection, and 0.080, 0.147 and 0.406 seconds for difference. WAN
intersection means at the first two sizes remain close to 1.2 seconds.
Per-role phase records retain initialization and protocol-stage timings;
the reported core time is the maximum role time, not a sum across concurrent
roles. See the per-run records and mean/SD summaries in `evidence/lan` and
`evidence/wan`.

The counters check the implemented programming cost directly. The three
timed sizes describe runtime in the stated environment; they do not prove
an asymptotic runtime bound, validate the manuscript's separate large-input
curves or establish a speedup over matched baselines.

`evidence/scaling-analysis.json` contains the entry and byte values derived
from the existing 60 timing records. No execution record or original paper
coordinate was changed to produce this discussion.
