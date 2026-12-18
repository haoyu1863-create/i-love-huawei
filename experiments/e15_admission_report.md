# E15 waiting-task admission ordering report

## Result

**Best variant: `v3` — `sumDur / criticalPath / totalTensor / arrival` (all ascending).**

Binary: `D:/huawei/e15_admission_v3.exe`

After refreshing all `online_patterns` suites with the latest generator, `v3` was compared against E14/E13 on **1,049 valid online pairs**. It won **331**, tied **579**, and lost **139**. Mean paired objective delta was **-30.934223**, or **-1.060824%** relative to E14/E13. Negative delta means lower `V` and is better.

## Generator refresh

The latest generator files were used unchanged:

- `online_patterns.py` SHA-256: `9ae125dba8c122f2abdf21de3188e8bfb61382b50f9d8bbd4609682be7ad161c`
- `review_bench.py` SHA-256: `05a8540df5b456b3660066e98dc1e39284426227449ac019aba3151f58a9187a`

Only the three `online_patterns` suites required rerunning; random and tree suites use `analyze_case.py` and `tree_bench.py`, and `review_bench.py` is not used by this benchmark.

The latest cap guarantee holds: every generated task has `totalTensor <= max(cap)`. The latest uniqueness guard compares 2-tuples against a list of 3-tuples, so duplicate `(u,v)` pairs and some exact duplicate triples remain. The benchmark used the latest files as requested and recorded this in `D:/huawei/e15_admission_generator_check.json`.

Pre-refresh results are archived at `D:/huawei/e15_admission_benchmark_results_pre_generator_fix.json`.

## Variants

`criticalPath` is the maximum backward longest-path duration in the task DAG. `estimatedRemaining` is the lower bound `max(criticalPath, ceil(sumDur / B))`.

| Mode | Admission ordering |
|---|---|
| `v0` | `criticalPath` |
| `v1` | `estimatedRemaining / criticalPath` |
| `v2` | `criticalPath / sumDur / totalTensor / arrival` |
| `v3` | `sumDur / criticalPath / totalTensor / arrival` |
| `v4` | `criticalPath / totalTensor / sumDur / arrival` |
| `v5` | `totalTensor / criticalPath / sumDur / arrival` |
| `v6` | `arrival / criticalPath / sumDur / totalTensor` |
| `v7` | `criticalPath / arrival / sumDur / totalTensor` |

All keys are ascending. `arrival` ascending is the immutable oldest-first/age ordering, so it does not invalidate the dirty-sort optimization as wall-clock age would.

## Pooled paired results

Primary comparison uses valid online pairs only. Four all-at-once cases take the unchanged, time-budgeted offline path and are excluded from the primary pairing.

| Variant | Wins | Ties | Losses | Mean ΔV | Mean relative Δ |
|---|---:|---:|---:|---:|---:|
| `v0` criticalPath | 321 | 517 | 211 | -19.738799 | -0.761281% |
| `v1` estimatedRemaining/criticalPath | 352 | 531 | 166 | -26.556721 | -0.910925% |
| `v2` criticalPath/sumDur | 328 | 523 | 198 | -20.808389 | -0.793107% |
| **`v3` sumDur/criticalPath** | **331** | **579** | **139** | **-30.934223** | **-1.060824%** |
| `v4` criticalPath/totalTensor | 323 | 522 | 204 | -19.147760 | -0.757410% |
| `v5` totalTensor/criticalPath | 64 | 910 | 75 | +1.374643 | +0.031718% |
| `v6` arrival/criticalPath | 266 | 472 | 311 | +29.688275 | +0.454536% |
| `v7` criticalPath/arrival | 331 | 520 | 198 | -20.395615 | -0.799388% |

`v3` had the lowest mean relative delta and the best net record: 192 more wins than losses.

## Best variant by suite

| Suite | Cases | Wins | Ties | Losses | Mean relative Δ |
|---|---:|---:|---:|---:|---:|
| `random_online` | 301 | 47 | 233 | 19 | -0.539954% |
| `tree_online` | 150 | 57 | 66 | 27 | -1.221862% |
| `online_patterns` | 180 | 85 | 49 | 46 | -1.436337% |
| `random_online_s3107` | 101 | 13 | 84 | 3 | -0.492335% |
| `tree_online_s3107` | 50 | 22 | 22 | 6 | -1.440000% |
| `online_patterns_s3107` | 60 | 30 | 17 | 13 | -2.153847% |
| `random_online_s7411` | 101 | 12 | 77 | 11 | -0.292866% |
| `tree_online_s7411` | 50 | 25 | 19 | 6 | -1.882068% |
| `online_patterns_s7411` | 60 | 40 | 12 | 8 | -2.261406% |

Pooled `v3` results were:

- Standard suites: **189 / 348 / 92** win/tie/loss, **-0.959088%** mean relative delta.
- Fresh seeds: **142 / 231 / 47**, **-1.213187%**.

## Validity and runtime

- **1,053 cases per solver**; E14/E13 and every E15 variant were **1,053 valid / 0 invalid** after the generator refresh.
- **0 timeouts** at the 1.0 s limit.
- Best variant `v3`: average **0.084435 s**, worst **0.662986 s**.
- Worst runtime over every E15 variant and case: **0.778947 s** (`v6`), below 1 s.
- Focused pre-refresh validation was 82/82 valid for every solver; the refreshed full benchmark is the authoritative validity result.

No invalid-case details remain; `D:/huawei/e15_admission_invalid_case.json` records the empty invalid set.

## Implementation and preserved behavior

Source: `D:/huawei/e15_admission_solution.cpp`, copied from `D:/huawei/e14_e13_solution.cpp`.

- Added immutable `criticalPath`, `sumDur`, and `estimatedRemaining` fields to adaptive and rolling tasks.
- Added one shared compile-time lexicographic admission comparator selected by `E15_SORT_MODE`.
- Adaptive admission still sorts only under `waitingDirty`; arrivals are the only dirtying event.
- Rolling `replan` still sorts only when `sortPending` is true on arrivals; commit-driven replans preserve the existing order.
- E14 defaults `E14_A1=1` and `E14_A2=1` are unchanged. Multi-concurrency plan limits, earliest-profile-fit search, conflict jumps, and calendar logic are untouched.
- The offline path is unchanged.

Relevant source locations:

- Comparator and mode map: `D:/huawei/e15_admission_solution.cpp:56-98`
- Adaptive dirty sort: `D:/huawei/e15_admission_solution.cpp:220-228`
- Rolling task metrics: `D:/huawei/e15_admission_solution.cpp:412-418`, `:498-512`
- Rolling dirty sort: `D:/huawei/e15_admission_solution.cpp:828-834`

## Benchmark setup

- Standard suites: `random_online` 301 cases (generator seed `20261218`), `tree_online` 150 (seed `20261221`), `online_patterns` 180 (seed `20261218`, latest generator).
- Fresh seeds: `3107` and `7411`; each has 101 random, 50 tree, and 60 pattern cases. Tree uses `seed + 3`.
- Every case was run against `D:/huawei/e14_e13_solution.exe` and all eight E15 binaries with `judge.run_solver` and `judge.validate`.
- Primary paired metric: `(V_variant - V_e14) / V_e14` on cases where both outputs are valid and at least one task arrives after time zero.
- Best variant selection: lowest pooled mean relative delta.
- Pattern refresh runner: `D:/huawei/e15_admission_refresh_patterns.py`.

## Build

The required compiler and flags were used for every mode:

```text
for i in 0 1 2 3 4 5 6 7; do D:/huawei/w64devkit/w64devkit/bin/g++.exe -std=c++17 -O2 -static -DE15_SORT_MODE=$i e15_admission_solution.cpp -o e15_admission_v$i.exe; done
```

All eight builds completed without diagnostics.

## Exact artifact paths

- Source: `D:/huawei/e15_admission_solution.cpp`
- Binaries: `D:/huawei/e15_admission_v0.exe` through `D:/huawei/e15_admission_v7.exe`
- Best binary: `D:/huawei/e15_admission_v3.exe`
- Benchmark runner: `D:/huawei/e15_admission_bench.py`
- Pattern refresh runner: `D:/huawei/e15_admission_refresh_patterns.py`
- Full paired results: `D:/huawei/e15_admission_benchmark_results.json`
- Pre-refresh archive: `D:/huawei/e15_admission_benchmark_results_pre_generator_fix.json`
- Machine-readable summary: `D:/huawei/e15_admission_summary.json`
- Focused validation: `D:/huawei/e15_admission_validation.json`
- Invalid-case details: `D:/huawei/e15_admission_invalid_case.json`
- Generator checks: `D:/huawei/e15_admission_generator_check.json`
- Protected hashes before: `D:/huawei/e15_admission_protected_hashes.json`
- Protected hashes after: `D:/huawei/e15_admission_protected_hashes_after.json`
- Report: `D:/huawei/e15_admission_report.md`

`Solution.cpp`, `judge.py`, `e14_e13_solution.cpp`, and `e14_e13_solution.exe` retained their pre-run SHA-256 hashes. Only `e15_admission_*` files were created or updated.
