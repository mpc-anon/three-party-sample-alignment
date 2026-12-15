# Baseline configuration references

This table gives configurations documented in the cited papers and official
artifacts. `BASELINE_CONFIGURATION_SOURCES.json` records the inspected source
versions. The table describes reference configurations and published timing
conventions. Supplementary native measurements are specified in the
execution records and the implementation documentation.

| Baseline | Documented configuration | Accounting / implementation reference |
|---|---|---|
| KMP+17 | Standard semi-honest table OPPRF; computational/statistical settings 128/40; 128-bit items; leader p-1 and clients min(t+1,p-1) threads, pairwise OPPRF single-threaded. | Sections 7 and 7.2 distinguish total and online time; base OTs offline; ten-trial means. Official C++14 artifact depends on Boost, Miracl, NTL, libOTe. |
| WYC24 | O-Ring / K-Star; VOLE OPRF, 3H-GCT about 1.3 expansion; computational/statistical settings 128/40; 128-bit items and 40+log2(n)-bit shares. | Section 6: one thread per party, ten-trial means. Official script takes p,t,log2(n),topology,network and has a separate t=1 O-Ring executable. NTL, xxHash and libOTe are listed by the artifact. |
| GLW+24 | BZS-MPSI: GF128 Baxos, weight 3, cluster 2^14; -la 40, -nt 1 defaults; IDs 0/1/2 for client/pivot/leader at p=3; disable cardinality/circuit/broadcast/malicious flags for standard set output. | frontend/perf.cpp times Mpsi_User::run after connections/input generation. -ts controls prescribed intersection, default floor(n/10). Official sources use volePSI/libOTe/cryptoTools/coproto. |
| Dong et al. | bOPPRF from VOLE/OKVS, bssPMT via GMW, SoftSpokenOT field bits 5; security settings 128/40; p-1 communication threads. | Section 7 / Appendix H: published online timing, triples offline; additive conjunction does not require unused OR-gate work. Field choice is functionality-dependent, not universally 128 bits. Uses libOTe, volePSI, cryptoTools and coproto. |

Here p is party count, n input size per party, t the corruption threshold.
The present alignment function has three parties, one static semi-honest
corruption, and set output to a designated leader. A source's total, online,
cardinality, augmented-model and broadcast profiles are not interchangeable.
Our supplementary timing includes fresh preprocessing and base OTs, with
exact measured sizes/repetitions stated in the evidence. Variant selection and accounting should follow the explicit source
settings listed above.

Sources:

- KMP+17: https://acmccs.github.io/papers/p1257-kolesnikovA.pdf
  and https://github.com/osu-crypto/MultipartyPSI
- WYC24: https://www.usenix.org/system/files/usenixsecurity24-wu-mingli.pdf
  and https://github.com/private-panda/oring
- GLW+24: https://github.com/orzcy/BZS-MPSI (frontend/perf.cpp, volePSI/Mpsi.cpp)
- Dong et al.: https://arxiv.org/html/2504.20050v1 (Section 7, Appendix H)

No third-party baseline protocol code is copied into this implementation.
