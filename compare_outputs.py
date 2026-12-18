#!/usr/bin/env python3
import argparse
from analyze_case import generate_cases
from judge import run_solver


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('solver_a')
    ap.add_argument('solver_b')
    ap.add_argument('--cases', type=int, default=100)
    args = ap.parse_args()
    mismatches = []
    for i, case in enumerate(generate_cases(args.cases, seed=20261218)):
        a, _ = run_solver([args.solver_a], case)
        b, _ = run_solver([args.solver_b], case)
        if a != b:
            mismatches.append(i)
    print('cases', args.cases, 'mismatches', len(mismatches), mismatches[:20])
    raise SystemExit(1 if mismatches else 0)


if __name__ == '__main__':
    main()
