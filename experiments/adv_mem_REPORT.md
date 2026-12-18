# E05-E06 memory-aware online scheduler report

## Deliverables

- Final source: `D:\huawei\adv_mem_v4.cpp`
- Final binary: `D:\huawei\adv_mem_v4.exe`
- Benchmark script: `D:\huawei\adv_mem_bench.py`
- Machine-readable results: `D:\huawei\adv_mem_final_bench.json`
- This report: `D:\huawei\adv_mem_REPORT.md`

Only `adv_mem_*` files were created. `Solution.cpp`, `huawei_kernel_scheduler.zip`, and other agents' files were not edited.

## Implementation

`adv_mem_v4.cpp` keeps the optimized rolling path for small/high-concurrency online cases and replaces the `adaptive` namespace with the E05-E06 scheduler:

- `makePlan` / `ensurePlans` build per-DAG list schedules and compute exact same-GPU tensor lifetimes. The initial reservation is the minimum safe plan peak, not the sum of all tensors.
- `Task.liveMem` and `GPU.actualMem` track exact live tensor memory. `releasedAtLaunch` preserves the judge's allocations-before-deallocations boundary.
- `bankerSafe` uses `totalTensor` as the maximum claim and the current peak/live reservation as the allocation. It sorts remaining needs and verifies a safe completion order before admission.
- A launch may grow a reservation only when the DAG's remaining banker need fits available memory; this preserves the safe state while allowing the online ready order to deviate from the peak plan.
- `processCompletions` releases exact input-tensor memory and reduces reservations after the launch boundary.
- `fastForward` remains event-driven and jumps to completion events after the final arrival.

Relevant source locations: `makePlan` at line 121, `ensurePlans` at line 212, `bankerSafe` at line 233, `admitTasks` at line 280, `processCompletions` at line 321, `launchReady` at line 371, and `fastForward` at line 420.

## Build

Command completed successfully with no compiler output:

```text
D:/huawei/w64devkit/w64devkit/bin/g++.exe -std=c++17 -O2 -static adv_mem_v4.cpp -o adv_mem_v4.exe
```

## Benchmark command

```text
python adv_mem_bench.py ./adv_mem_v4.exe --output adv_mem_final_bench.json --timeout 10
```

## Results

| Suite | Cases | Valid | Average score | Worst runtime |
|---|---:|---:|---:|---:|
| `random_online` | 301 | 301/301 | 1.0571429198 | 0.0521654000 s |
| `tree_online` | 150 | 150/150 | 1.1505436010 | 0.0478162000 s |
| Dense/long/large stress | 14 | 14/14 | n/a | 0.6177624000 s |

Overall reported validity: **465/465 cases valid**. Overall worst runtime: **0.6177624000 s**, below the 1 s platform limit on this machine.

Worst-runtime case: `D:\huawei\maxedges_1000_8.in`.

## Stress cases

| Input | Valid | Runtime (s) |
|---|---:|---:|
| `D:\huawei\dense_1_1_1.in` | yes | 0.0240906990 |
| `D:\huawei\dense_20_1_1.in` | yes | 0.0558892000 |
| `D:\huawei\dense_50_2_1.in` | yes | 0.1307196997 |
| `D:\huawei\dense_100_8_16.in` | yes | 0.1183626991 |
| `D:\huawei\dense_200_2_64.in` | yes | 0.1923571000 |
| `D:\huawei\dense_200_64_128.in` | yes | 0.1784375000 |
| `D:\huawei\dense_20_1_1_spread.in` | yes | 0.2386311000 |
| `D:\huawei\long_1_1.in` | yes | 0.1552284000 |
| `D:\huawei\long_20_1.in` | yes | 0.1234815996 |
| `D:\huawei\stress_k1.in` | yes | 0.3472659000 |
| `D:\huawei\stress_k64.in` | yes | 0.2019021000 |
| `D:\huawei\stress_spread.in` | yes | 0.0595743000 |
| `D:\huawei\maxedges_711_64.in` | yes | 0.4849161000 |
| `D:\huawei\maxedges_1000_8.in` | yes | 0.6177624000 |
