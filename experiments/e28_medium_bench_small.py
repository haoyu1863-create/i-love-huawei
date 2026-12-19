#!/usr/bin/env python3
import argparse
import json
from advanced_bench import evaluate_solver
from e28_medium_bench import build_medium_suites


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('solver')
    ap.add_argument('--output', default='e28_medium_small_result.json')
    ap.add_argument('--max-cases', type=int, default=60)
    args = ap.parse_args()
    suites = {name: cases[:args.max_cases] for name, cases in build_medium_suites().items()}
    r = evaluate_solver(args.solver, suites)
    with open(args.output, 'w', encoding='utf-8') as f:
        json.dump(r, f, ensure_ascii=False, indent=2)
    for n, x in r['suites'].items():
        print(n, x['cases'], x['valid'], x['score_avg'], x['below_baseline'], x['runtime_max'])


if __name__ == '__main__':
    main()
