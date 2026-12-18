#!/usr/bin/env python3
import random
from judge import Case, Task


def _case(rng, idx, mode):
    n = rng.randint(1, 40)
    k = rng.randint(1, 8)
    caps = sorted([rng.randint(20, 160) for _ in range(k)], reverse=True)
    tasks = []
    for tid in range(1, n + 1):
        nv = rng.randint(1, 30)
        dur = [rng.randint(1, 12) for _ in range(nv)]
        edges = []
        if mode == 'tree':
            for v in range(1, nv):
                edges.append((rng.randrange(v), v, rng.randint(1, 8)))
        else:
            for v in range(1, nv):
                edges.append((rng.randrange(v), v, rng.randint(1, 8)))
            for v in range(2, nv):
                for u in range(v):
                    if not any(a == u and b == v for a, b, _ in edges) and rng.random() < 0.06:
                        edges.append((u, v, rng.randint(1, 8)))
        edges.sort()
        total = sum(s for _, _, s in edges)
        if total > caps[0]:
            caps[0] = total
            caps.sort(reverse=True)
        if mode == 'burst':
            arrival = rng.choice([0, 0, 0, 2, 5, 10, 20])
        elif mode == 'heavy':
            arrival = min(200, int(rng.expovariate(1 / 25.0)))
        else:
            arrival = rng.randint(0, 100)
        tasks.append(Task(tid, arrival, dur, edges))
    # Randomize IDs, then restore the required ascending input order.
    ids = list(range(1, n + 1))
    rng.shuffle(ids)
    for task, new_id in zip(tasks, ids):
        task.id = new_id
    tasks.sort(key=lambda t: t.id)
    return Case(n, k, rng.randint(1, 8), caps, tasks)


def build_review_suites(seed=20261218):
    rng = random.Random(seed)
    suites = {'random_online': [], 'tree_online': [], 'mixed_online': []}
    for i in range(700):
        suites['random_online'].append(_case(rng, i, 'uniform'))
    for i in range(250):
        suites['tree_online'].append(_case(rng, i, 'tree'))
    for i in range(250):
        suites['mixed_online'].append(_case(rng, i, 'burst' if i % 2 == 0 else 'heavy'))
    return suites
