# E21：K=1 在线专用调度报告

## 基线与隔离

- 从 `E20_1_solution.cpp` 复制出 `e21_solution.cpp`；`E20_1_solution.cpp` 与 `Solution.cpp` 的 SHA-256 均为 `6f032376b3341447a77471932ee21bfec21a33f4d4ac24e9f6fcc8f4f9d67806`。
- 未修改 `Solution.cpp`、ZIP、`judge.py`、`E20_*` 或其他代理文件。
- 当前对照二进制 `Solution.exe` SHA-256：`74a4313c2209cf704346da13c9720fe37a5c518dbb5ecccfc57738b79e62555f`，未修改。
- 最终 `e21_solution.cpp` SHA-256：`bfe74e8bff127b72cccf2f5fd207d6cc66cff579ff5a5ec23fcf1cf1fefa5140`。
- 最终 `e21_solution.exe` SHA-256：`302ebe2aee88c37082bb0539b6211f1d9c985d9d9f9b516ddadff1019663af0c`。

## 实现

新增独立 `e21` 命名空间，仅在在线且 `K=1、B=1..8` 时优先分流：

- 事件驱动就绪队列，按完成事件推进，不逐 tick 扫描。
- 动态 SRPT 估计：`max(crit[v], remainingWork / max(1, B-running))`。
- Aging 与首次启动补偿；未启动任务获得优先权重。
- 显存压力加权 memory-release-rate 优先级，优先释放张量较快的工作。
- 严格保留 E12 显存语义： admission 预留 `totalTensor`，启动增加 `outSum`，完成释放 `inSum`，同一时点先分配后释放。
- 保留 E13 dirty-sort、`waitingMinMemory` 与 admission fast path。
- E14 runtime guard、E17 tree plans、E19 dispatch 和 offline 路径代码未改动。
- 小规模高并发使用原有 rolling/tree-plan portfolio 作为安全回退：`(N<=16 && B>=4) || (N<=20 && B>=6) || (N<=50 && B>=8)`。
- 其余 K=1/B=1..8 在线用例使用 E21；所有非目标路径保持原 dispatch。

编译命令：

```text
D:/huawei/w64devkit/w64devkit/bin/g++.exe -std=c++17 -O2 -static e21_solution.cpp -o e21_solution.exe
```

编译成功，无诊断输出。

## K=1 在线目标集

对照为当前 `Solution.exe`。`score delta` 使用官方 score 口径；`relative V delta` 为 `(V_current-V_e21)/V_current`。

| 套件 | 用例 | 有效 | Score delta | Relative V delta | 胜/平/负 | E21 最大秒 |
|---|---:|---:|---:|---:|---:|---:|
| random_online_k1 | 57 | 57 | +0.015338 | +1.4542% | 21/29/7 | 0.0195 |
| tree_online_k1 | 24 | 24 | +0.012169 | +1.1739% | 10/12/2 | 0.0540 |
| online_patterns_k1 | 15 | 15 | +0.028566 | +2.7106% | 7/8/0 | 0.2639 |
| review 20261218 random | 98 | 98 | +0.029828 | +2.9297% | 56/38/4 | 0.1795 |
| review 20261218 tree | 30 | 30 | +0.032416 | +3.0496% | 17/8/5 | 0.0560 |
| review 20261218 mixed | 30 | 30 | +0.038152 | +3.6209% | 16/9/5 | 0.2929 |
| review 20261219 random | 71 | 71 | +0.053041 | +4.8749% | 38/26/7 | 0.1917 |
| review 20261219 tree | 33 | 33 | +0.028489 | +2.6864% | 18/12/3 | 0.0876 |
| review 20261219 mixed | 27 | 27 | +0.036635 | +3.5474% | 15/12/0 | 0.2104 |
| **合计** | **385** | **385** | **+0.032026** | **+3.0377%** | **198/154/33** | **0.2929** |

- 当前 `Solution.exe` 平均 score：`1.0318300925`。
- E21 平均 score：`1.0638565196`。
- 目标集无非法调度；33 个负例保留在 JSON 逐用例记录中。

## 大 K=1 在线探针

每档 B=1..8 各 N=60/200 两例，共 16 例，全部有效且全部优于当前基线。

| B | 用例 | Score delta 范围 | Relative V delta 范围 | 最大秒 |
|---:|---:|---:|---:|---:|
| 1 | 2 | +0.207001 | +30.6022% | 0.0227 |
| 2 | 2 | +0.217163 | +31.1980% | 0.0266 |
| 3 | 2 | +0.246847 | +34.6769% | 0.0229 |
| 4 | 2 | +0.239156 | +33.5981% | 0.0229 |
| 5 | 2 | +0.221934 | +31.9621% | 0.0238 |
| 6 | 2 | +0.223548 | +32.1303% | 0.0223 |
| 7 | 2 | +0.237135 | +33.3368% | 0.0227 |
| 8 | 2 | +0.283303 | +36.4349% | 0.0228 |

## 完整控制套件

| 套件 | 用例 | 有效 | Score delta | Relative V delta | 胜/平/负 | E21 最大秒 |
|---|---:|---:|---:|---:|---:|---:|
| random_online_control | 301 | 301 | +0.002904 | +0.2754% | 21/273/7 | 0.0219 |
| tree_online_control | 150 | 150 | +0.001947 | +0.1878% | 10/138/2 | 0.6285 |
| all_at_once_control | 301 | 301 | +0.000000 | +0.0000% | 0/299/0 | 0.3938 |
| tree_all_at_once_control | 150 | 150 | +0.000006 | +0.0015% | 3/146/0 | 0.6713 |
| online_patterns_control | 180 | 180 | +0.001859 | +0.1466% | 7/168/5 | 0.5938 |

- 1,082/1,082 控制用例有效。
- `all_at_once_control` 的 301 例均有效；其中 2 例的 Python published baseline 不可计算，因此 score 统计基于 299 例，paired V 仍全部一致。
- K>1 dispatch 源码未改。单次配对中 K>1 的少量差异来自原有 650ms rolling/offline deadline 的非确定性；重新编译的 E20 对照 `e21_e20_control.exe` 在相同用例上也会运行时变化（例如 online_patterns index 128、179），确认不是 E21 语义改动。

## 压力与 1 秒约束

| 压力用例 | Kernels | 有效 | Current V | E21 V | Relative V delta | Current 秒 | E21 秒 |
|---|---:|---:|---:|---:|---:|---:|---:|
| K=1,B=1,N=2000 | 32,000 | 是 | 3,205,997,402 | 3,205,997,402 | +0.0000% | 0.6655 | **0.7385** |
| K=1,B=8,N=2000 | 32,000 | 是 | 42,037,872 | 38,790,507 | +7.7249% | 0.1138 | 0.5541 |

- 全基准共 1,485 个 paired candidate 运行，1,485/1,485 有效，0 个非法。
- E21 最大墙钟耗时 **0.738455s**，出现在 32,000-kernel B=1 压力用例；超过 1s 的运行数 **0**。
- 压力用例跳过 Python published baseline（其逐 tick 实现在此规模不可行），使用 paired solver V 和完整 judge 校验。

## 产物与复现

- `e21_solution.cpp`：最终 E21 源码。
- `e21_solution.exe`：指定命令静态编译产物。
- `e21_single_gpu_bench.py`：可复现基准脚本。
- `e21_benchmark_results.json`：1,485 例逐用例结果、summary、validity、runtime 与 V。
- `e21_source.diff`：相对 E20 源码的完整 diff。
- `e21_e20_control.exe`：仅用于审计原有时间预算路径非确定性的 E20 对照构建。
- `e21_quick_results.json`：快速冒烟结果。

复现命令：

```text
D:/huawei/w64devkit/w64devkit/bin/g++.exe -std=c++17 -O2 -static e21_solution.cpp -o e21_solution.exe
python e21_single_gpu_bench.py --output e21_benchmark_results.json
```
