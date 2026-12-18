#!/usr/bin/env python3
import json
from collections import Counter
from pathlib import Path

FEATURES = ['N', 'K', 'B', 'batch_tasks', 'batch_nodes', 'batch_edges', 'batch_work',
            'batch_cp', 'parallelism', 'density', 'duration_cv', 'tree_ratio',
            'memory_pressure', 'gpu_heterogeneity']


def gini(labels):
    n = len(labels)
    if not n:
        return 0.0
    return 1.0 - sum((v / n) ** 2 for v in Counter(labels).values())


def build_tree(rows, depth=0, max_depth=4, min_leaf=20):
    labels = [r['best'] for r in rows]
    majority = Counter(labels).most_common(1)[0][0]
    node = {'leaf': majority, 'count': len(rows), 'gini': gini(labels)}
    if depth >= max_depth or len(rows) < 2 * min_leaf or gini(labels) < 1e-12:
        return node
    best = None
    parent_gini = gini(labels)
    for feat in FEATURES:
        vals = sorted(set(r[feat] for r in rows))
        if len(vals) < 2:
            continue
        for a, b in zip(vals, vals[1:]):
            threshold = (a + b) / 2
            left = [r for r in rows if r[feat] <= threshold]
            right = [r for r in rows if r[feat] > threshold]
            if len(left) < min_leaf or len(right) < min_leaf:
                continue
            score = (len(left) * gini([r['best'] for r in left]) +
                     len(right) * gini([r['best'] for r in right])) / len(rows)
            if best is None or score < best[0]:
                best = (score, feat, threshold, left, right)
    if best is None or best[0] >= parent_gini - 1e-12:
        return node
    score, feat, threshold, left, right = best
    node.pop('gini')
    node.update({'feature': feat, 'threshold': threshold,
                 'left': build_tree(left, depth + 1, max_depth, min_leaf),
                 'right': build_tree(right, depth + 1, max_depth, min_leaf)})
    return node


def predict(tree, row):
    while 'feature' in tree:
        tree = tree['left'] if row[tree['feature']] <= tree['threshold'] else tree['right']
    return tree['leaf']


def cpp_expr(tree, row='f'):
    if 'feature' in tree:
        return f"({row}.{tree['feature']} <= {tree['threshold']:.17g} ? {cpp_expr(tree['left'], row)} : {cpp_expr(tree['right'], row)})"
    return str(tree['leaf'])


def main():
    rows = json.loads(Path('E19_dataset.json').read_text(encoding='utf-8'))
    tree = build_tree(rows)
    correct = sum(predict(tree, r) == r['best'] for r in rows)
    print('accuracy', correct / len(rows), 'rows', len(rows))
    print('labels', Counter(r['best'] for r in rows))
    print('pred', Counter(predict(tree, r) for r in rows))
    Path('E19_tree.json').write_text(json.dumps(tree, ensure_ascii=False, indent=2), encoding='utf-8')
    cpp = f'''static int e19Choose(const E19Features &f) {{
    return {cpp_expr(tree)};
}}
'''
    Path('E19_tree.inc').write_text(cpp, encoding='utf-8')
    print(json.dumps(tree, ensure_ascii=False, indent=2))


if __name__ == '__main__':
    main()
