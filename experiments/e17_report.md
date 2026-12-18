# E17 tree-specific rolling scheduling

## Result

E17 was started from `D:/huawei/E14_2_solution.cpp` / `D:/huawei/Solution.cpp` (identical SHA-256 at inspection). Only `e17_*` files were created. `Solution.cpp`, `Solution.exe`, `judge.py`, the ZIP, and all `E14_2_*` files remained unchanged.

The final candidate is valid on all 899 benchmark-suite cases and all 22 valid stress probes. Four additional stress inputs fail identically in `Solution.exe` and E17; there are zero solver-only invalid results and zero candidate timeouts.

## Implementation

- Strict tree DAG detection requires `m == n - 1`, exactly one root, at most one parent per non-root, no self-loop, and full connectivity from the root.
- Computes per-node subtree work, duration-weighted height, subtree branch width, depth, and widest frontier level.
- Adds two rolling plan variants:
  - variant 8: largest subtree work, then height, branch width, duration;
  - variant 9: largest height, then subtree work, branch width, duration.
- Tree variants are used only when `N <= 16` and the tree is neither a chain nor a star (`maxBranchWidth >= 2`, root fanout `< n - 1`). This gate was selected after full-suite ablation: unrestricted tree variants caused score losses on large batches.
- Generic rolling and adaptive behavior is retained. The adaptive namespace, offline namespace, and `main` are byte-identical to E14.2.
- The E14.2 0.50s CPU rolling guard is retained. A 650ms internal wall deadline is added only for `N <= 16` and `N >= 35`; after it expires, remaining tasks use a cheap calendar-append candidate instead of continuing variant search. `N = 17..34` has no tree analysis and no internal deadline.

## Compile and unit validation

Compile command:

```text
D:/huawei/w64devkit/w64devkit/bin/g++.exe -std=c++17 -O2 -static e17_tree_solution.cpp -o e17_tree_solution.exe
```

Tree-metric unit checks passed for chain, star, binary, nonzero-root, single-node, extra-edge, duplicate-edge, self-loop, and disconnected-cycle inputs.

## Paired benchmark

Reference: `D:/huawei/Solution.exe`  
Candidate: `D:/huawei/e17_tree_solution.exe`  
Per-process benchmark cap: 0.95s; every candidate run completed below 1s.

| Suite | Cases | Candidate valid | Reference valid | Paired score delta | Wins / ties / losses | Candidate worst |
|---|---:|---:|---:|---:|---:|---:|
| tree_special | 300 | 300/300 | 299/300 | +0.0000946964 (+0.00947%) | 8 / 291 / 0 | 0.953631s |
| tree_online | 150 | 150/150 | 150/150 | +0.0000503103 (+0.00503%) | 4 / 146 / 0 | 0.677883s |
| tree_all_at_once | 149 | 149/149 | 149/149 | +0.0000021072 (+0.00021%) | 1 / 148 / 0 | 0.668928s |
| random_online control | 300 | 300/300 | 300/300 | 0.0000000000 | 0 / 300 / 0 | 0.026866s |

`tree_all_at_once` has 149 scored cases because the published baseline rejects one generated case. Its offline code is unchanged; the single one-unit difference is runtime-budget nondeterminism, not a tree-policy change.

The `tree_special` reference timeout is case 52; E17 completes it validly. The worst E17 case is `tree_special[280]`, materialized at `D:/huawei/e17_case280.in`. Repeated pure-solver runs measured 0.9457s, 0.9395s, and 0.5113s.

## Stress probes

26 probes were run. E17 is valid on 22/22 probes that are valid for the reference, with average value delta 0.0 and worst runtime 0.670904s.

Four shared-invalid inputs:

- `D:/huawei/e15_bad_random_online_44.in`
- `D:/huawei/e15_bad_random_online_131.in`
- `D:/huawei/e15_bad_random_online_216.in`
- `D:/huawei/e15_bad_mixed_online_236.in`

## Exact artifact paths

- Source: `D:/huawei/e17_tree_solution.cpp`
- Executable: `D:/huawei/e17_tree_solution.exe`
- Metric test source: `D:/huawei/e17_tree_metrics_test.cpp`
- Metric test executable: `D:/huawei/e17_tree_metrics_test.exe`
- Benchmark harness: `D:/huawei/e17_bench.py`
- Final cached-reference harness: `D:/huawei/e17_final_bench.py`
- Final machine-readable results: `D:/huawei/e17_final_results.json`
- Reference suite cache: `D:/huawei/e17_reference_full.json`
- Reference stress cache: `D:/huawei/e17_reference_stress.json`
- Protected-file hash record: `D:/huawei/e17_protected_before.json`
- Worst-case input: `D:/huawei/e17_case280.in`

SHA-256:

```text
e17_tree_solution.cpp  c5cfd51b685a5da186dc8333a40a032049d0e1808548c8cfa3a5b56e26d19c61
e17_tree_solution.exe  0f63098ecd6747f892b53fe36f473350c7115229dede30156af72be0570d0ab7
Solution.exe            ad55d902361e1c416c15a29c699820558ae13f1e6d77d11d19c4b14336c6b97f
```
