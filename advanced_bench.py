#!/usr/bin/env python3
import argparse
import json
import time
from dataclasses import replace
from pathlib import Path

from analyze_case import generate_cases
from judge import Case, baseline, run_solver, validate
from tree_bench import gen_tree_cases


def build_suites(seed=20261218):
    suites = {}
    suites['random_online'] = generate_cases(300, seed=seed)
    suites['all_at_once'] = [
        Case(c.n, c.k, c.b, c.caps, [replace(t, arrival=0) for t in c.tasks])
        for c in generate_cases(300, seed=seed + 1)
    ]
    suites['tree_all_at_once'] = gen_tree_cases(150, seed=seed + 2, all_at_once=True)
    suites['tree_online'] = gen_tree_cases(150, seed=seed + 3, all_at_once=False)
    return suites


def evaluate_solver(exe, suites, timeout=30):
    report = {'solver': exe, 'suites': {}}
    for suite_name, cases in suites.items():
        rows = []
        for idx, case in enumerate(cases):
            try:
                _, base_value = baseline(case)
            except RuntimeError:
                continue
            t0 = time.perf_counter()
            try:
                entries, stderr = run_solver([exe], case, timeout=timeout)
                elapsed = time.perf_counter() - t0
                errors, value = validate(case, entries)
            except Exception as exc:
                elapsed = time.perf_counter() - t0
                errors, value, stderr = [str(exc)], None, ''
            row = {
                'index': idx,
                'tasks': case.n,
                'gpus': case.k,
                'concurrency': case.b,
                'kernels': sum(t.n for t in case.tasks),
                'edges': sum(len(t.edges) for t in case.tasks),
                'baseline': base_value,
                'value': value,
                'valid': not errors,
                'errors': errors[:5],
                'seconds': elapsed,
            }
            if not errors:
                row['score'] = max((base_value - value) / base_value + 1, 0) if base_value else 1.0
            rows.append(row)
        valid = [r for r in rows if r['valid']]
        scores = [r['score'] for r in valid]
        report['suites'][suite_name] = {
            'cases': len(rows),
            'valid': len(valid),
            'invalid': len(rows) - len(valid),
            'score_avg': sum(scores) / len(scores) if scores else None,
            'score_min': min(scores) if scores else None,
            'score_p10': sorted(scores)[len(scores) // 10] if scores else None,
            'below_baseline': sum(s < 1 for s in scores),
            'runtime_avg': sum(r['seconds'] for r in rows) / len(rows) if rows else None,
            'runtime_max': max((r['seconds'] for r in rows), default=None),
            'rows': rows,
        }
    return report


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('solver')
    ap.add_argument('--output', default='advanced_bench_result.json')
    ap.add_argument('--seed', type=int, default=20261218)
    args = ap.parse_args()
    report = evaluate_solver(args.solver, build_suites(args.seed))
    Path(args.output).write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
    for name, summary in report['suites'].items():
        print(name, 'cases', summary['cases'], 'valid', summary['valid'],
              'avg', summary['score_avg'], 'min', summary['score_min'],
              'below', summary['below_baseline'],
              'runtime_max', summary['runtime_max'])


if __name__ == '__main__':
    main()
