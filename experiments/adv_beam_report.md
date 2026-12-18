# E09-E10: Rolling-Horizon Beam Scheduler

## Artifacts

- Source: `D:/huawei/adv_beam_scheduler.cpp`
- Executable: `D:/huawei/adv_beam_scheduler.exe`
- Benchmark harness: `D:/huawei/adv_beam_bench.py`
- Machine-readable results: `D:/huawei/adv_beam_benchmark_results.json`
- Report: `D:/huawei/adv_beam_report.md`

Only `adv_beam_*` files were created. `Solution.cpp`, `huawei_kernel_scheduler.zip`, and other agents' files were not modified.

## Implementation

`adv_beam_scheduler.cpp` keeps the validated offline multi-start scheduler as an incumbent safety net and adds:

- Prefix-frozen rolling-horizon re-simulation: fix all kernel launches through a selected horizon, then reschedule the suffix under a new priority/GPU policy.
- A width-8 beam of validated incumbent schedules, with incumbent start-order and GPU hints.
- Up to 10,000 rolling-horizon/beam iterations, subject to a 700 ms steady-clock deadline (environment override is capped at 800 ms).
- Exact `validateSchedule` checks before accepting any improving candidate.
- Early exit when the critical-path lower bound is reached.

Compile command:

```text
D:/huawei/w64devkit/w64devkit/bin/g++.exe -std=c++17 -O2 -static adv_beam_scheduler.cpp -o adv_beam_scheduler.exe
```

## Benchmark

Command:

```text
python adv_beam_bench.py --solver ./adv_beam_scheduler.exe --references ./Solution.exe ./offline_agent.exe --output adv_beam_benchmark_results.json
```

The two reference executables produced identical objective values on every target case.

| Suite | Cases | Valid | Score avg | Reference avg | Score gain | Wins / ties / losses vs either ref | Runtime avg | Runtime max |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `all_at_once` | 300 | 300 | 1.219619 | 1.210125 | +0.009494 | 139 / 161 / 0 | 0.1256s | 0.4272s |
| `tree_all_at_once` | 149 | 149 | 1.398324 | 1.392124 | +0.006200 | 105 / 44 / 0 | 0.5529s | 0.7305s |
| Combined | 449 | 449 | 1.278922 | 1.270521 | +0.008401 | 244 / 205 / 0 | 0.2674s | 0.7305s |

Additional checks:

- 449/449 target schedules passed the exact dependency, memory-lifecycle, GPU-capacity, and concurrency validator.
- 0 schedules scored below the published baseline.
- 0 schedules had a worse objective value than `Solution.exe` or `offline_agent.exe`.
- Total objective-value improvement: 1,718 on `all_at_once`; 4,516 on `tree_all_at_once`.
- Official all-at-once smoke case: valid, `V = 12`.
- Forced `OFFLINE_AGENT_BUDGET_MS=1` smoke cases: all valid.
- Worst observed end-to-end runtime: 0.7305s, below the 1s requirement.
