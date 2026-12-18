#!/usr/bin/env python3
import argparse
import collections
import dataclasses
import heapq
import random
import subprocess
import sys
from pathlib import Path


@dataclasses.dataclass
class Task:
    id: int
    arrival: int
    dur: list
    edges: list  # (u, v, size), 0-based nodes

    @property
    def n(self):
        return len(self.dur)

    @property
    def total_tensor(self):
        return sum(s for _, _, s in self.edges)


@dataclasses.dataclass
class Case:
    n: int
    k: int
    b: int
    caps: list
    tasks: list

    @property
    def tmax(self):
        return max(t.arrival for t in self.tasks) + sum(sum(t.dur) for t in self.tasks)


def validate(case: Case, entries: list):
    """entries: (output_time, task_id, node, start, gpu), nodes 0-based."""
    errors = []
    by_key = {}
    task_by_id = {t.id: t for t in case.tasks}
    total_kernels = sum(t.n for t in case.tasks)
    if len(entries) != total_kernels:
        errors.append(f"expected {total_kernels} entries, got {len(entries)}")
    for out_t, tid, v, s, g in entries:
        if tid not in task_by_id:
            errors.append(f"unknown task {tid}")
            continue
        t = task_by_id[tid]
        if not (0 <= v < t.n):
            errors.append(f"bad node {tid}:{v}")
            continue
        if not (out_t < s <= case.tmax):
            errors.append(f"bad start {tid}:{v} s={s} out_t={out_t} tmax={case.tmax}")
        if not (1 <= g <= case.k):
            errors.append(f"bad gpu {tid}:{v} g={g}")
        key = (tid, v)
        if key in by_key:
            errors.append(f"duplicate {tid}:{v}")
        by_key[key] = (s, g)
    for t in case.tasks:
        for v in range(t.n):
            if (t.id, v) not in by_key:
                errors.append(f"missing {t.id}:{v}")
        for u, v, _ in t.edges:
            if (t.id, u) in by_key and (t.id, v) in by_key:
                su, _ = by_key[(t.id, u)]
                sv, _ = by_key[(t.id, v)]
                if su + t.dur[u] > sv:
                    errors.append(f"dependency {t.id}:{u}->{t.id}:{v} ({su}+{t.dur[u]}>{sv})")
    if errors:
        return errors, None

    # Per-GPU events: positive memory, negative memory, concurrency delta, description
    events = [collections.defaultdict(lambda: [0, 0, 0, []]) for _ in range(case.k + 1)]
    for t in case.tasks:
        for v in range(t.n):
            s, g = by_key[(t.id, v)]
            f = s + t.dur[v]
            events[g][s][2] += 1
            events[g][f][2] -= 1
            events[g][s][3].append(f"start {t.id}:{v}")
            events[g][f][3].append(f"end {t.id}:{v}")
        for u, v, sz in t.edges:
            su, gu = by_key[(t.id, u)]
            sv, gv = by_key[(t.id, v)]
            fv = sv + t.dur[v] - 1
            if gu == gv:
                # Same-GPU tensor memory is continuous from producer start
                # through the consumer's last execution step.
                events[gu][su][0] += sz
                events[gu][fv][1] -= sz
            else:
                # Copy allocation and source deallocation happen when the
                # consumer starts; allocations are checked before releases.
                events[gu][su][0] += sz
                events[gu][sv][1] -= sz
                # Copy is consumer input during its execution.
                events[gv][sv][0] += sz
                events[gv][fv][1] -= sz
    for g in range(1, case.k + 1):
        mem = conc = 0
        for tm in sorted(events[g]):
            pos, neg, dc, desc = events[g][tm]
            mem += pos
            conc += dc
            if mem < 0 or conc < 0:
                errors.append(f"negative resource at gpu {g} time {tm}: mem={mem} conc={conc}")
                break
            if mem > case.caps[g - 1]:
                errors.append(f"memory overflow gpu {g} time {tm}: {mem}>{case.caps[g-1]} {desc}")
                break
            if conc > case.b:
                errors.append(f"concurrency overflow gpu {g} time {tm}: {conc}>{case.b} {desc}")
                break
            mem += neg
            if mem < 0:
                errors.append(f"negative memory after release at gpu {g} time {tm}: {mem}")
                break
            if mem > case.caps[g - 1]:
                errors.append(f"memory overflow after release at gpu {g} time {tm}: {mem}>{case.caps[g-1]} {desc}")
                break
        if errors:
            break
    if errors:
        return errors, None

    total_latency = 0
    makespan = 0
    max_first = 0
    for t in case.tasks:
        ends = [by_key[(t.id, v)][0] + t.dur[v] - 1 for v in range(t.n)]
        starts = [by_key[(t.id, v)][0] for v in range(t.n)]
        c = max(ends)
        total_latency += c - t.arrival
        makespan = max(makespan, c)
        max_first = max(max_first, min(starts) - t.arrival)
    return [], total_latency + makespan + max_first


def baseline(case: Case):
    """Direct implementation of the published baseline; returns entries and V."""
    tasks = {t.id: t for t in case.tasks}
    arrivals = collections.defaultdict(list)
    for t in case.tasks:
        arrivals[t.arrival].append(t)
    waiting = []
    assigned = {}
    reserved = [0] * (case.k + 1)
    queues = [collections.deque() for _ in range(case.k + 1)]
    state = {}  # (tid,v) -> 0 waiting,1 ready,2 running,3 done
    running = []  # (finish, gpu, tid, v)
    entries = []
    scheduled = set()
    total = sum(t.n for t in case.tasks)
    t = 0
    while len(entries) < total and t <= case.tmax + 1:
        waiting.extend(arrivals.get(t, []))
        waiting.sort(key=lambda x: (x.total_tensor, x.id))
        still = []
        for task in waiting:
            chosen = None
            for g in range(case.k, 0, -1):
                if case.caps[g - 1] - reserved[g] >= task.total_tensor:
                    chosen = g
                    break
            if chosen is None:
                still.append(task)
            else:
                assigned[task.id] = chosen
                reserved[chosen] += task.total_tensor
                for v in range(task.n):
                    state[(task.id, v)] = 0
        waiting = still

        # Release input-tensor reservations for kernels that stopped at t.
        for task in case.tasks:
            if task.id not in assigned:
                continue
            g = assigned[task.id]
            for v in range(task.n):
                if state[(task.id, v)] == 3:
                    continue
                # Running kernels are detected by their finish time.
        # A kernel whose finish time is t+1 has just completed its last
        # execution step at time t, so its inputs can be released now.
        while running and running[0][0] == t + 1:
            f, g, tid, v = heapq.heappop(running)
            task = tasks[tid]
            state[(tid, v)] = 3
            in_sum = sum(sz for u, w, sz in task.edges if w == v)
            reserved[g] -= in_sum
            for u, w, sz in task.edges:
                if u == v and state[(tid, w)] == 0:
                    pred_done = all(state[(tid, p)] == 3 for p, q, _ in task.edges if q == w)
                    if pred_done:
                        state[(tid, w)] = 1
                        queues[g].append((tid, w))
        # A source kernel is ready immediately after task admission.
        for task in case.tasks:
            if task.id not in assigned or task.id in getattr(baseline, "_sources_done", set()):
                continue
        # Simpler: scan all waiting nodes and enqueue newly ready ones.
        for task in case.tasks:
            if task.id not in assigned:
                continue
            g = assigned[task.id]
            for v in range(task.n):
                if state[(task.id, v)] == 0:
                    preds = [p for p, q, _ in task.edges if q == v]
                    if all(state[(task.id, p)] == 3 for p in preds):
                        state[(task.id, v)] = 1
                        queues[g].append((task.id, v))
        # Launch up to B per GPU for t+1, accounting for kernels still running.
        running_at_next = [0] * (case.k + 1)
        for f, g, tid, v in running:
            if f > t + 1:
                running_at_next[g] += 1
        for g in range(1, case.k + 1):
            count = 0
            while queues[g] and running_at_next[g] < case.b:
                tid, v = queues[g].popleft()
                if state[(tid, v)] != 1:
                    continue
                state[(tid, v)] = 2
                entries.append((t, tid, v, t + 1, g))
                scheduled.add((tid, v))
                heapq.heappush(running, (t + 1 + tasks[tid].dur[v], g, tid, v))
                running_at_next[g] += 1
                count += 1
        t += 1
    errs, value = validate(case, entries)
    if errs:
        raise RuntimeError("baseline invalid: " + "; ".join(errs[:5]))
    return entries, value


def run_solver(cmd: list, case: Case, timeout=10):
    max_a = max(t.arrival for t in case.tasks)
    arrivals = collections.defaultdict(list)
    for task in case.tasks:
        arrivals[task.arrival].append(task)
    lines = [f"{case.n} {case.k} {case.b}", " ".join(map(str, case.caps))]
    for tm in range(case.tmax + 1):
        arr = arrivals.get(tm, [])
        lines.append(f"{tm} {len(arr)}")
        for t in arr:
            lines.append(f"{t.id} {t.n} {len(t.edges)}")
            lines.append(" ".join(map(str, t.dur)))
            for u, v, sz in t.edges:
                lines.append(f"{u+1} {v+1} {sz}")
    data = "\n".join(lines) + "\n"
    proc = subprocess.run(cmd, input=data, text=True, capture_output=True, timeout=timeout, cwd=str(Path(__file__).parent))
    if proc.returncode != 0:
        raise RuntimeError(f"solver exit {proc.returncode}: {proc.stderr[:2000]}")
    out = proc.stdout.strip().splitlines()
    entries = []
    pos = 0
    for tm in range(case.tmax + 1):
        if pos >= len(out):
            break
        try:
            cnt = int(out[pos].strip())
        except ValueError:
            raise RuntimeError(f"bad output count at step {tm}: {out[pos]!r}")
        pos += 1
        for _ in range(cnt):
            if pos >= len(out):
                raise RuntimeError("truncated output")
            parts = out[pos].strip().split()
            pos += 1
            if len(parts) != 4:
                raise RuntimeError(f"bad entry: {out[pos-1]!r}")
            tid, v, s, g = map(int, parts)
            entries.append((tm, tid, v - 1, s, g))
    if pos != len(out):
        raise RuntimeError(f"extra output lines: {out[pos:pos+3]}")
    return entries, proc.stderr


def official_case():
    return Case(2, 1, 2, [5], [
        Task(1, 0, [1, 1, 2], [(0, 1, 1), (0, 2, 1), (1, 2, 1)]),
        Task(2, 1, [2, 1], [(0, 1, 3)]),
    ])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--solver")
    ap.add_argument("--case")
    ap.add_argument("--random", type=int, default=0)
    ap.add_argument("--seed", type=int, default=1)
    args = ap.parse_args()
    cases = [official_case()]
    rng = random.Random(args.seed)
    for ci in range(args.random):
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
    for i, case in enumerate(cases):
        be, bv = baseline(case)
        if args.solver:
            entries, stderr = run_solver(args.solver.split(), case)
            errs, value = validate(case, entries)
            if errs:
                print(f"case {i}: INVALID: {'; '.join(errs[:8])}")
                if stderr:
                    print(stderr[:2000])
                return 1
            score = max((bv - value) / bv + 1, 0) if bv else 1
            print(f"case {i}: V={value} baseline={bv} score={score:.4f}")
        else:
            print(f"case {i}: baseline={bv}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
