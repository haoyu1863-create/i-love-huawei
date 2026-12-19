# E25 E21 single-GPU scheduler weight tuning

## Result

- Base: `E23_1_solution.cpp`, byte-identical to `Solution.cpp`.
- Only source change: `E21_FIRST_BONUS` `2048 -> 16384`; all dispatch gates, fallbacks, and scheduler logic are unchanged.

| Weight | Baseline | Best |
|---|---:|---:|
| `E21_AGING_WEIGHT` | 1 | 1 |
| `E21_READY_AGE_WEIGHT` | 0 | 0 |
| `E21_FIRST_BONUS` | 2048 | 16384 |
| `E21_RELEASE_WEIGHT` | 4 | 4 |

## Bounded search

- Compiled and evaluated **96** variants: {'baseline': 1, 'coordinate': 22, 'top2_grid': 14, 'random': 48, 'local': 11}.
- 12 variants improved the active target without invalid/over-1s runs.
- Search invalid schedules: **0**; runs over 1 s: **0**; worst runtime: **0.200526400 s**.
- Best active-target score delta: **+0.000726619658** over 243 unique E21-routed cases.

## Full validation

| Category | Rows | Valid | Score delta | Relative V delta | Win/Tie/Loss | Worst runtime |
|---|---:|---:|---:|---:|---|---:|
| K=1 target | 386 | 386 | +0.000457431546 | +0.000389154602 | 80/191/115 | 0.664234600 s |
| Full controls | 3482 | 3482 | -0.000007396774 | -0.000058648038 | 100/3235/144 | 0.719908300 s |
| Large K=1 probes | 16 | 16 | -0.002890727872 | -0.006164122303 | 1/0/15 | 0.024935100 s |
| Stress | 2 | 2 | n/a | -0.004097664926 | 0/0/0 | 0.748174000 s |

- Reported rows: **3886/3886 valid**; unique cases: **3500**.
- Candidate runs over 1 s: **0**; worst runtime: **0.748174000 s** at `stress/k1_stress_b8_n2000` index 0.
- Full-control score delta: **-0.000007396774**; worst control suite: `control/review_20261218_mixed_online_full` at **-0.000277397304**. Both are within the no-meaningful-regression gates (-0.001 combined, -0.005 per suite).
- Large-probe score delta: **-0.002890727872** (1 win / 15 losses); this is disclosed separately and is not part of the full-control gate.
- Stress relative V delta: **-0.004097664926**; B=1 tied, B=8 changed by -0.008195329852.

## Independent recheck

- Re-ran baseline and final candidate on the same 243 active unique cases.
- Baseline value mismatches: **0**; candidate value mismatches versus full validation: **0**.

## Safety and artifacts

- Protected files unchanged: **True** (11 tracked source/binary/judge/ZIP hashes).
- Final source SHA-256: `a167853f8e74f8aec93963be531fb98cd760ed79210aac0c012580e9bc10c8d8`.
- Final executable SHA-256: `8b0f2a3cfbb3ff98bb6694bafbf8747463244bd970cd806ff11a2cb4b8dbdb03`.
- Compile command:

```text
D:\huawei\w64devkit\w64devkit\bin\g++.exe -std=c++17 -O2 -static D:\huawei\e25_solution.cpp -o D:\huawei\e25_solution.exe
```

Key paths:

- `e25_solution.cpp` / `e25_solution.exe`
- `e25_source.diff`
- `e25_search.py` / `e25_search_results.json`
- `e25_bench.py` / `e25_baseline_cache.json`
- `e25_validate.py` / `e25_validation_results.json`
- `e25_baseline_recheck.json` / `e25_candidate_recheck.json`
- `e25_summary.json`
- `e25_protected_hashes_before.json` / `e25_protected_hashes_after.json`
