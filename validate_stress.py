#!/usr/bin/env python3
import sys
from pathlib import Path
from judge import Case, Task, run_solver, validate


def parse_case(path):
    toks = Path(path).read_text(encoding='utf-8').split()
    it = iter(toks)
    n, k, b = int(next(it)), int(next(it)), int(next(it))
    caps = [int(next(it)) for _ in range(k)]
    tasks = []
    while True:
        try:
            t = int(next(it))
        except StopIteration:
            break
        incoming = int(next(it))
        for _ in range(incoming):
            tid, nv, ne = int(next(it)), int(next(it)), int(next(it))
            dur = [int(next(it)) for _ in range(nv)]
            edges = []
            for _ in range(ne):
                u, v, s = int(next(it)) - 1, int(next(it)) - 1, int(next(it))
                edges.append((u, v, s))
            tasks.append(Task(tid, t, dur, edges))
    tasks.sort(key=lambda x: x.id)
    return Case(n, k, b, caps, tasks)


if __name__ == '__main__':
    case = parse_case(sys.argv[1])
    exe = sys.argv[2] if len(sys.argv) > 2 else './Solution.exe'
    entries, stderr = run_solver([exe], case, timeout=120)
    errs, value = validate(case, entries)
    print('tasks', case.n, 'kernels', sum(t.n for t in case.tasks), 'entries', len(entries),
          'errors', len(errs), 'V', value)
    if errs:
        print('\n'.join(errs[:20]))
        raise SystemExit(1)
