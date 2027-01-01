# Historical performance measurements
All figures are experimental project diagnostics on the known Intel hardware; times are milliseconds unless noted. They are not a claim of overall GL speed or game FPS.

| Experiment | Architecture | Before | After | Reduction |
|---|---|---:|---:|---:|
| R3 vs 0.6.4 Preview Release — 24,000 function-address lookups (median of 15 measurements) | x86 | 9.6465 | 7.1535 | 25.84% |
| Same lookup experiment | x64 | 5.0364 | 3.7579 | 25.39% |
| R3 vs 0.6.4 Preview Release — 160 shader operations | x86 | 20.0779 | 19.9883 | 0.45% |
| Same shader experiment | x64 | 27.2412 | 26.9919 | 0.92% |
| lookup112b — 24,000 mixed lookups (median of 9 samples) | x86 | 11.4861 | 7.2771 | 36.64% |
| Same mixed lookup experiment | x64 | 4.1992 | 3.0851 | 26.53% |
| clock138b — 60-frame diagnostic elapsed time | x86 | 2607.833 | 1825.315 | 30.01% |
| Same synchronization diagnostic | x64 | 2588.150 | 1814.607 | 29.89% |

Additional milestone: limits87a completed 36 uniform buffers of 65,536 bytes plus standalone arrays and rendering/query checks in 1.35 seconds; the previous isolate87a test timed out at 28 seconds during fragment compilation. Because the older attempt did not complete, it is not a measured equivalent end-to-end speedup.

clock138b replaced polling waits with DXGI event synchronization; glFinish waiting time decreased from approximately 829 ms to 26 ms, while the measured GPU metric stayed near 11.85 ms. Raw compare138.csv is included in the evidence directory. This isn't a real game FPS result.

These experiments used different versions, work mixes and baselines. Do not add or multiply their reductions or infer a universal speedup. The 145 and 154 snapshots are historical baselines; latest clean178b remains partially qualified.

## January 2027 counters and regression
- Shared buffer uploads (148): 15 to 12 in four sharing cases with 608 equal pixel comparisons; 7 to 3 uploads over eight draws. No timing claim.
- Attribute promotion (172): 25 / 55 / 75 copies became 5 / 5 / 5 (80% / 90.9% / 93.3% fewer copies), zero reads, 156 matching pixels. These are operation counts, not measured time or FPS.
- Important regression (178b): sampler2D float overload timed out at 28 seconds versus 11.6692 s on clean154a; under investigation. No overall speedup implied.
