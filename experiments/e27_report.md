# E27 Offline All-at-once Beam / Rolling-Horizon Tuning

## Result

Selected `e27_best.cpp` / `e27_best.exe`, baked with `e27_best_config.json`.

- Main suites: **451/451 valid**, **448 scored** (299 random all-at-once + 149 tree all-at-once), **0 invalid**, **0 runs > 1 s**, **0 below published baseline**, **0 losses versus current**.
- Fresh seed `20261220`: **451/451 valid**, **449 scored**, **0 invalid**, **0 runs > 1 s**, **0 below published baseline**, **0 losses versus current**.
- Large all-at-once stress: **7/7 valid**, **0 runs > 1 s**, all values tied current.
- Worst observed runtime: **0.871795500 s** (`e27_fresh_20261220.json`, `fresh_tree_all_at_once`, index 67).

The generated main suites contain 301 random and 150 tree cases. Two random cases and one tree case have no published baseline, hence the requested scored counts are 299 and 149; every generated case was still run and validated.

## Best configuration

| Knob | Value | Meaning |
|---|---:|---|
| `E27_BUDGET_MS` | 675 | Original neighborhood gets 675 ms instead of 650 ms, preserving the full current search plus margin. |
| `E27_EXTRA_MS` | 175 | Additional tuned neighborhood budget; final cap 850 ms. |
| `E27_HORIZON_MODE` | 4 | Event starts, `start - 1` boundaries, and 5% makespan grid. |
| `E27_PRIORITY_MODE` | 4 | Alternates parent-start-hint priority with standard priorities 0-7. |
| `E27_GPU_MODE` | 2 | GPU mode `(iteration + beam_index) % 11`. |
| `E27_JITTER_MODE` | 2 | Priority jitter in the 1%-21% range. |
| `E27_GPU_JITTER` | 0.005 | Small deterministic GPU-score perturbation. |
| `E27_PARENT_MODE` | 2 | Best beam parent every third iteration; otherwise `(iteration * 7) % beam_size`. |
| `E27_BEAM_DIVERSITY` | 1 | Keep structurally distinct equal-value schedules. |
| `E27_EQUAL_PER_VALUE` | 3 | At most three equal-value schedules in the tuned beam. |
| `E27_BEAM_WIDTH` | 24 | Tuned-phase beam width. |
| Task-subset destroy/replan | off | Implemented and screened, but lower score delta than the selected configuration. |

Iteration defaults are 10,000 extra rolling iterations, or 500 for `6000 < nodes <= 20000` with `K >= 8`. For `nodes > 4000`, the final deadline is capped at 800 ms. For `nodes > 20000`, the extra phase is disabled and the original 350 ms large-case budget is preserved.

## Main benchmark

| Suite | Scored | Current avg | Candidate avg | Score delta | W/T/L | Max runtime |
|---|---:|---:|---:|---:|---:|---:|
| random all-at-once | 299 | 1.237368343 | 1.238884607 | **+0.001516263** | 73/226/0 | 0.778641500 s |
| tree all-at-once | 149 | 1.403626931 | 1.404514345 | **+0.000887414** | 61/88/0 | 0.870624200 s |
| Combined | 448 | 1.292664168 | 1.293971283 | **+0.001307115** | 134/314/0 | 0.870624200 s |

Combined relative value improvement: **+0.002081836** average.

## Fresh seed `20261220`

| Suite | Scored | Current avg | Candidate avg | Score delta | W/T/L | Max runtime |
|---|---:|---:|---:|---:|---:|---:|
| fresh random all-at-once | 299 | 1.244422930 | 1.246132671 | **+0.001709741** | 92/207/0 | 0.733205800 s |
| fresh tree all-at-once | 150 | 1.408548063 | 1.409435132 | **+0.000887069** | 63/87/0 | 0.871795500 s |
| Combined | 449 | 1.299253153 | 1.300688059 | **+0.001434906** | 155/294/0 | 0.871795500 s |

Combined relative value improvement: **+0.002376661** average.

## Large stress probes

All probes were all-at-once and used exact judge validation.

| Probe | Nodes | Valid | Runtime | Value delta vs current |
|---|---:|---:|---:|---:|
| `dense_n10_k8_b16.in` | 5,000 | yes | 0.824564200 s | 0 |
| `dense_200_64_128.in` | 32,000 | yes | 0.217791400 s | 0 |
| `roll_opt_dense_200_2_64.in` | 32,000 | yes | 0.163993800 s | 0 |
| `roll_opt_dense_100_8_16.in` | 30,000 | yes | 0.220356600 s | 0 |
| `rollperf_n2000_k64.in` | 32,000 | yes | 0.233065800 s | 0 |
| `rollperf_n2000_k8.in` | 32,000 | yes | 0.231623700 s | 0 |
| `stress_k64.in` | 32,000 | yes | 0.141819600 s | 0 |

## Safety and isolation

- Started from `E23_1_solution.cpp`; it is byte-identical to `Solution.cpp`.
- `validateSchedule` is byte-identical to the base implementation.
- `conservativeSchedule`, `baselineLikeSchedule`, and `serialSchedule` are byte-identical to the base implementations.
- Every candidate is exact-validated before it can replace the incumbent.
- The original rolling neighborhood runs first; the tuned phase can only improve the incumbent.
- Protected files were hashed before and after and remained unchanged: `Solution.cpp`, `E23_1_solution.cpp`, both executables, `judge.py`, the ZIP, and sampled `E26_*` files.
- Only `e27_*` files were created.

Compile command used:

```text
D:/huawei/w64devkit/w64devkit/bin/g++.exe -std=c++17 -O2 -static D:/huawei/e27_best.cpp -o D:/huawei/e27_best.exe
```

## Artifacts

- Best solver: `e27_best.cpp`, `e27_best.exe`
- Configuration: `e27_best_config.json`, `e27_best_manifest.json`
- Parameterized solver: `e27_tuned.cpp`, `e27_tuned.exe`
- Main results: `e27_full_benchmark.json`
- Fresh results: `e27_fresh_20261220.json`
- Stress results: `e27_stress_benchmark.json`
- Validation: `e27_validation.json`
- Screening: `e27_screen_report.json`, `e27_finalist_report.json`, `e27_combo_report.json`
- Harnesses: `e27_bench.py`, `e27_screen.py`, `e27_stress.py`, `e27_finalize.py`, `e27_validate.py`
