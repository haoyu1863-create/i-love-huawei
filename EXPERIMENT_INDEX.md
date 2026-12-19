# 实验索引

所有实验均按编号保留，不覆盖历史源码、二进制或结果。

| 编号 | 内容 | 主要产物 | 结论 |
|---|---|---|---|
| E01 | 本地判题器与官方基线 | `judge.py` | 建立可复现评测 |
| E02 | 滚动规划优化 | `experiments/roll_opt_v1.cpp` | 保留 |
| E03 | 三路融合 | `Solution.cpp` | 保留 |
| E05 | 峰值显存预留 | `experiments/adv_mem_v4.cpp` | 无稳定收益 |
| E06 | Banker 式死锁检查 | `experiments/adv_mem_v4.cpp` | 无稳定收益 |
| E07 | 在线跨 GPU | `experiments/adv_cross_e07.cpp` | 暂不合入 |
| E08 | SRPT + Aging + 多指标 | `experiments/adv_priority_e08.cpp` | 无稳定综合收益 |
| E09 | Beam Search | `experiments/adv_beam_scheduler.cpp` | 已合入 |
| E10 | Rolling Horizon | `experiments/adv_beam_scheduler.cpp` | 已合入 |
| E11 | 消融与模块融合 | `experiments/final_ablation_report.json` | 保留 E09–E10 |
| E12 | 官方样例与显存生命周期修正 | `judge_tests.py`, `e12_judge_report.md` | 已修正，官方样例 V=15 |
| E12.1 | 基准生成器可行性修正 | `online_patterns.py`, `review_bench.py`, `analyze_case.py` | 禁止重复边并保证张量总量不超过显存 |
| E13 | 等待队列与事件驱动优化 | `e13_solution.cpp`, `e13_report.md` | 已融合，压力提速约 119× |
| E14 | 最早可行起点与多并发计划 | `e14_solution.cpp`, `E14_1_report.md` | 已融合，双种子稳定提升 |
| E14.2 | 大规模滚动运行时保护 | `E14_2_solution.cpp`, `E14_2_report.md` | 已融合，最坏耗时降至 0.95s |
| E15 | 短关键路径优先 | `e15_admission_solution.cpp`, `E15_3_report.md` | 已融合，v3 稳定提升 |
| E16 | Kernel 级有限时域提交 | `e16_solution.cpp`, `e16_*.json` | 无稳定收益，暂不合入 |
| E17 | 纯树 DAG 专项调度 | `e17_tree_solution.cpp`, `E17_1_solution.cpp`, `e17_report.md` | 已融合，纯树基准无回退 |
| E18 | 局部跨 GPU 分支并行 | `e18_*` | 无稳定综合收益，暂不合入 |
| E19 | 场景自适应算法选择 | `E19_1_solution.cpp`, `E19_1_report.md` | 已融合，双种子 review 稳定提升 |
| E20 | 大邻域搜索与离线重构 | `E20_1_solution.cpp`, `E20_1_report.md` | Beam 宽度 16，已融合 |
| E21 | 单 GPU 在线专项调度 | `e21_solution.cpp`, `E21_1_solution.cpp`, `e21_report.md` | 已融合，K=1 目标集平均 +0.0320 |
| E22 | 小规模多 GPU 在线束搜索 | `e22_solution.cpp`, `E22_1_solution.cpp`, `e22_report.md` | 已融合，目标集平均 +0.0115 |
| E23 | 小规模单 GPU 精确束搜索 | `e23_solution.cpp`, `E23_1_solution.cpp`, `e23_report.md` | 已融合，目标集平均 +0.0130 |
| E24 | 小规模多 GPU 精确搜索 | `E24_solution.cpp`, `E24_small_bench.json` | 无稳定收益，暂不合入 |
| E25 | 单 GPU 调度权重调优 | `e25_solution.cpp`, `e25_report.md` | 大型探针回退，暂不合入 |
| E26 | 小规模多 GPU 束搜索调优 | `e26_*`, `E26_report.md` | 收益过小且有负例，暂不合入 |
| E27 | 离线 Beam 搜索邻域调优 | `e27_best.cpp`, `E27_1_solution.cpp`, `e27_report.md` | 已融合，全到达/纯树全到达无回退 |

## 命名规则

- 后续新实验从 `E26` 开始连续编号。
- 每个实验使用独立前缀，例如 `E26_*`。
- 结果文件追加新编号，不使用 `final`、`latest` 等覆盖性名称。
- 正式交付文件 `Solution.cpp` 仅在对应实验通过回归后更新，并保留此前版本备份。
