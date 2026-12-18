#!/usr/bin/env python3
import argparse
import json
import random
from pathlib import Path

from advanced_bench import build_suites
from e22_compare_bench import evaluate_group, summarize
from e23_small_k1_bench import build_target_suites
from judge import Case, Task
from online_patterns import gen_online_patterns
from review_bench import build_review_suites
from validate_stress import parse_case

ROOT = Path(__file__).resolve().parent


def make_k1_burst(nv, seed, b=8, n=6, extra_edges=0, arrival=1):
    rng = random.Random(seed)
    tasks = []
    for tid in range(1, n + 1):
        dur = [rng.randint(1, 3) for _ in range(nv)]
        edges = [(rng.randrange(v), v, rng.randint(1, 3)) for v in range(1, nv)]
        have = set(edges)
        while extra_edges and len(edges) < nv - 1 + extra_edges:
            v = rng.randrange(1, nv)
            edge = (rng.randrange(v), v, rng.randint(1, 3))
            if edge not in have:
                have.add(edge)
                edges.append(edge)
        edges.sort()
        tasks.append(Task(tid, arrival, dur, edges))
    total = max(sum(size for _, _, size in task.edges) for task in tasks)
    return Case(n, 1, b, [total + 20], tasks)


def make_spread(nv, seed, b=8):
    rng = random.Random(seed)
    tasks = []
    for tid in range(1, 7):
        dur = [rng.randint(1, 5) for _ in range(nv)]
        edges = [(rng.randrange(v), v, rng.randint(1, 5)) for v in range(1, nv)]
        edges.sort()
        tasks.append(Task(tid, tid - 1, dur, edges))
    total = max(sum(size for _, _, size in task.edges) for task in tasks)
    return Case(6, 1, b, [total + 20], tasks)


def build_groups():
    target_suites = build_target_suites()
    target = {name: cases for name, cases in target_suites.items()
              if name.endswith('small_k1_high_b')}

    base = build_suites()
    controls = {
        'random_online_full': base['random_online'],
        'tree_online_full': base['tree_online'],
        'online_patterns_full': gen_online_patterns(),
        'random_all_at_once_full': base['all_at_once'],
        'tree_all_at_once_full': base['tree_all_at_once'],
    }
    for seed in (20261218, 20261219):
        for name, cases in build_review_suites(seed).items():
            controls[f'review_{seed}_{name}_full'] = cases

    stress = {
        'e13_n2000_k1_b1': [parse_case(ROOT / 'e13_stress_n2000_k1_b1.in')],
        'existing_k1_b1_b5': [parse_case(ROOT / f'stress_n200_k1_b{b}.in')
                              for b in (1, 2, 3, 4, 5)],
        'e23_search_6x12_b8': [make_k1_burst(12, 23000 + i, b=8) for i in range(20)],
        'e23_search_6x30_b4_b16': [make_k1_burst(30, 23100 + i, b=(4 if i % 2 == 0 else 16))
                                    for i in range(12)],
        'e23_dense_6x120_b8': [make_k1_burst(120, 23200 + i, b=8, extra_edges=60)
                               for i in range(6)],
        'e23_final_burst_6x240_b4_b8': [make_k1_burst(240, 23300 + i,
                                                      b=(4 if i % 2 == 0 else 8),
                                                      extra_edges=(0 if i < 2 else 120))
                                        for i in range(6)],
        'e23_spread_6x40_b8': [make_spread(40, 23400 + i, b=8) for i in range(8)],
    }
    return target, controls, stress


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--current', default=str(ROOT / 'Solution.exe'))
    parser.add_argument('--candidate', default=str(ROOT / 'e23_solution.exe'))
    parser.add_argument('--output', default=str(ROOT / 'e23_benchmark_results.json'))
    parser.add_argument('--timeout', type=float, default=1.0)
    parser.add_argument('--only', default='')
    args = parser.parse_args()

    target, controls, stress = build_groups()
    groups = {}
    groups.update({f'target/{name}': cases for name, cases in target.items()})
    groups.update({f'control/{name}': cases for name, cases in controls.items()})
    groups.update({f'stress/{name}': cases for name, cases in stress.items()})
    report = {
        'current': args.current,
        'candidate': args.candidate,
        'timeout_seconds': args.timeout,
        'groups': {},
    }
    for name, cases in groups.items():
        if args.only and args.only not in name:
            continue
        print(f'running {name}: {len(cases)} cases', flush=True)
        result = evaluate_group(name, cases, args.current, args.candidate,
                                args.timeout, not name.startswith('stress/'))
        report['groups'][name] = result
        Path(args.output).write_text(json.dumps(report, ensure_ascii=False, indent=2),
                                     encoding='utf-8')
        print(json.dumps({'group': name, **result['summary']}), flush=True)

    all_rows = [row for group in report['groups'].values() for row in group['rows']]
    report['overall'] = summarize(all_rows)
    report['candidate_runtime_max'] = max(
        (row['candidate_seconds'] for row in all_rows), default=None)
    report['candidate_over_1s'] = sum(row['candidate_seconds'] > 1.0 for row in all_rows)
    categories = {}
    for category in ('target', 'control', 'stress'):
        rows = [row for name, group in report['groups'].items()
                if name.startswith(category + '/') for row in group['rows']]
        categories[category] = summarize(rows)
    report['categories'] = categories
    Path(args.output).write_text(json.dumps(report, ensure_ascii=False, indent=2),
                                 encoding='utf-8')
    print(json.dumps({'overall': report['overall'], 'categories': categories,
                      'candidate_runtime_max': report['candidate_runtime_max'],
                      'candidate_over_1s': report['candidate_over_1s'],
                      'output': args.output}), flush=True)


if __name__ == '__main__':
    main()
