# E28 Online Rolling/Adaptive Selector

## Result

- Selected rule: depth **3**, min leaf **10**, safety margin **0.05**.
- Validation relative-value delta versus current: **+4.0155%** (mean relative value 0.95984517).
- Fresh benchmark: **1249/1249 valid**, **0 invalid**, **0 runs > 1 s**.
- Worst observed runtime: **0.823274600 s** ({'group': 'all_at_once_dense_n10_k8_b16.in', 'index': 6, 'strategy': 'candidate'}).
- Protected files unchanged: **True**; E27 algorithm bodies unchanged: **True**; E19/E21/E22/E23 order preserved: **True**.
- Fresh seeds: target **20261227**, controls **20261230**, stress **20261229**.

## Best rule

```text
if log_n <= 5.68643253006:
  CURRENT
else:
  if batch_tensor_over_sum_cap <= 2.20047345186:
    if cap_cv <= 0.987743946837:
      ROLLING
    else:
      ADAPTIVE
  else:
    if log_b <= 1.79248125036:
      ROLLING
    else:
      ADAPTIVE
```

Strategy `CURRENT` falls through to the original dispatch. `ROLLING` and `ADAPTIVE` call the existing E27 implementations. E28 is downstream of E19/E21/E22/E23 and only runs for online `K > 1`, `13 <= N <= 200` cases not captured by E19.

## Three-strategy dataset

| Split | Cases | Eligible | Current mean rel. | Rolling mean rel. | Adaptive mean rel. | Invalid | >1 s |
|---|---:|---:|---:|---:|---:|---:|---:|
| train | 360 | 360 | 1.00000000 | 1.09139378 | 1.33153633 | 0 | 0 |
| valid | 180 | 180 | 1.00000000 | 1.06432083 | 1.32736944 | 0 | 0 |

Lower relative value is better; current is normalized to 1. Features use only the first nonempty arrival batch, with preceding empty online records replayed unchanged.

## Fresh benchmark

| Group | Cases | Valid | Score delta vs current | W/T/L | Max runtime | >1 s |
|---|---:|---:|---:|---:|---:|---:|
| target_all | 360 | 360 | +5.9875% | 64/271/25 | 0.670455 s | 0 |
| target_n13_20 | 82 | 82 | +0.0000% | 0/82/0 | 0.642923 s | 0 |
| target_n21_50 | 95 | 95 | -0.2193% | 6/79/10 | 0.667612 s | 0 |
| target_n51_100 | 99 | 99 | +14.3936% | 44/43/12 | 0.670455 s | 0 |
| target_n101_200 | 84 | 84 | +8.9449% | 14/67/3 | 0.564625 s | 0 |
| target_current_rolling | 213 | 213 | +5.3850% | 30/168/15 | 0.667612 s | 0 |
| target_current_adaptive | 147 | 147 | +6.8606% | 34/103/10 | 0.670455 s | 0 |
| target_e28_eligible | 360 | 360 | +5.9875% | 64/271/25 | 0.670455 s | 0 |
| target_e19_gate | 0 | 0 | n/a | 0/0/0 | n/a | 0 |
| random_control | 301 | 301 | +0.0000% | 0/301/0 | 0.666895 s | 0 |
| tree_control | 150 | 150 | -0.0196% | 0/149/1 | 0.666163 s | 0 |
| mixed_control | 250 | 250 | -0.0124% | 3/239/8 | 0.666577 s | 0 |
| patterns_control | 180 | 180 | -0.0000% | 2/176/2 | 0.673845 s | 0 |
| stress | 8 | 8 | n/a | 0/0/0 | 0.823275 s | 0 |

## Control regression gate

Meaningful regression limit: **-0.0500%** average score delta per full control group.

| Control | Score delta vs current |
|---|---:|
| random_control | +0.0000% |
| tree_control | -0.0196% |
| mixed_control | -0.0124% |
| patterns_control | -0.0000% |

Control gate passed: **True**.

## Safety and artifacts

- Compile flags: `-std=c++17 -O2 -static`.
- Feature parity probe: max absolute difference 3.552713678800501e-15.
- Solver: `e28_selector.cpp`, `e28_rule.h`, `e28_selector.exe`.
- Diagnostic builds: `e28_current.exe`, `e28_forced_rolling.exe`, `e28_forced_adaptive.exe`.
- Data/training: `e28_dataset_train.jsonl`, `e28_dataset_valid.jsonl`, `e28_tree.json`, `e28_train.py`, `e28_fit_tree.py`.
- Benchmark/validation: `e28_benchmark.json`, `e28_validation.json`, `e28_bench.py`, `e28_validate.py`, `e28_manifest.json`.
