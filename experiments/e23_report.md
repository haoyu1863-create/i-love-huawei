# E23 small online single-GPU exact/beam portfolio

## Scope and safety

- Base: `Solution.cpp`, byte-identical to `E22_1_solution.cpp` (SHA-256 `f80c8d2a15d45520826ce2d07be9086efd6a26af1e785bf59f090dc42c31f765`).
- Candidate: `e23_solution.cpp` / `e23_solution.exe`.
- Dispatch: online `N <= 8`, `K = 1`, `B >= 4`. All-at-once input still uses the existing offline path; every other dispatch remains unchanged.
- E21 event-driven scheduling and all existing rolling/adaptive/offline paths are retained.
- The existing rolling plan remains the incumbent. E23 replaces it only when the complete objective `sum(C_i-A_i) + max(C_i) + max(min(S_v)-A_i)` is strictly lower; ties keep rolling.
- Search uses only arrived, uncommitted tasks. Previously emitted decisions stay in the committed calendar, and every emitted start remains greater than its output time.
- E12 memory semantics are reused unchanged through `rolling::makePlan`, `rolling::earliestProfileFit`, and `rolling::addPlanToCalendars`/event accounting.
- Total E23 wall-clock guard is 650 ms; the rolling guard is 600 ms. Search expiry, node limits, dense-input fast mode, and rolling fallback prevent overruns.

## Portfolio

1. Rolling replans after each arrival, preserving the online prefix.
2. For at most six pending tasks, branch-and-bound enumerates task order and every deduplicated E17 plan option, including per-DAG concurrency limits `{1,2,4,...,B}`.
3. If exact search cannot finish, the E22 beam is used when time remains; seven/eight-task pending sets go directly to beam.
4. The refined schedule is materialized only if its exact objective beats the rolling incumbent.

Compile command (succeeded without diagnostics):

```text
D:/huawei/w64devkit/w64devkit/bin/g++.exe -std=c++17 -O2 -static e23_solution.cpp -o e23_solution.exe
```

## Targeted K=1 small high-B results

Paired against the current `Solution.exe`, 1.0 s subprocess timeout. Validity includes `judge.validate` and an explicit no-output-before-arrival check.

| Suite | Cases | Valid | Avg score delta | Win/Tie/Loss | Worst E23 runtime |
|---|---:|---:|---:|---:|---:|
| random small K=1 high-B | 13 | 13 | +0.004246 | 3/10/0 | 0.033 s |
| tree small K=1 high-B | 5 | 5 | +0.015846 | 1/4/0 | 0.023 s |
| patterns small K=1 high-B | 1 | 1 | +0.000000 | 0/1/0 | 0.014 s |
| review 20261218 random | 11 | 11 | +0.003659 | 1/10/0 | 0.021 s |
| review 20261218 tree | 3 | 3 | +0.001433 | 1/2/0 | 0.050 s |
| review 20261218 mixed | 2 | 2 | +0.147727 | 1/1/0 | 0.015 s |
| review 20261219 random | 6 | 6 | +0.022754 | 3/3/0 | 0.436 s |
| review 20261219 tree | 4 | 4 | +0.000000 | 0/4/0 | 0.015 s |
| review 20261219 mixed | 4 | 4 | +0.006215 | 1/3/0 | 0.049 s |
| **Combined target** | **49** | **49** | **+0.012976** | **11/38/0** | **0.436 s** |

## Full random/tree/mixed controls

3,482/3,482 control cases valid. Score statistics use the 3,479 controls with a computable published baseline; the other three paired runs were valid and tied on V.

| Suite | Cases | Valid | Avg score delta | Win/Tie/Loss | Worst E23 runtime |
|---|---:|---:|---:|---:|---:|
| random online | 301 | 301 | +0.000409 | 5/296/0 | 0.664 s |
| tree online | 150 | 150 | +0.000621 | 2/147/1 | 0.720 s |
| online patterns | 180 | 180 | +0.000456 | 1/178/1 | 0.591 s |
| random all-at-once | 301 | 301 | +0.000000 | 0/299/0 | 0.393 s |
| tree all-at-once | 150 | 150 | +0.000002 | 1/147/1 | 0.671 s |
| review 20261218 random | 700 | 700 | +0.000090 | 8/685/7 | 0.716 s |
| review 20261218 tree | 250 | 250 | -0.000082 | 3/244/3 | 0.639 s |
| review 20261218 mixed | 250 | 250 | +0.001327 | 2/248/0 | 0.669 s |
| review 20261219 random | 700 | 700 | +0.000044 | 10/679/11 | 0.675 s |
| review 20261219 tree | 250 | 250 | +0.000004 | 1/248/1 | 0.621 s |
| review 20261219 mixed | 250 | 250 | +0.000182 | 3/246/1 | 0.667 s |
| **Combined control** | **3,482** | **3,482** | **+0.000216** | **36/3,417/26** | **0.720 s** |

All 26 losses are outside the E23 dispatch gate and come from unchanged time-budgeted E17/E19/E21/offline paths. Repeating those 26 cases three times produced 78/78 valid paired reruns: 17 candidate-worse, 13 candidate-better, and 48 ties. Thirteen cases varied between runs for the current binary and thirteen for the candidate binary (seven overlapped), confirming deadline nondeterminism rather than an E23 semantic change. Across all 136 non-stress cases inside the E23 gate, E23 was 31 wins / 105 ties / 0 losses, average score delta +0.011598.

## Stress results

58/58 stress cases valid; no candidate run exceeded 1.0 s. Stress includes the existing 2,000-task K=1 case, existing K=1 stress inputs, exact-search-heavy 6x12/6x30 bursts, dense 6x120 DAGs, 6x240 final bursts, and spread arrivals.

| Suite | Cases | Valid | Avg relative V delta | Worst E23 runtime |
|---|---:|---:|---:|---:|
| Existing large K=1 stress | 6 | 6 | +0.000000 | 0.677 s |
| Exact-search-heavy 6x12, B=8 | 20 | 20 | +0.070913 | 0.667 s |
| Exact-search-heavy 6x30, B=4/16 | 12 | 12 | +0.049031 | 0.669 s |
| Dense 6x120, B=8 | 6 | 6 | +0.000000 | 0.015 s |
| Final-burst 6x240, B=4/8 | 6 | 6 | +0.000000 | 0.016 s |
| Spread-arrival 6x40, B=8 | 8 | 8 | +0.039908 | 0.666 s |
| **Combined stress** | **58** | **58** | **+0.040102** | **0.677 s** |

## Overall validation

- 3,589/3,589 paired target/control/stress runs valid; 0 invalid.
- 0 candidate runs exceeded 1.0 s.
- Worst candidate wall-clock runtime: **0.720461 s**, `control/tree_online_full` index 61 (`N=10`, `K=3`, `B=1`, 208 kernels); current was 0.720923 s and V tied at 4243.
- Worst in-gate candidate runtime: **0.669093 s**; worst targeted-suite runtime: **0.436371 s**.
- Official sample: valid, `V=15`.
- Protected-file SHA-256 values for `Solution.cpp`, `Solution.exe`, `E22_1_solution.cpp`, `E22_1_solution.exe`, `judge.py`, and `huawei_kernel_scheduler.zip` are unchanged.

## Artifacts

- `e23_solution.cpp`
- `e23_solution.exe`
- `e23_portfolio_bench.py`
- `e23_target_benchmark.json`
- `e23_stress_benchmark.json`
- `e23_benchmark_results.json`
- `e23_benchmark_summary.json`
- `e23_control_loss_recheck.json`
- `e23_source.diff`
- `e23_protected_hashes.json`
- `e23_protected_hashes_after.json`
- `e23_report.md`
