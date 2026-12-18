#!/usr/bin/env python3
import argparse
import json
from advanced_bench import build_suites, evaluate_solver
from online_patterns import gen_online_patterns
from review_bench import build_review_suites


def k1_only(cases):
    return [c for c in cases if c.k == 1]


def build_suites_k1():
    base = build_suites()
    suites = {
        'random_online_k1': k1_only(base['random_online']),
        'tree_online_k1': k1_only(base['tree_online']),
        'online_patterns_k1': k1_only(gen_online_patterns()),
        'random_online_control': base['random_online'],
        'tree_online_control': base['tree_online'],
    }
    for seed in (20261218, 20261219):
        review = build_review_suites(seed)
        for name, cases in review.items():
            suites[f'review_{seed}_{name}_k1'] = k1_only(cases)
    return suites


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('solver')
    ap.add_argument('--output', default='e21_k1_result.json')
    args = ap.parse_args()
    r = evaluate_solver(args.solver, build_suites_k1())
    with open(args.output, 'w', encoding='utf-8') as f:
        json.dump(r, f, ensure_ascii=False, indent=2)
    for n, x in r['suites'].items():
        print(n, x['cases'], x['valid'], x['score_avg'], x['below_baseline'], x['runtime_max'])


if __name__ == '__main__':
    main()
