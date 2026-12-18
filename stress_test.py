#!/usr/bin/env python3
import random
import subprocess
import time
from pathlib import Path


def gen(path, n=2000, k=64, b=128, nodes=16, spread=False, seed=1):
    rng = random.Random(seed)
    caps = [2_000_000 - i * 100 for i in range(k)]
    lines = [f'{n} {k} {b}', ' '.join(map(str, caps))]
    max_a = 1000 if spread else 0
    arrivals = [[] for _ in range(max_a + 1)]
    for tid in range(1, n + 1):
        a = rng.randint(0, max_a) if spread else 0
        dur = [rng.randint(1, 20) for _ in range(nodes)]
        edges = []
        for v in range(1, nodes):
            edges.append((rng.randrange(v), v, rng.randint(1, 100)))
        for v in range(2, nodes):
            for u in range(v):
                if rng.random() < 0.03:
                    edges.append((u, v, rng.randint(1, 100)))
        arrivals[a].append((tid, dur, edges))
    for a, arr in enumerate(arrivals):
        lines.append(f'{a} {len(arr)}')
        for tid, dur, edges in arr:
            lines.append(f'{tid} {nodes} {len(edges)}')
            lines.append(' '.join(map(str, dur)))
            for u, v, s in edges:
                lines.append(f'{u+1} {v+1} {s}')
    total_dur = sum(sum(d) for arr in arrivals for _, d, _ in arr)
    for a in range(max_a + 1, max_a + total_dur + 2):
        lines.append(f'{a} 0')
    Path(path).write_text('\n'.join(lines) + '\n', encoding='utf-8')


def run(exe, inp, timeout=60):
    data = Path(inp).read_text(encoding='utf-8')
    t0 = time.perf_counter()
    try:
        p = subprocess.run([exe], input=data, text=True, capture_output=True, timeout=timeout, cwd='.')
        dt = time.perf_counter() - t0
        return p.returncode, dt, len(p.stdout), p.stderr[:500]
    except subprocess.TimeoutExpired:
        return 'timeout', time.perf_counter() - t0, 0, ''


if __name__ == '__main__':
    gen('stress_k64.in', n=2000, k=64, b=128, nodes=16, spread=False)
    gen('stress_k2.in', n=2000, k=2, b=128, nodes=16, spread=False)
    gen('stress_k8.in', n=2000, k=8, b=128, nodes=16, spread=False)
    gen('stress_k1.in', n=2000, k=1, b=128, nodes=16, spread=False)
    gen('stress_spread.in', n=500, k=8, b=32, nodes=16, spread=True)
    for inp in ['stress_k64.in', 'stress_k2.in', 'stress_k8.in', 'stress_k1.in', 'stress_spread.in']:
        for exe in ['./Solution_v2.exe', './v5_p8_o0.exe', './v3_s6.exe']:
            print(inp, exe, run(exe, inp, timeout=120))
