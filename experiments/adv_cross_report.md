# E07 online cross-GPU scheduler

## Build

```text
D:/huawei/w64devkit/w64devkit/bin/g++.exe -std=c++17 -O2 -static adv_cross_e07.cpp -o adv_cross_e07.exe
```

Compilation completed successfully.

## Validation

| Benchmark | Cases | Valid | Average score | Worst runtime |
|---|---:|---:|---:|---:|
| `random_online` | 301 | 301/301 | 1.0512614960 | 0.2854459 s |
| `tree_online` | 150 | 150/150 | 1.0769947325 | 0.0266553 s |
| `stress_k64.in` | 1 | valid | 1.9714200072 | 0.0765967 s |

The large stress case contains 2,000 tasks and 32,000 kernels. All 32,000 entries were emitted and validated. Its objective value was 134,820 versus baseline 4,717,286. The schedule split 133 tasks across GPUs, with up to 3 GPUs used by one task.

The official sample also passed with `V = 13`, matching the baseline.

## Result paths

- Source: `D:/huawei/adv_cross_e07.cpp`
- Binary: `D:/huawei/adv_cross_e07.exe`
- Advanced benchmark: `D:/huawei/adv_cross_advanced_result.json`
- Large stress result: `D:/huawei/adv_cross_stress_k64.json`
- Stress checker: `D:/huawei/adv_cross_stress_check.py`
