#!/usr/bin/env python3
import random
from judge import Case, Task


def gen_online_patterns(count=180, seed=20261218):
    rng = random.Random(seed)
    cases = []
    for idx in range(count):
        mode = idx % 3
        k = rng.randint(1, 8)
        caps = sorted([rng.randint(30, 150) for _ in range(k)], reverse=True)
        n = rng.randint(4, 40)
        tasks = []
        for tid in range(1, n + 1):
            nv = rng.randint(1, 24)
            dur = [rng.randint(1, 12) for _ in range(nv)]
            edges = []
            for v in range(1, nv):
                edges.append((rng.randrange(v), v, rng.randint(1, 8)))
            for v in range(2, nv):
                for u in range(v):
                    if rng.random() < 0.08:
                        edges.append((u, v, rng.randint(1, 8)))
            edges.sort()
            total = sum(s for _, _, s in edges)
            if total > caps[0]:
                scale = max(1, (total + caps[0] - 1) // caps[0])
                edges = [(u, v, max(1, s // scale)) for u, v, s in edges]
            if mode == 0:  # burst
                arrival = rng.choice([0, 0, 0, 5, 10, 20])
            elif mode == 1:  # uniform
                arrival = rng.randint(0, 80)
            else:  # heavy tail
                arrival = int(rng.expovariate(1 / 25.0))
                arrival = min(arrival, 200)
            tasks.append(Task(tid, arrival, dur, edges))
        cases.append(Case(n, k, rng.randint(1, 8), caps, tasks))
    return cases
