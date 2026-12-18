# E18 local cross-GPU branch parallelism benchmark

- Solver: `D:\huawei\e18_solution.exe`
- Reference: `D:\huawei\Solution.exe`
- Timeout: 0.95s per solver run
- Source: `D:\huawei\e18_solution.cpp`
- Results: `D:\huawei\e18_bench_results.json`

| Suite | Cases | Valid | Ref valid | Score/value delta avg | Wins | Ties | Losses | Solver max s | Ref max s |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| random_online | 300 | 300 | 300 | -0.008347287 | 2 | 276 | 22 | 0.021547 | 0.028125 |
| tree_online | 150 | 150 | 150 | -0.008092844 | 5 | 133 | 12 | 0.632825 | 0.680741 |
| tree_special | 300 | 300 | 300 | 0.009495105 | 19 | 267 | 14 | 0.722930 | 0.946513 |
| mixed_online | 250 | 250 | 250 | -0.002422289 | 10 | 229 | 11 | 0.668445 | 0.669016 |
| targeted_branch | 6 | 6 | 6 | 0.180941434 | 5 | 0 | 0 | 0.013835 | 0.019291 |

## Overall

```json
{
  "runs": 1006,
  "solver_valid": 1006,
  "solver_invalid": 0,
  "solver_only_invalid": 0,
  "shared_invalid": 0,
  "solver_timeouts": 0,
  "reference_timeouts": 0,
  "solver_runtime_max": 0.7229298999882303,
  "reference_runtime_max": 0.9465129999880446
}
```
