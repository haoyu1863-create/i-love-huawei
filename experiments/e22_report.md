# E22 small online multi-GPU beam search

## Scope and implementation

- Base: `E21_1_solution.cpp` (SHA-256 `bfe74e8bff127b72cccf2f5fd207d6cc66cff579ff5a5ec23fcf1cf1fefa5140`). `Solution.cpp` had the same hash and was not modified.
- Candidate: `e22_solution.cpp` / `e22_solution.exe`.
- Gate: online input, `N <= 12`, `2 <= K <= 6`, `1 <= B <= 4`. All-at-once input still uses the existing offline path.
- E22 keeps the E21 rolling online prefix. After the final arrival it runs a task-level beam over admission order, GPU assignment, E14 concurrency limits, and E17 plan variants. The greedy rolling plan is retained and the refined plan is used only when its exact objective is no worse.
- E12 memory checks reuse `rolling::makePlan`, `earliestProfileFit`, and the same event-calendar code. The E17 rolling deadline remains 650 ms; E22 has a separate 700 ms total wall-clock guard and falls back to the greedy plan on expiry.
- No protected source, ZIP, judge, or other-agent files were edited.

Compile command (succeeded):

```text
D:/huawei/w64devkit/w64devkit/bin/g++.exe -std=c++17 -O2 -static e22_solution.cpp -o e22_solution.exe
```

## Results versus current `Solution.exe`

All runtimes below are wall-clock subprocess times with a 1.0 s timeout. Validity includes `judge.validate` plus an explicit check that no task was emitted before its arrival time.

| Suite | Runs | Valid | Avg score delta vs current | Win/Tie/Loss | Worst candidate runtime |
|---|---:|---:|---:|---:|---:|
| Targeted small-N multi-GPU | 454 | 454 | +0.011505 | 132 / 322 / 0 | 0.723294 s |
| Full random/tree/mixed controls | 3,482 | 3,482 | +0.001459 | 145 / 3,304 / 30 | 0.721978 s |
| Stress | 23 | 23 | n/a | n/a | 0.662918 s |
| Combined | 3,959 | 3,959 | n/a | n/a | **0.723294 s** |

No candidate run exceeded 1.0 s. The 30 control losses were all outside the E22 gate and came from unchanged time-budgeted E17/E19/E21/offline paths; there were no losses inside the E22 gate. Three control cases had no published baseline value, so they were validity/runtime-checked but not score-scored; current and candidate values tied on all three.

### Targeted group deltas

| Group | Avg score delta |
|---|---:|
| random_small_multi | +0.011898 |
| tree_small_multi | +0.000184 |
| patterns_small_multi | +0.020727 |
| review_20261218_random_online_small_multi | +0.006502 |
| review_20261218_tree_online_small_multi | +0.007588 |
| review_20261218_mixed_online_small_multi | +0.030698 |
| review_20261219_random_online_small_multi | +0.008571 |
| review_20261219_tree_online_small_multi | +0.012518 |
| review_20261219_mixed_online_small_multi | +0.014944 |

### Improved formerly sub-baseline random cases

| Index | N/K/B | Current score | E22 score | Current V | E22 V |
|---:|---:|---:|---:|---:|---:|
| 24 | 7/3/2 | 0.935606 | 0.988636 | 281 | 267 |
| 47 | 7/3/2 | 0.989071 | 1.071038 | 185 | 170 |
| 70 | 2/3/3 | 0.965517 | 1.000000 | 90 | 87 |
| 137 | 5/4/2 | 0.904412 | 1.036765 | 149 | 131 |
| 199 | 6/2/2 | 0.995413 | 1.013761 | 219 | 215 |

## Artifacts

- `e22_solution.cpp`
- `e22_solution.exe`
- `e22_compare_bench.py`
- `e22_final_summary.json`
- `e22_target_results_final.json`
- `e22_control_results.json`
- `e22_review_control_results.json`
- `e22_stress_results_final.json`
- `e22_report.md`
