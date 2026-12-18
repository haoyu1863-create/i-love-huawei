#!/usr/bin/env python3
import argparse
import json
import time
from pathlib import Path

from advanced_bench import build_suites, evaluate_solver
from judge import validate
from final_regression import run_raw
from review_bench import build_review_suites
from validate_stress import parse_case


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('solver')
    ap.add_argument('--output', default='e12_e15_result.json')
    args = ap.parse_args()
    suites = build_suites()
    for seed in (20261218, 20261219):
        for name, cases in build_review_suites(seed).items():
            suites[f'review_{seed}_{name}'] = cases
    report = evaluate_solver(args.solver, suites)
    stress = {}
    for name in ['e13_wait_stress.in', 'e13_wait_stress_online.in']:
        path = Path(name)
        case = parse_case(path)
        t0 = time.perf_counter()
        entries = run_raw([args.solver], path, case, timeout=30)
        elapsed = time.perf_counter() - t0
        errors, value = validate(case, entries)
        stress[name] = {'valid': not errors, 'errors': errors[:5],
                        'seconds': elapsed, 'value': value,
                        'entries': len(entries)}
    report['stress'] = stress
    Path(args.output).write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
    for name, s in report['suites'].items():
        print(name, s['cases'], s['valid'], s['score_avg'], s['below_baseline'], s['runtime_max'])
    print('stress', stress)


if __name__ == '__main__':
    main()
