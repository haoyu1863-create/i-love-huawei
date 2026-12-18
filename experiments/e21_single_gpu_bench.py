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


def k1_online(cases):
    return [c for c in cases if c.k == 1 and any(t.arrival != 0 for t in c.tasks)]


def make_k1_case(n, b, seed, spread=True, stress=False):
    rng = random.Random(seed)
    tasks = []
    for tid in range(1, n + 1):
        nv = 16 if stress else rng.randint(1, 30)
        dur = [rng.randint(1, 20 if stress else 12) for _ in range(nv)]
        edges = [(rng.randrange(v), v, rng.randint(1, 100 if stress else 8))
                 for v in range(1, nv)]
        if stress:
            arrival = 0 if tid < n else 1
        else:
            arrival = rng.randint(0, 100) if spread else 0
        tasks.append(Task(tid, arrival, dur, edges))
    return Case(n, 1, b, [1_000_000 if stress else 100_000], tasks)


def build_benchmark_suites():
    base = build_suites()
    target = {
        "random_online_k1": k1_online(base["random_online"]),
        "tree_online_k1": k1_online(base["tree_online"]),
        "online_patterns_k1": k1_online(gen_online_patterns()),
    }
    for seed in (20261218, 20261219):
        review = build_review_suites(seed)
        for name, cases in review.items():
            target[f"review_{seed}_{name}_k1"] = k1_online(cases)

    controls = {
        "random_online_control": base["random_online"],
        "tree_online_control": base["tree_online"],
        "all_at_once_control": base["all_at_once"],
        "tree_all_at_once_control": base["tree_all_at_once"],
        "online_patterns_control": gen_online_patterns(),
    }
    large = {}
    for b in range(1, 9):
        large[f"k1_large_b{b}"] = [
            make_k1_case(60, b, 21000 + b * 2),
            make_k1_case(200, b, 21001 + b * 2),
        ]
    stress = {
        "k1_stress_b1_n2000": [parse_case(ROOT / "e13_stress_n2000_k1_b1.in")],
        "k1_stress_b8_n2000": [make_k1_case(2000, 8, 21002, stress=True)],
    }
    return target, controls, large, stress


def summarize(rows):
    valid = [r for r in rows if r["valid"]]
    scores = [r["score"] for r in valid if r.get("score") is not None]
    deltas = [r["score_delta_vs_current"] for r in valid
              if r.get("score_delta_vs_current") is not None]
    relative = [r["relative_value_delta_vs_current"] for r in valid
                if r.get("relative_value_delta_vs_current") is not None]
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
        "runtime_avg": sum(r["seconds"] for r in rows) / len(rows) if rows else None,
        "runtime_max": max((r["seconds"] for r in rows), default=None),
        "current_runtime_max": max((r["current_seconds"] for r in rows), default=None),
    }


def evaluate_group(group_name, cases, current_exe, candidate_exe, timeout, need_published=True):
    rows = []
    for index, case in enumerate(cases):
        published = None
        if need_published:
            try:
                _, published = baseline(case)
            except RuntimeError:
                published = None
        row = {
            "group": group_name,
            "index": index,
            "tasks": case.n,
            "gpus": case.k,
            "concurrency": case.b,
            "kernels": sum(t.n for t in case.tasks),
            "edges": sum(len(t.edges) for t in case.tasks),
            "published_baseline": published,
        }
        values = {}
        for label, exe in (("current", current_exe), ("candidate", candidate_exe)):
            started = time.perf_counter()
            try:
                entries, stderr = run_solver([exe], case, timeout=timeout)
                elapsed = time.perf_counter() - started
                errors, value = validate(case, entries)
                row[f"{label}_seconds"] = elapsed
                row[f"{label}_valid"] = not errors
                row[f"{label}_errors"] = errors[:5]
                row[f"{label}_stderr"] = stderr[:500]
                values[label] = value
            except Exception as exc:
                row[f"{label}_seconds"] = time.perf_counter() - started
                row[f"{label}_valid"] = False
                row[f"{label}_errors"] = [str(exc)]
                row[f"{label}_stderr"] = ""
                values[label] = None
        row["valid"] = row["current_valid"] and row["candidate_valid"]
        row["seconds"] = row["candidate_seconds"]
        row["current_seconds"] = row["current_seconds"]
        row["current_value"] = values["current"]
        row["candidate_value"] = values["candidate"]
        if row["valid"] and published:
            row["score"] = max((published - values["candidate"]) / published + 1, 0)
            row["current_score"] = max((published - values["current"]) / published + 1, 0)
            row["score_delta_vs_current"] = row["score"] - row["current_score"]
        else:
            row["score"] = None
            row["current_score"] = None
            row["score_delta_vs_current"] = None
        if row["valid"]:
            row["relative_value_delta_vs_current"] = (
                (values["current"] - values["candidate"]) / values["current"]
                if values["current"] else 0.0
            )
        else:
            row["relative_value_delta_vs_current"] = None
        rows.append(row)
    return {"summary": summarize(rows), "rows": rows}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--current", default=str(ROOT / "Solution.exe"))
    parser.add_argument("--candidate", default=str(ROOT / "e21_solution.exe"))
    parser.add_argument("--output", default=str(ROOT / "e21_benchmark_results.json"))
    parser.add_argument("--timeout", type=float, default=1.0)
    parser.add_argument("--quick", action="store_true")
    args = parser.parse_args()

    target, controls, large, stress = build_benchmark_suites()
    if args.quick:
        target = {k: v[:12] for k, v in target.items()}
        controls = {k: v[:12] for k, v in controls.items()}
        large = {k: v[:1] for k, v in large.items()}
        stress = {k: v[:1] for k, v in stress.items()}

    report = {
        "current": args.current,
        "candidate": args.candidate,
        "timeout_seconds": args.timeout,
        "groups": {},
    }
    groups = {}
    groups.update({f"target/{k}": v for k, v in target.items()})
    groups.update({f"control/{k}": v for k, v in controls.items()})
    groups.update({f"large/{k}": v for k, v in large.items()})
    groups.update({f"stress/{k}": v for k, v in stress.items()})
    for name, cases in groups.items():
        print(f"running {name}: {len(cases)} cases", flush=True)
        result = evaluate_group(
            name, cases, args.current, args.candidate, args.timeout,
            need_published=not name.startswith("stress/"),
        )
        report["groups"][name] = result
        print(json.dumps({"group": name, **result["summary"]}), flush=True)
        Path(args.output).write_text(
            json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8"
        )

    target_rows = [r for k, v in report["groups"].items() if k.startswith("target/")
                   for r in v["rows"]]
    report["target_total"] = summarize(target_rows)
    report["candidate_runtime_max"] = max(
        (r["candidate_seconds"] for v in report["groups"].values() for r in v["rows"]),
        default=None,
    )
    report["candidate_over_1s"] = sum(
        r["candidate_seconds"] > 1.0
        for v in report["groups"].values() for r in v["rows"]
    )
    Path(args.output).write_text(
        json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8"
    )
    print(json.dumps({
        "target_total": report["target_total"],
        "candidate_runtime_max": report["candidate_runtime_max"],
        "candidate_over_1s": report["candidate_over_1s"],
        "output": args.output,
    }), flush=True)


if __name__ == "__main__":
    main()
