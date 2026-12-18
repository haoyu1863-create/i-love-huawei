#!/usr/bin/env python3
import random
from dataclasses import replace
from judge import Case, Task, baseline, run_solver, validate
from offline_proto import offline_schedule


def gen_tree_cases(count=300, seed=7, all_at_once=True):
    rng = random.Random(seed)
    cases = []
    for _ in range(count):
        k = rng.randint(1, 8)
        caps = sorted([rng.randint(30, 150) for _ in range(k)], reverse=True)
        n = rng.randint(1, 30)
        tasks = []
        for tid in range(1, n + 1):
            nv = rng.randint(1, 30)
            dur = [rng.randint(1, 15) for _ in range(nv)]
            edges = []
            for v in range(1, nv):
                u = rng.randrange(v)
                edges.append((u, v, rng.randint(1, 10)))
            total = sum(s for _, _, s in edges)
            if total > caps[0]:
                scale = max(1, (total + caps[0] - 1) // caps[0])
                edges = [(u, v, max(1, s // scale)) for u, v, s in edges]
            arrival = 0 if all_at_once else rng.randint(0, 50)
            tasks.append(Task(tid, arrival, dur, edges))
        cases.append(Case(n, k, rng.randint(1, 8), caps, tasks))
    return cases


def main():
    for all_at_once in [True, False]:
        cases = gen_tree_cases(300, all_at_once=all_at_once)
        stats = {name: [] for name in ['dispatch', 'rolling', 'adaptive', 'offline']}
        invalid = {name: 0 for name in stats}
        for c in cases:
            try:
                _, bv = baseline(c)
            except RuntimeError:
                continue
            schedules = {}
            for name, exe in [('dispatch', './Solution_dispatch2.exe'),
                              ('rolling', './Solution_rollall.exe'),
                              ('adaptive', './v3_s6.exe')]:
                e, _ = run_solver([exe], c)
                schedules[name] = e
            try:
                schedules['offline'] = offline_schedule(c, 2, 1)
            except Exception:
                schedules['offline'] = []
            for name, e in schedules.items():
                errs, av = validate(c, e)
                if errs:
                    invalid[name] += 1
                else:
                    stats[name].append(max((bv - av) / bv + 1, 0))
        print('all_at_once', all_at_once)
        for name, vals in stats.items():
            if vals:
                print(name, 'n', len(vals), 'invalid', invalid[name],
                      'avg', round(sum(vals) / len(vals), 4),
                      'min', round(min(vals), 4), 'below', sum(v < 1 for v in vals))


if __name__ == '__main__':
    main()
