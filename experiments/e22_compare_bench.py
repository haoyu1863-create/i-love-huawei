#!/usr/bin/env python3
import argparse
import json
import random
import time
from pathlib import Path

from advanced_bench import build_suites
from judge import Case, Task, baseline, run_solver, validate
from online_patterns import gen_online_patterns
from review_bench import build_review_suites
from validate_stress import parse_case

ROOT = Path(__file__).resolve().parent


def small_multi(cases):
    return [c for c in cases if c.n <= 12 and 2 <= c.k <= 6 and c.b <= 4]


def make_final_burst(nv, seed, k=6, b=4, extra_edges=0):
    rng = random.Random(seed)
    tasks = []
    for tid in range(1, 13):
        dur = [rng.randint(1, 3) for _ in range(nv)]
        edges = [(rng.randrange(v), v, rng.randint(1, 3)) for v in range(1, nv)]
        have = set(edges)
        while extra_edges and len(edges) < nv - 1 + extra_edges:
            v = rng.randrange(1, nv)
            e = (rng.randrange(v), v, rng.randint(1, 3))
            if e not in have:
                have.add(e)
                edges.append(e)
        edges.sort()
        tasks.append(Task(tid, 1, dur, edges))
    total = max(sum(s for _, _, s in t.edges) for t in tasks)
    return Case(12, k, b, [total + 20] * k, tasks)


def build_groups():
    base = build_suites()
    patterns = gen_online_patterns()
    target = {
        "random_small_multi": small_multi(base["random_online"]),
        "tree_small_multi": small_multi(base["tree_online"]),
        "patterns_small_multi": small_multi(patterns),
    }
    controls = {
        "random_online_full": base["random_online"],
        "tree_online_full": base["tree_online"],
        "online_patterns_full": patterns,
        "random_all_at_once_full": base["all_at_once"],
        "tree_all_at_once_full": base["tree_all_at_once"],
    }
    for seed in (20261218, 20261219):
        review = build_review_suites(seed)
        for name, cases in review.items():
            target[f"review_{seed}_{name}_small_multi"] = small_multi(cases)
            controls[f"review_{seed}_{name}_full"] = cases
    stress = {
        "e13_n2000_k1_b1": [parse_case(ROOT / "e13_stress_n2000_k1_b1.in")],
        "e22_final_burst_12x240_k6_b4": [make_final_burst(240, 22001)],
        "e22_final_burst_12x240_extra": [make_final_burst(240, 22002, extra_edges=120)],
        "e22_final_burst_12x30_k6_b4": [
            make_final_burst(30, 22010 + i, extra_edges=20) for i in range(20)
        ],
    }
    return target, controls, stress


def summarize(rows):
    valid = [r for r in rows if r["valid"]]
    scores = [r["score"] for r in valid if r["score"] is not None]
    deltas = [r["score_delta_vs_current"] for r in valid if r["score_delta_vs_current"] is not None]
    relative = [r["relative_value_delta_vs_current"] for r in valid
                if r["relative_value_delta_vs_current"] is not None]
    return {
        "cases": len(rows),
        "valid": len(valid),
        "invalid": len(rows) - len(valid),
        "score_avg": sum(scores) / len(scores) if scores else None,
        "score_delta_vs_current_avg": sum(deltas) / len(deltas) if deltas else None,
        "relative_value_delta_vs_current_avg": sum(relative) / len(relative) if relative else None,
        "win_tie_loss": {
            "win": sum(d > 1e-12 for d in deltas),
            "tie": sum(abs(d) <= 1e-12 for d in deltas),
            "loss": sum(d < -1e-12 for d in deltas),
        },
        "runtime_avg": sum(r["candidate_seconds"] for r in rows) / len(rows) if rows else None,
        "runtime_max": max((r["candidate_seconds"] for r in rows), default=None),
        "current_runtime_max": max((r["current_seconds"] for r in rows), default=None),
        "candidate_over_1s": sum(r["candidate_seconds"] > 1.0 for r in rows),
    }


def evaluate_group(name, cases, current, candidate, timeout, need_published):
    rows = []
    arrivals = {t.id: t.arrival for t in cases[0].tasks} if cases else {}
    for index, case in enumerate(cases):
        arrivals = {t.id: t.arrival for t in case.tasks}
        published = None
        if need_published:
            try:
                _, published = baseline(case)
            except RuntimeError:
                pass
        row = {
            "group": name, "index": index, "tasks": case.n, "gpus": case.k,
            "concurrency": case.b, "kernels": sum(t.n for t in case.tasks),
            "edges": sum(len(t.edges) for t in case.tasks), "published_baseline": published,
        }
        values = {}
        for label, exe in (("current", current), ("candidate", candidate)):
            started = time.perf_counter()
            try:
                entries, stderr = run_solver([exe], case, timeout=timeout)
                elapsed = time.perf_counter() - started
                errors, value = validate(case, entries)
                online_errors = [f"task {tid} emitted at {out_t} before arrival {arrivals[tid]}"
                                 for out_t, tid, _, _, _ in entries if out_t < arrivals[tid]]
                errors = (errors + online_errors)[:5]
                row[f"{label}_seconds"] = elapsed
                row[f"{label}_valid"] = not errors
                row[f"{label}_errors"] = errors
                row[f"{label}_stderr"] = stderr[:500]
                values[label] = value
            except Exception as exc:
                row[f"{label}_seconds"] = time.perf_counter() - started
                row[f"{label}_valid"] = False
                row[f"{label}_errors"] = [str(exc)]
                row[f"{label}_stderr"] = ""
                values[label] = None
        row["valid"] = row["current_valid"] and row["candidate_valid"]
        row["current_value"] = values["current"]
        row["candidate_value"] = values["candidate"]
        if row["valid"] and published:
            row["score"] = max((published - values["candidate"]) / published + 1, 0)
            row["current_score"] = max((published - values["current"]) / published + 1, 0)
            row["score_delta_vs_current"] = row["score"] - row["current_score"]
        else:
            row["score"] = row["current_score"] = row["score_delta_vs_current"] = None
        row["relative_value_delta_vs_current"] = (
            (values["current"] - values["candidate"]) / values["current"]
            if row["valid"] and values["current"] else 0.0 if row["valid"] else None
        )
        rows.append(row)
    return {"summary": summarize(rows), "rows": rows}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--current", default=str(ROOT / "Solution.exe"))
    ap.add_argument("--candidate", default=str(ROOT / "e22_solution.exe"))
    ap.add_argument("--output", default=str(ROOT / "e22_benchmark_results.json"))
    ap.add_argument("--timeout", type=float, default=1.0)
    ap.add_argument("--only", default="")
    args = ap.parse_args()
    target, controls, stress = build_groups()
    groups = {}
    groups.update({f"target/{k}": v for k, v in target.items()})
    groups.update({f"control/{k}": v for k, v in controls.items()})
    groups.update({f"stress/{k}": v for k, v in stress.items()})
    report = {"current": args.current, "candidate": args.candidate,
              "timeout_seconds": args.timeout, "groups": {}}
    for name, cases in groups.items():
        if args.only and args.only not in name:
            continue
        print(f"running {name}: {len(cases)} cases", flush=True)
        result = evaluate_group(name, cases, args.current, args.candidate,
                                args.timeout, not name.startswith("stress/"))
        report["groups"][name] = result
        Path(args.output).write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
        print(json.dumps({"group": name, **result["summary"]}), flush=True)
    all_rows = [r for g in report["groups"].values() for r in g["rows"]]
    report["overall"] = summarize(all_rows)
    report["candidate_runtime_max"] = max((r["candidate_seconds"] for r in all_rows), default=None)
    report["candidate_over_1s"] = sum(r["candidate_seconds"] > 1.0 for r in all_rows)
    Path(args.output).write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
    print(json.dumps({"overall": report["overall"], "candidate_runtime_max": report["candidate_runtime_max"],
                      "candidate_over_1s": report["candidate_over_1s"], "output": args.output}), flush=True)


if __name__ == "__main__":
    main()
