#!/usr/bin/env python3
import heapq
from analyze_case import generate_cases
from judge import baseline, validate


def offline_schedule(case, ready_mode=0, gpu_mode=0):
    tasks = {t.id: t for t in case.tasks}
    state = {}
    start, gpu_of = {}, {}
    preds, succ, crit = {}, {}, {}
    out_sum, in_sum = {}, {}
    for t in case.tasks:
        preds[t.id] = [[] for _ in range(t.n)]
        succ[t.id] = [[] for _ in range(t.n)]
        out_sum[t.id] = [0] * t.n
        in_sum[t.id] = [0] * t.n
        for u, v, s in t.edges:
            preds[t.id][v].append(u)
            succ[t.id][u].append(v)
            out_sum[t.id][u] += s
            in_sum[t.id][v] += s
        crit[t.id] = [0] * t.n
        for v in range(t.n - 1, -1, -1):
            crit[t.id][v] = t.dur[v] + max((crit[t.id][w] for w in succ[t.id][v]), default=0)
        for v in range(t.n):
            state[t.id, v] = 0

    mem = [0] * (case.k + 1)
    running = [0] * (case.k + 1)
    events = []
    ready = []
    for t in case.tasks:
        for v in range(t.n):
            if not preds[t.id][v]:
                state[t.id, v] = 1
                ready.append((t.id, v))

    total = sum(t.n for t in case.tasks)
    scheduled = 0
    tm = 1
    entries = []
    pending_cross = []
    while scheduled < total:
        # Complete kernels whose last running step was tm-1. Their inputs
        # remain allocated during this step's allocation phase.
        releases = list(pending_cross)
        pending_cross = []
        while events and events[0][0] == tm:
            f, g, tid, v = heapq.heappop(events)
            state[tid, v] = 3
            running[g] -= 1
            for e in tasks[tid].edges:
                if e[1] == v:
                    releases.append((g, e[2]))
            for w in succ[tid][v]:
                if state[tid, w] == 0 and all(state[tid, p] == 3 for p in preds[tid][w]):
                    state[tid, w] = 1
                    ready.append((tid, w))

        # Priority for ready kernels.
        def key(item):
            tid, v = item
            t = tasks[tid]
            if ready_mode == 0:
                return (-crit[tid][v], -t.dur[v], t.arrival, tid, v)
            if ready_mode == 1:
                return (t.arrival, -crit[tid][v], tid, v)
            if ready_mode == 2:
                return (-t.dur[v], -crit[tid][v], tid, v)
            return (-crit[tid][v], t.arrival, tid, v)

        ready.sort(key=key)
        deferred = []
        next_pending_cross = []
        for tid, v in ready:
            if state[tid, v] != 1:
                continue
            t = tasks[tid]
            best_g = -1
            best_cost = None
            for g in range(1, case.k + 1):
                if running[g] >= case.b:
                    continue
                cross = 0
                same = 0
                for u, w, s in t.edges:
                    if w == v:
                        if gpu_of[tid, u] == g:
                            same += s
                        else:
                            cross += s
                add = out_sum[tid][v] + cross
                if mem[g] + add > case.caps[g - 1]:
                    continue
                if gpu_mode == 0:
                    cost = (cross > 0, -same, mem[g] + add, g)
                elif gpu_mode == 1:
                    cost = (mem[g] + add, cross > 0, -same, g)
                else:
                    cost = (cross, mem[g] + add, g)
                if best_cost is None or cost < best_cost:
                    best_cost = cost
                    best_g = g
            if best_g < 0:
                deferred.append((tid, v))
                continue
            g = best_g
            cross_size = 0
            for u, w, s in t.edges:
                if w == v and gpu_of[tid, u] != g:
                    cross_size += s
                    next_pending_cross.append((gpu_of[tid, u], s))
            mem[g] += out_sum[tid][v] + cross_size
            running[g] += 1
            state[tid, v] = 2
            start[tid, v] = tm
            gpu_of[tid, v] = g
            entries.append((0, tid, v, tm, g))
            heapq.heappush(events, (tm + t.dur[v], g, tid, v))
            scheduled += 1
        ready = deferred
        for g, s in releases:
            mem[g] -= s
        pending_cross = next_pending_cross

        if scheduled >= total:
            break
        if not events:
            # Avoid an infinite loop in the prototype.
            raise RuntimeError(f"deadlock at {tm}, ready={ready[:3]}")
        tm = events[0][0]
    return entries


def main():
    cases = generate_cases(300)
    # Evaluate the explicit all-at-once subtask.
    from dataclasses import replace
    from judge import Case
    cases = [Case(c.n, c.k, c.b, c.caps, [replace(t, arrival=0) for t in c.tasks]) for c in cases]
    for rm in range(4):
        for gm in range(3):
            scores = []
            invalid = 0
            for c in cases:
                _, bv = baseline(c)
                try:
                    e = offline_schedule(c, rm, gm)
                    errs, av = validate(c, e)
                except Exception:
                    invalid += 1
                    continue
                if errs:
                    invalid += 1
                    continue
                scores.append(max((bv - av) / bv + 1, 0))
            print('ready', rm, 'gpu', gm, 'n', len(scores), 'invalid', invalid,
                  'avg', sum(scores) / len(scores) if scores else None,
                  'min', min(scores) if scores else None)


if __name__ == '__main__':
    main()
