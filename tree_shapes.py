#!/usr/bin/env python3
import random
from judge import Case, Task


def gen_tree_shapes(seed=20261218):
    rng = random.Random(seed)
    cases = []
    for shape in ['chain', 'star', 'random']:
        for n in [8, 32]:
            for nodes in [32, 128]:
                for k, b in [(1, 1), (2, 2), (4, 8)]:
                    for rep in range(3):
                        caps = sorted([rng.randint(80, 200) for _ in range(k)], reverse=True)
                        tasks = []
                        for tid in range(1, n + 1):
                            dur = [rng.randint(1, 10) for _ in range(nodes)]
                            edges = []
                            for v in range(1, nodes):
                                if shape == 'chain':
                                    u = v - 1
                                elif shape == 'star':
                                    u = 0
                                else:
                                    u = rng.randrange(v)
                                edges.append((u, v, rng.randint(1, 6)))
                            total = sum(s for _, _, s in edges)
                            if total > caps[0]:
                                scale = max(1, (total + caps[0] - 1) // caps[0])
                                edges = [(u, v, max(1, s // scale)) for u, v, s in edges]
                            tasks.append(Task(tid, 0, dur, edges))
                        cases.append(Case(n, k, b, caps, tasks))
    return cases
