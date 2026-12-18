# E14 rolling scheduler report

## Variants

- **A1**: E12 plan set plus exact conflict recovery. After a conflict, the search tests only event-alignment starts and the integer immediately after an alignment; feasibility cannot change between those boundaries.
- **A2**: E12 conflict jump plus per-DAG plans at concurrency limits `{1,2,4,...,B}`. Equal-objective placements are ranked by current GPU concurrency load and memory pressure.
- **A3 / E14**: A1 + A2.

## Standard suites

| Suite | Solver | Cases | Valid | Scored | Avg score | Δ vs E12 | Worst s |
|---|---|---:|---:|---:|---:|---:|---:|
| random_online | E12 | 301 | 301 | 301 | 1.069419 | 0.000000 | 0.033306 |
| random_online | A1 | 301 | 301 | 301 | 1.080647 | 0.011228 | 0.305780 |
| random_online | A2 | 301 | 301 | 301 | 1.076874 | 0.007455 | 0.284188 |
| random_online | A3 (E14) | 301 | 301 | 301 | 1.085931 | 0.016512 | 0.288907 |
| tree_online | E12 | 150 | 150 | 150 | 1.162270 | 0.000000 | 0.055660 |
| tree_online | A1 | 150 | 150 | 150 | 1.178020 | 0.015750 | 0.416014 |
| tree_online | A2 | 150 | 150 | 150 | 1.190927 | 0.028657 | 0.092822 |
| tree_online | A3 (E14) | 150 | 150 | 150 | 1.191636 | 0.029366 | 0.427302 |
| online_patterns | E12 | 180 | 179 | 178 | 1.234499 | 0.000000 | 0.072421 |
| online_patterns | A1 | 180 | 179 | 178 | 1.253369 | 0.018869 | 0.397279 |
| online_patterns | A2 | 180 | 179 | 178 | 1.265147 | 0.030648 | 0.138346 |
| online_patterns | A3 (E14) | 180 | 179 | 178 | 1.269882 | 0.035383 | 0.444585 |

## Fresh seeds pooled (1401 and 2701)

Random and pattern suites use the listed seed; tree suites use `seed + 3`.

| Suite | Solver | Cases | Valid | Scored | Avg score | Δ vs E12 | Worst s |
|---|---|---:|---:|---:|---:|---:|---:|
| random_online | E12 | 602 | 602 | 602 | 1.070613 | 0.000000 | 0.049206 |
| random_online | A1 | 602 | 602 | 602 | 1.083103 | 0.012490 | 0.048274 |
| random_online | A2 | 602 | 602 | 602 | 1.081131 | 0.010518 | 0.037374 |
| random_online | A3 (E14) | 602 | 602 | 602 | 1.087230 | 0.016617 | 0.048086 |
| tree_online | E12 | 300 | 300 | 300 | 1.169203 | 0.000000 | 0.052765 |
| tree_online | A1 | 300 | 300 | 300 | 1.188625 | 0.019422 | 0.345659 |
| tree_online | A2 | 300 | 300 | 300 | 1.198185 | 0.028982 | 0.110650 |
| tree_online | A3 (E14) | 300 | 300 | 300 | 1.199369 | 0.030166 | 0.338547 |
| online_patterns | E12 | 360 | 359 | 351 | 1.224285 | 0.000000 | 0.074683 |
| online_patterns | A1 | 360 | 359 | 351 | 1.243305 | 0.019020 | 0.748618 |
| online_patterns | A2 | 360 | 359 | 351 | 1.259764 | 0.035480 | 0.177992 |
| online_patterns | A3 (E14) | 360 | 359 | 351 | 1.259987 | 0.035702 | 0.956811 |

## Overall validity and runtime

| Solver | Cases | Valid | Invalid | Scored | Avg score | Δ vs E12 | Worst s |
|---|---:|---:|---:|---:|---:|---:|---:|
| E12 | 1893 | 1891 | 2 | 1882 | 1.137604 | 0.000000 | 0.074683 |
| A1 | 1893 | 1891 | 2 | 1882 | 1.153078 | 0.015474 | 0.748618 |
| A2 | 1893 | 1891 | 2 | 1882 | 1.158580 | 0.020976 | 0.284188 |
| A3 (E14) | 1893 | 1891 | 2 | 1882 | 1.162714 | 0.025111 | 0.956811 |

Every measured run was below the 1.000 s benchmark timeout. The overall worst was A3 at 0.956811 s.

## A1 completeness check

- Integer brute-force oracle: **50000 / 50000** calendars matched.
- Earlier valid starts than E12: **2587**.
- Correctly impossible queries: **14726**.
- Maximum brute-force starts checked in one query: **120**.

## Validity notes

The same two cases are invalid for E12, A1, A2, and A3:

- `online_patterns[115]`: 6 tasks, K=1, B=3; 57/81 entries emitted.
- `online_patterns_s1401[125]`: 20 tasks, K=1, B=2; 130/259 entries emitted.

Both bypass `rolling` through the unchanged E12 dispatch `K == 1 && (B == 2 || B == 3) -> adaptive_main`; no E14 rolling schedule was invalid. The published Python baseline also failed on 11 pattern cases, so those cases were validated but not scored.

## Protected files

- `Solution.cpp`: unchanged (`c5fb9aef2946e074ab685c2291d9a9466818e62933e56642335cb249eab73460`).
- `judge.py`: unchanged (`33a92c4ca14b56b37425dc74d4211b8fc36db3cd20683b34a0ffab3bd2697fae`).
- `Solution.exe`: unchanged (`f3c04858ac7e7cc6868982b244cd2d2b891e5cd922abecc19cfc2e49e78d43e9`).

## Build

```text
D:/huawei/w64devkit/w64devkit/bin/g++.exe -std=c++17 -O2 -static -DE14_A1=1 -DE14_A2=0 e14_solution.cpp -o e14_a1.exe
D:/huawei/w64devkit/w64devkit/bin/g++.exe -std=c++17 -O2 -static -DE14_A1=0 -DE14_A2=1 e14_solution.cpp -o e14_a2.exe
D:/huawei/w64devkit/w64devkit/bin/g++.exe -std=c++17 -O2 -static -DE14_A1=1 -DE14_A2=1 e14_solution.cpp -o e14_a3.exe
```

## Paths

- Source: `D:/huawei/e14_solution.cpp`
- Binaries: `D:/huawei/e14_a1.exe`, `D:/huawei/e14_a2.exe`, `D:/huawei/e14_a3.exe`
- Benchmark runner: `D:/huawei/e14_bench.py`
- Full results: `D:/huawei/e14_benchmark_results.json`
- Summary: `D:/huawei/e14_summary.json`
- A1 oracle: `D:/huawei/e14_a1_test.cpp`, `D:/huawei/e14_a1_test.json`
- Invalid-case details: `D:/huawei/e14_invalid_cases.json`
- Protected hashes: `D:/huawei/e14_protected_hashes.json`
