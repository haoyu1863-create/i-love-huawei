#!/usr/bin/env python3
import json
import random
import statistics
from pathlib import Path

from e19_train_tree import build_tree, predict

rows = json.loads(Path('E19_dataset.json').read_text(encoding='utf-8'))
random.Random(20261219).shuffle(rows)
folds = [rows[i::5] for i in range(5)]
value_keys = ['full_v', 'adaptive_v', 'rolling_v']
all_deltas = []
all_correct = []
for fi in range(5):
    test = folds[fi]
    train = [r for j, fold in enumerate(folds) if j != fi for r in fold]
    tree = build_tree(train)
    deltas = []
    correct = 0
    for r in test:
        pred = predict(tree, r)
        correct += pred == r['best']
        selected = r[value_keys[pred]]
        deltas.append((r['full_v'] - selected) / max(1, r['full_v']))
    all_deltas += deltas
    all_correct.append(correct / len(test))
    print('fold', fi, 'n', len(test), 'accuracy', correct / len(test),
          'mean_value_gain', statistics.mean(deltas),
          'wins', sum(d > 1e-12 for d in deltas),
          'losses', sum(d < -1e-12 for d in deltas))
print('overall_accuracy', statistics.mean(all_correct))
print('overall_mean_value_gain', statistics.mean(all_deltas),
      'wins', sum(d > 1e-12 for d in all_deltas),
      'ties', sum(abs(d) <= 1e-12 for d in all_deltas),
      'losses', sum(d < -1e-12 for d in all_deltas),
      'worst', min(all_deltas), 'best', max(all_deltas))
