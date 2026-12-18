#!/usr/bin/env python3
from judge import Case, Task


def _star(nv=41, branch_dur=10, size=1, arrival=0, tid=1):
    branches = nv - 2
    dur = [2] + [branch_dur] * branches + [2]
    edges = [(0, v, size) for v in range(1, branches + 1)]
    edges += [(v, nv - 1, size) for v in range(1, branches + 1)]
    return Task(tid, arrival, dur, edges)


def _binary(nv=63, arrival=0, tid=1):
    dur = [2] + [8] * (nv - 1)
    edges = [((v - 1) // 2, v, 1) for v in range(1, nv)]
    return Task(tid, arrival, dur, edges)


def _diamond(arrival=0, tid=1):
    branches = 12
    second = 12
    join = 1 + branches + second
    sink = join + 1
    nv = sink + 1
    dur = [2] + [10] * branches + [8] * second + [2, 2]
    edges = [(0, v, 1) for v in range(1, 1 + branches)]
    edges += [(1 + i, 1 + branches + i, 1) for i in range(second)]
    edges += [(1 + branches + i, join, 1) for i in range(second)]
    edges += [(join, sink, 1)]
    return Task(tid, arrival, dur, edges)


def targeted_branch_cases():
    cases = []

    star = _star()
    cases.append(("online_star_b1", Case(2, 4, 1, [100, 100, 100, 100],
        [star, Task(2, 400, [2, 3, 2, 4], [(0, 1, 1), (1, 2, 1), (2, 3, 1)])])))
    cases.append(("online_star_b2", Case(2, 4, 2, [100, 100, 100, 100],
        [star, Task(2, 400, [2, 3, 2, 4], [(0, 1, 1), (1, 2, 1), (2, 3, 1)])])))
    cases.append(("online_binary_b1", Case(2, 4, 1, [100, 100, 100, 100],
        [_binary(), Task(2, 500, [3, 2, 3], [(0, 1, 1), (1, 2, 1)])])))
    cases.append(("online_diamond_b1", Case(2, 4, 1, [100, 100, 100, 100],
        [_diamond(), Task(2, 500, [3, 2, 3], [(0, 1, 1), (1, 2, 1)])])))

    tasks = [_star(nv=51, branch_dur=12)]
    for i in range(5):
        tasks.append(Task(i + 2, 120 + i * 15, [3, 4, 3, 2],
                          [(0, 1, 2), (1, 2, 2), (2, 3, 2)]))
    cases.append(("mixed_branch_burst", Case(6, 4, 1, [120, 120, 120, 120], tasks)))

    cases.append(("memory_branch", Case(2, 3, 1, [64, 64, 64],
        [_star(nv=31, branch_dur=9, size=2),
         Task(2, 350, [2, 2, 2], [(0, 1, 1), (1, 2, 1)])])))
    return cases
