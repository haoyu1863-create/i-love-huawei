#!/usr/bin/env python3
import argparse
import json
from pathlib import Path

from advanced_bench import build_suites, evaluate_solver
from online_patterns import gen_online_patterns


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('solvers', nargs='+')
    ap.add_argument('--output', default='ablation_report.json')
    args = ap.parse_args()
    suites = build_suites()
    suites['online_patterns'] = gen_online_patterns()
    reports = {}
    for solver in args.solvers:
        print('running', solver, flush=True)
        reports[solver] = evaluate_solver(solver, suites)
    Path(args.output).write_text(json.dumps(reports, ensure_ascii=False, indent=2), encoding='utf-8')
    for solver, report in reports.items():
        print('\n', solver)
        for name, s in report['suites'].items():
            print(name, 'avg', s['score_avg'], 'min', s['score_min'],
                  'below', s['below_baseline'], 'invalid', s['invalid'],
                  'runtime_max', s['runtime_max'])


if __name__ == '__main__':
    main()
