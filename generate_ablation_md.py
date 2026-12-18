#!/usr/bin/env python3
import argparse
import json
from pathlib import Path


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('reports', nargs='+')
    ap.add_argument('--output', default='ablation_table.md')
    args = ap.parse_args()
    data = {}
    for path in args.reports:
        obj = json.loads(Path(path).read_text(encoding='utf-8'))
        if 'suites' in obj:
            data[Path(path).stem] = obj
        else:
            data.update(obj)
    suites = sorted({s for r in data.values() for s in r.get('suites', {})})
    lines = ['| Solver | ' + ' | '.join(suites) + ' |',
             '|---|' + '|'.join(['---:'] * len(suites)) + '|']
    for solver, report in data.items():
        cells = []
        for suite in suites:
            s = report.get('suites', {}).get(suite, {})
            cells.append(f"{s.get('score_avg', 0):.4f}")
        lines.append('| ' + solver + ' | ' + ' | '.join(cells) + ' |')
    Path(args.output).write_text('\n'.join(lines) + '\n', encoding='utf-8')
    print('\n'.join(lines))


if __name__ == '__main__':
    main()
