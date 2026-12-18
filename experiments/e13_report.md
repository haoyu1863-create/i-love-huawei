# E13 adaptive/rolling admission optimization

## Scope

Created only `e13_*` artifacts. `Solution.cpp`, `judge.py`, ZIP files, and other agents' files were not modified.

## Implementation

Source: `D:/huawei/e13_solution.cpp` (copied from the current E12 `Solution.cpp`).

- Reused precomputed `Task::sumDur` in the adaptive waiting comparator instead of resumming `dur` on every comparison.
- Added `waitingDirty`; the adaptive waiting queue is sorted only when tasks arrive. Priority fields are immutable, so no other priority changes exist in the current policy.
- Cached `Task::minFeasibleMemory` (the task's admission memory requirement) and maintained `waitingMinMemory`.
- Added an O(K) rejection before sorting/scanning: if the largest free GPU memory is below the smallest waiting task requirement, admission returns immediately.
- Applied the same redundant-sort elimination to rolling `pending`: sort on arrivals, not on commitment-only replans. Compaction preserves the prior order.

Relevant locations: `e13_solution.cpp:62-64`, `e13_solution.cpp:103-106`, `e13_solution.cpp:121`, `e13_solution.cpp:152-206`, `e13_solution.cpp:331-332`, `e13_solution.cpp:678-684`, `e13_solution.cpp:764-769`.

## Build

```text
D:/huawei/w64devkit/w64devkit/bin/g++.exe -std=c++17 -O2 -static e13_solution.cpp -o e13_solution.exe
```

Build succeeded with no diagnostics.

## Requested 32,000-kernel stress

Input: `D:/huawei/e13_stress_n2000_k1_b1.in`

- N=2000, K=1, B=1, cap=16
- 16 nodes/task, duration 100/node, 15 unit-size chain edges/task
- 32,000 kernels total
- One task arrives per time step (0..1999), ensuring the adaptive path is exercised rather than the all-at-once offline path

| Binary | Runtime | Valid | Entries | V | Output SHA-256 |
|---|---:|---|---:|---:|---|
| `e13_baseline.exe` | 9.142510 s | yes | 32,000 | 3,205,997,402 | `525a695c664fa6394cbc6fa24073537e409c35e3638d0c447c37f41472ba1fe6` |
| `e13_solution.exe` | 0.076815 s | yes | 32,000 | 3,205,997,402 | `525a695c664fa6394cbc6fa24073537e409c35e3638d0c447c37f41472ba1fe6` |

Speedup: **119.02x**. Outputs are byte-for-byte identical (533,180 bytes).

Output files:

- `D:/huawei/e13_stress_baseline.out`
- `D:/huawei/e13_stress_e13.out`

## Correctness and consistency

- `e13_random_check.py`: **500/500 valid**, **500/500 byte-for-byte identical** to E12, 0 mismatches. The suite covers general randomized cases plus adaptive and rolling dispatch cases.
- `judge.py --solver e13_solution.exe --random 300`: **301/301 cases valid** (official + 300 random), 0 invalid.
- Existing stress probe list from `final_regression.py`: **18/18 valid**, **18/18 exact output matches** within each baseline/E13 paired run. E13 probe runtimes ranged from 0.039620 s to 0.678966 s.

Caveat: `stress_k16.in` uses the all-at-once offline path, which has a time budget; its output changed across repeated runs while each baseline/E13 pair remained identical. The E13 changes do not touch that path.

## Reproduction artifacts

- `D:/huawei/e13_generate_stress.py`
- `D:/huawei/e13_stress_bench.py`
- `D:/huawei/e13_random_check.py`
- `D:/huawei/e13_probe_check.py`
- `D:/huawei/e13_random_results.txt`
- `D:/huawei/e13_judge_random.txt`
- `D:/huawei/e13_probe_results.json`
- `D:/huawei/e13_results.json`
