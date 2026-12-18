# E19.1：场景自适应算法选择

## 方法

- 构建 600 个在线用例数据集，对比 `full / adaptive / rolling` 三种策略。
- 仅使用首批次前可合法获得的特征训练深度 4 决策树。
- 5 折交叉验证：平均分类准确率 89.3%，选择策略相对 full 的平均目标值改善 0.60%。
- 加入叶节点置信度保护（Gini > 0.30 时回退 full）后，交叉验证为 9 胜 / 0 负，平均目标值改善 0.31%。
- 最终安全规则简化为：GPU 显存最大/最小比 <= 1.1317、`B >= 4`、`N >= 21` 时选择 adaptive，否则维持原分流。

## 独立基准

| 测试集 | 当前 E17 | E19.1 | 变化 |
|---|---:|---:|---:|
| review seed1 random | 1.2858 | 1.3037 | +0.0180 |
| review seed1 tree | 1.2065 | 1.2226 | +0.0161 |
| review seed1 mixed | 1.3070 | 1.3138 | +0.0068 |
| review seed2 random | 1.2916 | 1.2983 | +0.0067 |
| review seed2 tree | 1.1964 | 1.2096 | +0.0131 |
| review seed2 mixed | 1.3165 | 1.3231 | +0.0066 |
| online_patterns | 1.3519 | 1.3519 | 基本持平 |
| online_patterns 低于基线数 | 7 | 5 | -2 |

随机在线、全到达、纯树全到达标准套件无回退；所有压力探针通过，最大耗时约 0.67s。

## 产物

- `E19_dataset.json` / `E19_dataset.csv`
- `E19_tree_safe.json` / `E19_tree_safe.inc`
- `E19_safe.cpp`
- `E19_safe_advanced.json`
- `E19_safe_review_seed1.json` / `E19_safe_review_seed2.json`
- `E19_safe_online_patterns.json`
