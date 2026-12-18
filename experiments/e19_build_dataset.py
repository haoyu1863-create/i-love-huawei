#!/usr/bin/env python3
import csv
import json
import math
import random
import statistics
from pathlib import Path

from analyze_case import generate_cases
from judge import run_solver, validate
from review_bench import build_review_suites
from tree_bench import gen_tree_cases
from tree_special_bench import gen_tree_special

SOLVERS = ['./E19_full.exe', './E19_adaptive.exe', './E19_rolling.exe']


def task_features(task):
    n = task.n
    work = sum(task.dur)
    crit = [0] * n
    succ = [[] for _ in range(n)]
    pred = [[] for _ in range(n)]
    for u, v, s in task.edges:
        succ[u].append(v)
        pred[v].append(u)
    for v in range(n - 1, -1, -1):
        crit[v] = task.dur[v] + max((crit[w] for w in succ[v]), default=0)
    cp = max(crit, default=0)
    durations = task.dur
    mean = work / max(1, n)
    var = sum((d - mean) ** 2 for d in durations) / max(1, n)
    cv = math.sqrt(var) / max(1e-9, mean)
    is_tree = len(task.edges) == n - 1 and sum(not p for p in pred) == 1 and all(len(p) <= 1 for p in pred)
    return work, cp, len(task.edges), cv, is_tree


def prefix_features(case):
    first = min(t.arrival for t in case.tasks)
    batch = [t for t in case.tasks if t.arrival == first]
    vals = [task_features(t) for t in batch]
    nodes = sum(t.n for t in batch)
    edges = sum(v[2] for v in vals)
    work = sum(v[0] for v in vals)
    cp = max((v[1] for v in vals), default=0)
    cv = statistics.mean(v[3] for v in vals) if vals else 0
    tree_ratio = sum(v[4] for v in vals) / max(1, len(vals))
    total_tensor = sum(t.total_tensor for t in batch)
    mem = max(case.caps, default=1)
    return {
        'N': case.n, 'K': case.k, 'B': case.b,
        'batch_tasks': len(batch), 'batch_nodes': nodes, 'batch_edges': edges,
        'batch_work': work, 'batch_cp': cp,
        'parallelism': work / max(1, cp),
        'density': edges / max(1, nodes),
        'duration_cv': cv,
        'tree_ratio': tree_ratio,
        'memory_pressure': total_tensor / max(1, mem),
        'gpu_heterogeneity': max(case.caps) / max(1, min(case.caps)),
    }


def build_cases():
    review = build_review_suites(20261218)
    cases = []
    cases += review['random_online'][:200]
    cases += review['tree_online'][:100]
    cases += review['mixed_online'][:100]
    cases += gen_tree_special(20261218)[:100]
    cases += gen_tree_cases(150, seed=20261218, all_at_once=False)[:100]
    random.Random(42).shuffle(cases)
    return cases


def main():
    rows = []
    for idx, case in enumerate(build_cases()):
        values = []
        valid = True
        for solver in SOLVERS:
            try:
                entries, _ = run_solver([solver], case, timeout=5)
                errors, value = validate(case, entries)
            except Exception:
                errors, value = ['exception'], None
            if errors:
                valid = False
                break
            values.append(value)
        if not valid:
            continue
        best = min(range(len(values)), key=lambda i: values[i])
        row = {'index': idx, 'best': best, 'full_v': values[0], 'adaptive_v': values[1], 'rolling_v': values[2]}
        row.update(prefix_features(case))
        rows.append(row)
        if idx % 50 == 0:
            print('progress', idx, flush=True)
    Path('E19_dataset.json').write_text(json.dumps(rows, ensure_ascii=False, indent=2), encoding='utf-8')
    with open('E19_dataset.csv', 'w', newline='', encoding='utf-8') as f:
        writer = csv.DictWriter(f, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)
    print('rows', len(rows), 'labels', {i: sum(r['best'] == i for r in rows) for i in range(3)})


if __name__ == '__main__':
    main()
