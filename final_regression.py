#!/usr/bin/env python3
import argparse
import subprocess
import time
from pathlib import Path

from judge import validate
from validate_stress import parse_case


def run_raw(cmd, path, case, timeout):
    data = path.read_text(encoding='utf-8')
    proc = subprocess.run(cmd, input=data, text=True, capture_output=True,
                          timeout=timeout, cwd=str(Path(__file__).parent))
    if proc.returncode != 0:
        raise RuntimeError(proc.stderr[:500])
    out = proc.stdout.strip().splitlines()
    entries = []
    pos = 0
    for tm in range(case.tmax + 1):
        if pos >= len(out):
            break
        cnt = int(out[pos].strip())
        pos += 1
        for _ in range(cnt):
            tid, v, s, g = map(int, out[pos].strip().split())
            pos += 1
            entries.append((tm, tid, v - 1, s, g))
    if pos != len(out):
        raise RuntimeError('extra output')
    return entries


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('solver')
    ap.add_argument('--limit', type=float, default=1.0)
    args = ap.parse_args()
    probes = [
        'official.in',
        'stress_k1.in', 'stress_k2.in', 'stress_k8.in', 'stress_k16.in',
        'stress_k32.in', 'stress_k64.in', 'spread2000_k16.in',
        'spread2000_k64.in', 'stress_spread.in', 'dense_200_64_128.in',
        'long_1_1.in', 'long_20_1.in', 'maxedges_711_64.in',
        'maxedges_1000_8.in', 'dense_50_2_1.in', 'dense_100_8_16.in',
        'tree_shape_worst1.in', 'tree_shape_worst2.in',
        'e13_wait_stress.in', 'e13_wait_stress_online.in',
    ]
    failed = []
    for name in probes:
        path = Path(name)
        if not path.exists():
            continue
        case = parse_case(path)
        t0 = time.perf_counter()
        try:
            entries = run_raw([args.solver], path, case, timeout=max(5, int(args.limit * 5)))
            elapsed = time.perf_counter() - t0
            errors, value = validate(case, entries)
        except Exception as exc:
            elapsed = time.perf_counter() - t0
            errors, value = [str(exc)], None
        ok = not errors and elapsed <= args.limit
        print(name, 'ok' if ok else 'FAIL', 'seconds', round(elapsed, 4),
              'entries', len(entries) if 'entries' in locals() else 0,
              'errors', errors[:2])
        if not ok:
            failed.append(name)
    if failed:
        raise SystemExit('failed: ' + ', '.join(failed))


if __name__ == '__main__':
    main()
