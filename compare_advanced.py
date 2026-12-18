#!/usr/bin/env python3
import argparse
import json
from pathlib import Path


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('reports', nargs='+')
    args = ap.parse_args()
    data = {}
    for path in args.reports:
        obj = json.loads(Path(path).read_text(encoding='utf-8'))
        if 'suites' in obj:
            data[Path(path).stem] = obj
        else:
            data.update(obj)
    suites = sorted({s for r in data.values() for s in r.get('suites', {})})
    print('solver,' + ','.join(suites))
    for solver, report in data.items():
        vals = []
        for suite in suites:
            s = report.get('suites', {}).get(suite, {})
            vals.append(str(round(s.get('score_avg') or 0, 6)))
        print(solver + ',' + ','.join(vals))


if __name__ == '__main__':
    main()
