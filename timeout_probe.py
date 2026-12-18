#!/usr/bin/env python3
import random
import subprocess
import time
from pathlib import Path


def gen_dense(path, n_tasks, k, b, nodes, edges, seed=1, dur=1, spread=0):
    rng = random.Random(seed)
    caps = [2_000_000 - i * 1000 for i in range(k)]
    lines = [f'{n_tasks} {k} {b}', ' '.join(map(str, caps))]
    arrivals = [[] for _ in range(spread + 1)]
    for tid in range(1, n_tasks + 1):
        a = rng.randint(0, spread) if spread else 0
        durations = [dur] * nodes
        es = []
        # One source, random DAG with up to edges total.
        for v in range(1, nodes):
            es.append((rng.randrange(v), v, 1))
        seen = set(es)
        while len(es) < edges:
            u = rng.randrange(nodes - 1)
            v = rng.randrange(u + 1, nodes)
            if (u, v) not in seen:
                seen.add((u, v))
                es.append((u, v, 1))
        arrivals[a].append((tid, durations, es))
    total_dur = n_tasks * nodes * dur
    for a in range(spread + total_dur + 2):
        arr = arrivals[a] if a <= spread else []
        lines.append(f'{a} {len(arr)}')
        for tid, durations, es in arr:
            lines.append(f'{tid} {nodes} {len(es)}')
            lines.append(' '.join(map(str, durations)))
            for u, v, s in es:
                lines.append(f'{u+1} {v+1} {s}')
    Path(path).write_text('\n'.join(lines) + '\n', encoding='utf-8')


def run(exe, inp, timeout=30):
    data = Path(inp).read_text(encoding='utf-8')
    t0 = time.perf_counter()
    try:
        p = subprocess.run([exe], input=data, text=True, capture_output=True, timeout=timeout, cwd='.')
        return p.returncode, round(time.perf_counter() - t0, 4), len(p.stdout), p.stderr[:200]
    except subprocess.TimeoutExpired:
        return 'timeout', round(time.perf_counter() - t0, 4), 0, ''


if __name__ == '__main__':
    cases = [
        ('dense_1_1_1', 1, 1, 1, 500, 1000, 0),
        ('dense_20_1_1', 20, 1, 1, 500, 1000, 0),
        ('dense_50_2_1', 50, 2, 1, 500, 1000, 0),
        ('dense_100_8_16', 100, 8, 16, 300, 1000, 0),
        ('dense_200_2_64', 200, 2, 64, 160, 1000, 0),
        ('dense_200_64_128', 200, 64, 128, 160, 1000, 0),
        ('dense_20_1_1_spread', 20, 1, 1, 500, 1000, 1000),
    ]
    for name, n, k, b, nodes, edges, spread in cases:
        inp = name + '.in'
        gen_dense(inp, n, k, b, nodes, edges, spread=spread)
        print(inp, run('./Solution.exe', inp, timeout=30))
