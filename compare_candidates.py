#!/usr/bin/env python3
import argparse
import json
import statistics
from pathlib import Path


def load(path):
    obj = json.loads(Path(path).read_text(encoding='utf-8'))
    return obj.get('suites', obj)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('baseline')
    ap.add_argument('candidate')
    args = ap.parse_args()
    base, cand = load(args.baseline), load(args.candidate)
    for suite in sorted(set(base) & set(cand)):
        a = [r for r in base[suite].get('rows', []) if r.get('valid')]
        b = [r for r in cand[suite].get('rows', []) if r.get('valid')]
        if len(a) != len(b):
            continue
        deltas = [y['score'] - x['score'] for x, y in zip(a, b)]
        print(suite, 'n', len(deltas),
              'avg_delta', round(statistics.mean(deltas), 6),
              'wins', sum(d > 1e-9 for d in deltas),
              'ties', sum(abs(d) <= 1e-9 for d in deltas),
              'losses', sum(d < -1e-9 for d in deltas),
              'worst', round(min(deltas), 6),
              'best', round(max(deltas), 6))


if __name__ == '__main__':
    main()
