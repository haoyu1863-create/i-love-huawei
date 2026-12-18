#!/usr/bin/env python3
import argparse
import json
from judge import baseline, run_solver, validate
from targeted_cases import targeted_cases


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('solvers', nargs='+')
    args = ap.parse_args()
    report = {}
    for solver in args.solvers:
        rows = []
        for idx, case in enumerate(targeted_cases()):
            _, bv = baseline(case)
            entries, _ = run_solver([solver], case)
            errors, value = validate(case, entries)
            rows.append({'index': idx, 'valid': not errors, 'errors': errors[:3],
                         'baseline': bv, 'value': value,
                         'score': max((bv - value) / bv + 1, 0) if not errors else None})
        report[solver] = rows
        print(solver, [(r['index'], r['valid'], r['score']) for r in rows])
    with open('targeted_results.json', 'w', encoding='utf-8') as f:
        json.dump(report, f, ensure_ascii=False, indent=2)


if __name__ == '__main__':
    main()
