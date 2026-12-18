#!/usr/bin/env python3
import argparse
import json
from advanced_bench import build_suites, evaluate_solver
from online_patterns import gen_online_patterns
from review_bench import build_review_suites
from tree_bench import gen_tree_cases


def target(cases):
    return [c for c in cases if c.k == 1 and c.n <= 6 and c.b >= 4]


def build_target_suites():
    base = build_suites()
    suites = {
        'random_small_k1_high_b': target(base['random_online']),
        'tree_small_k1_high_b': target(base['tree_online']),
        'patterns_small_k1_high_b': target(gen_online_patterns()),
        'random_control': base['random_online'],
        'tree_control': base['tree_online'],
    }
    for seed in (20261218, 20261219):
        for name, cases in build_review_suites(seed).items():
            suites[f'review_{seed}_{name}_small_k1_high_b'] = target(cases)
    return suites


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('solver')
    ap.add_argument('--output', default='e23_small_k1_result.json')
    args = ap.parse_args()
    r = evaluate_solver(args.solver, build_target_suites())
    with open(args.output, 'w', encoding='utf-8') as f:
        json.dump(r, f, ensure_ascii=False, indent=2)
    for n, x in r['suites'].items():
        print(n, x['cases'], x['valid'], x['score_avg'], x['below_baseline'], x['runtime_max'])


if __name__ == '__main__':
    main()
