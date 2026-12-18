#!/usr/bin/env python3
from judge import Case, Task


def targeted_cases():
    cases = []
    # Memory pressure: total tensor reservation is conservative, peak is small.
    tasks = []
    for tid in range(1, 7):
        dur = [2, 2, 2, 2]
        edges = [(0, 1, 15), (1, 2, 15), (2, 3, 15)]
        tasks.append(Task(tid, 0, dur, edges))
    cases.append(Case(6, 2, 4, [100, 100], tasks))

    # Potential deadlock shape: live tensors plus large next-node outputs.
    tasks = [
        Task(1, 0, [2, 5, 5], [(0, 1, 30), (1, 2, 30)]),
        Task(2, 0, [2, 5, 5], [(0, 1, 30), (1, 2, 30)]),
        Task(3, 0, [2, 5, 5], [(0, 1, 30), (1, 2, 30)]),
    ]
    cases.append(Case(3, 1, 2, [100], tasks))

    # Cross-GPU branching benefit.
    tasks = [Task(1, 0, [2, 10, 10, 10, 10, 2],
                  [(0, 1, 1), (0, 2, 1), (0, 3, 1), (0, 4, 1),
                   (1, 5, 1), (2, 5, 1), (3, 5, 1), (4, 5, 1)])]
    cases.append(Case(1, 4, 1, [100, 100, 100, 100], tasks))

    # Online memory competition.
    tasks = [
        Task(1, 0, [3, 4, 4, 3], [(0, 1, 20), (1, 2, 20), (2, 3, 20)]),
        Task(2, 1, [3, 4, 4, 3], [(0, 1, 20), (1, 2, 20), (2, 3, 20)]),
        Task(3, 2, [3, 4, 4, 3], [(0, 1, 20), (1, 2, 20), (2, 3, 20)]),
        Task(4, 3, [3, 4, 4, 3], [(0, 1, 20), (1, 2, 20), (2, 3, 20)]),
    ]
    cases.append(Case(4, 2, 2, [80, 80], tasks))
    return cases
