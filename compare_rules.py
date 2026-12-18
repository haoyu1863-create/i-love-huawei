#!/usr/bin/env python3
from analyze_case import generate_cases
from judge import baseline, run_solver, validate

cases = generate_cases(300)
rows = []
for i, c in enumerate(cases):
    _, bv = baseline(c)
    vals = {}
    for name, exe in [('r', './v5_p8_o0.exe'), ('a', './v3_s6.exe')]:
        e, _ = run_solver([exe], c)
        err, av = validate(c, e)
        vals[name] = max((bv-av)/bv+1, 0) if not err else -1
    totals = [sum(s for _, _, s in t.edges) for t in c.tasks]
    works = [sum(t.dur) for t in c.tasks]
    spread = max(t.arrival for t in c.tasks) - min(t.arrival for t in c.tasks)
    rows.append((i, c, vals, totals, works, spread))

print('Cases where adaptive beats rolling by >0.08:')
for i, c, v, totals, works, spread in rows:
    if v['a'] - v['r'] > 0.08:
        print(i, 'K', c.k, 'N', c.n, 'B', c.b, 'caps', c.caps, 'spread', spread,
              'totals', totals, 'works', works, 'r', round(v['r'],3), 'a', round(v['a'],3))
print('\nCases where rolling beats adaptive by >0.15:')
for i, c, v, totals, works, spread in rows:
    if v['r'] - v['a'] > 0.15:
        print(i, 'K', c.k, 'N', c.n, 'B', c.b, 'caps', c.caps, 'spread', spread,
              'totals', totals, 'works', works, 'r', round(v['r'],3), 'a', round(v['a'],3))
