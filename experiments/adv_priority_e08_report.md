# E08 adaptive multi-metric scheduler

## Best variant

`adv_priority_e08_best.exe` is built from `adv_priority_e08.cpp` with the winning `b10` configuration as the source default.

Compile command:

```text
D:/huawei/w64devkit/w64devkit/bin/g++.exe -std=c++17 -O2 -static adv_priority_e08.cpp -o adv_priority_e08_best.exe
```

## Policy

- SRPT estimate: `max(critical_path, remaining_work / available_parallelism)`.
- Aging and first-launch starvation compensation.
- Memory-release-rate priority under memory pressure, plus EWMA GPU release rate.
- Task-coherent critical-path kernel priority: task order remains adaptive, while longer critical-path kernels are preferred within a task.
- Validity-safe early reservation release; admission uses `max(reserved, actual_memory)`.
- Original event-jump `fastForward` behavior and iteration cap are retained.
- Above 8,000 kernels, a lightweight E08 queue order avoids timeout regressions while retaining the metric terms.

## Benchmark results

Primary seed `20261218`:

| Suite | Cases | Valid | Average score | Minimum | Avg runtime | Max runtime |
|---|---:|---:|---:|---:|---:|---:|
| random_online | 301 | 301 | 1.027365 | 0.766744 | 0.0209 s | 0.0284 s |
| tree_online | 150 | 150 | 1.006548 | 0.839298 | 0.0230 s | 0.0315 s |

Fresh-seed confirmation, seed `20261219`:

| Suite | Cases | Valid | Average score | Avg runtime | Max runtime |
|---|---:|---:|---:|---:|---:|
| random_online | 1001 | 1001 | 1.023057 | 0.0212 s | 0.0279 s |
| tree_online | 300 | 300 | 1.008702 | 0.0223 s | 0.0257 s |

Official sample: 5/5 kernels, valid, `V = 13`.

Stress validation: 10/10 valid, including six 32,000-kernel multi-GPU cases, dense DAG, maximum-edge, online-spread, and long-duration inputs. Maximum observed runtime: `0.592811 s`.

## Artifacts

- Source: `D:/huawei/adv_priority_e08.cpp`
- Binary: `D:/huawei/adv_priority_e08_best.exe`
- Focused benchmark: `D:/huawei/adv_priority_e08_bench.py`
- Primary results: `D:/huawei/adv_priority_e08_final.json`
- Confirmation results: `D:/huawei/adv_priority_e08_confirmation_b10.json`
- Stress results: `D:/huawei/adv_priority_e08_stress.json`

## Protected-file observation

- `huawei_kernel_scheduler.zip` SHA-256 remained `e17ea1a950c1be518768a5552c78f11b9402c192b93d50d11dc95786b58c25fd`.
- This task did not write `Solution.cpp`. Its workspace SHA-256 changed externally during the concurrent session from `50dc08fdda4929c80ca6e7a94e9da432f77cf3f444a962d2645d22d27d9b24d1` to `d857929dd078347a50a47a4356a55f60c2253db2f3234a80f7bdd2c9ae1cb167`; it was left untouched.
