#!/usr/bin/env python3
import random
import subprocess
import sys
from judge import Case, Task, official_case, baseline, run_solver, validate


def generate_cases(count=300, seed=1):
    rng = random.Random(seed)
    cases = [official_case()]
    for ci in range(count):
        k = rng.randint(1, 5)
        caps = sorted([rng.randint(20, 100) for _ in range(k)], reverse=True)
        n = rng.randint(1, 12)
        tasks = []
        for tid in range(1, n + 1):
            nv = rng.randint(1, 10)
            dur = [rng.randint(1, 8) for _ in range(nv)]
            edges = []
            parent = [0] + [rng.randrange(v) for v in range(1, nv)]
            for v in range(1, nv):
                edges.append((parent[v], v, rng.randint(1, 8)))
            for v in range(2, nv):
                for u in range(v):
                    if (u, v) not in edges and rng.random() < 0.12:
                        edges.append((u, v, rng.randint(1, 8)))
            edges.sort()
            total = sum(s for _, _, s in edges)
            if total > caps[0]:
                scale = max(1, (total + caps[0] - 1) // caps[0])
                edges = [(u, v, max(1, s // scale)) for u, v, s in edges]
            tasks.append(Task(tid, rng.randint(0, 20), dur, edges))
        tasks.sort(key=lambda t: t.id)
        cases.append(Case(n, k, rng.randint(1, 5), caps, tasks))
    return cases


def summarize(case, entries):
    errs, value = validate(case, entries)
    if errs:
        return errs, value, []
    by = {(tid, v): (s, g) for _, tid, v, s, g in entries}
    rows = []
    for t in case.tasks:
        starts = [by[(t.id, v)][0] for v in range(t.n)]
        ends = [by[(t.id, v)][0] + t.dur[v] - 1 for v in range(t.n)]
        gpus = sorted({by[(t.id, v)][1] for v in range(t.n)})
        rows.append((t.id, t.arrival, t.n, t.total_tensor, min(starts), max(ends), gpus))
    return errs, value, rows


def main():
    idx = int(sys.argv[1])
    exe = sys.argv[2] if len(sys.argv) > 2 else './Solution_v2.exe'
    case = generate_cases()[idx]
    print(case)
    be, bv = baseline(case)
    ae, stderr = run_solver([exe], case)
    aerrs, av = validate(case, ae)
    if aerrs:
        print('answer invalid', aerrs)
        return
    print('baseline V', bv, 'ans V', av, 'score', max((bv-av)/bv+1, 0))
    for name, entries in [('baseline', be), ('answer', ae)]:
        errs, value, rows = summarize(case, entries)
        print(name, errs, value)
        for row in rows:
            print(' ', row)


if __name__ == '__main__':
    main()
