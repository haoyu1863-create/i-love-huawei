#!/usr/bin/env python3
"""E28 fresh target/control/stress benchmark with exact judge validation."""
import argparse
import json
import random
import statistics
import time
from pathlib import Path

from advanced_bench import build_suites
from analyze_case import generate_cases
from judge import Case, Task, baseline, run_solver, validate
from online_patterns import gen_online_patterns
from review_bench import build_review_suites
from tree_bench import gen_tree_cases
from e28_train import dispatch_info, features, generate_case

ROOT = Path(__file__).resolve().parent
STRATEGIES = ("current", "rolling", "adaptive")


def run_binary(exe, case, timeout):
    started = time.perf_counter()
    try:
        entries, stderr = run_solver([str(exe)], case, timeout=timeout)
        elapsed = time.perf_counter() - started
        errors, value = validate(case, entries)
        return {"valid": not errors, "errors": errors[:5], "value": value,
                "seconds": elapsed, "stderr": stderr[:300]}
    except Exception as exc:
        return {"valid": False, "errors": [str(exc)], "value": None,
                "seconds": time.perf_counter() - started, "stderr": ""}


def score_of(base_value, value):
    return max((base_value - value) / base_value + 1, 0) if base_value else 1.0


def summarize(rows):
    valid = [r for r in rows if r["candidate"]["valid"]]
    scored = [r for r in valid if r.get("score") is not None]
    deltas = [r["score_delta_vs_current"] for r in scored]
    relative = [r["relative_value_delta_vs_current"] for r in valid
                if r.get("relative_value_delta_vs_current") is not None]
    return {
        "cases": len(rows), "valid": len(valid), "invalid": len(rows) - len(valid),
        "current_invalid": sum(not r["current"]["valid"] for r in rows),
        "scored": len(scored),
        "score_avg": statistics.fmean(r["score"] for r in scored) if scored else None,
        "current_score_avg": statistics.fmean(r["current_score"] for r in scored) if scored else None,
        "score_delta_vs_current_avg": statistics.fmean(deltas) if deltas else None,
        "relative_value_delta_vs_current_avg": statistics.fmean(relative) if relative else None,
        "win_tie_loss": {"win": sum(d > 1e-12 for d in deltas),
                         "tie": sum(abs(d) <= 1e-12 for d in deltas),
                         "loss": sum(d < -1e-12 for d in deltas)},
        "below_published_baseline": sum(r["score"] < 1.0 for r in scored),
        "candidate_runtime_avg": statistics.fmean(r["candidate"]["seconds"] for r in rows) if rows else None,
        "candidate_runtime_max": max((r["candidate"]["seconds"] for r in rows), default=None),
        "current_runtime_max": max((r["current"]["seconds"] for r in rows), default=None),
        "runs_over_1s": sum(r[s]["seconds"] > 1.0 for r in rows for s in ("current", "candidate")),
    }


def compare_case(candidate, current, case, index, group, timeout, published=True):
    base_value = None
    if published:
        try:
            _, base_value = baseline(case)
        except RuntimeError:
            base_value = None
    cur = run_binary(current, case, timeout)
    cand = run_binary(candidate, case, timeout)
    row = {"group": group, "index": index, "n": case.n, "k": case.k, "b": case.b,
           "caps": case.caps, "kernels": sum(t.n for t in case.tasks),
           "edges": sum(len(t.edges) for t in case.tasks),
           "published_baseline": base_value, "current": cur, "candidate": cand,
           "dispatch": dispatch_info(case)}
    if cur["valid"] and cand["valid"]:
        row["relative_value_delta_vs_current"] = (
            (cur["value"] - cand["value"]) / cur["value"] if cur["value"] else 0.0)
    else:
        row["relative_value_delta_vs_current"] = None
    if base_value and cur["valid"] and cand["valid"]:
        row["score"] = score_of(base_value, cand["value"])
        row["current_score"] = score_of(base_value, cur["value"])
        row["score_delta_vs_current"] = row["score"] - row["current_score"]
    else:
        row["score"] = row["current_score"] = row["score_delta_vs_current"] = None
    return row


def run_target(args, tree):
    rng = random.Random(args.seed)
    rows = []
    for index in range(args.count):
        case = generate_case(rng, index)
        row = compare_case(Path(args.candidate), Path(args.current), case, index,
                           "target_all", args.timeout, published=True)
        row["features"] = features(case)
        invoked = row["dispatch"]["e28_eligible"]
        row["selector_invoked"] = invoked
        if invoked:
            from e28_fit_tree import predict
            row["selected_strategy"] = predict(tree, row["features"])
        else:
            row["selected_strategy"] = "current"
        rows.append(row)
        if (index + 1) % 50 == 0:
            print("target", index + 1, json.dumps(summarize(rows), sort_keys=True), flush=True)
    filters = {
        "target_all": lambda r: True,
        "target_n13_20": lambda r: 13 <= r["n"] <= 20,
        "target_n21_50": lambda r: 21 <= r["n"] <= 50,
        "target_n51_100": lambda r: 51 <= r["n"] <= 100,
        "target_n101_200": lambda r: 101 <= r["n"] <= 200,
        "target_current_rolling": lambda r: r["dispatch"]["current"] == "rolling",
        "target_current_adaptive": lambda r: r["dispatch"]["current"] == "adaptive",
        "target_e28_eligible": lambda r: r["dispatch"]["e28_eligible"],
        "target_e19_gate": lambda r: r["dispatch"]["e19"],
    }
    return {name: {"summary": summarize([r for r in rows if pred(r)]),
                   "rows": [r for r in rows if pred(r)]}
            for name, pred in filters.items()}


def run_controls(args):
    seed = args.seed
    suites = {
        "random_control": generate_cases(300, seed=seed),
        "tree_control": gen_tree_cases(150, seed=seed + 1, all_at_once=False),
        "mixed_control": build_review_suites(seed + 2)["mixed_online"],
        "patterns_control": gen_online_patterns(180, seed=seed + 3),
    }
    groups = {}
    for name, cases in suites.items():
        rows = []
        for index, case in enumerate(cases):
            rows.append(compare_case(Path(args.candidate), Path(args.current), case, index,
                                     name, args.timeout, published=True))
            if (index + 1) % 100 == 0:
                print(name, index + 1, json.dumps(summarize(rows), sort_keys=True), flush=True)
        groups[name] = {"summary": summarize(rows), "rows": rows}
    return groups


def make_stress_case(spec, seed):
    name, n, k, b, caps, nv, mode, arrival_mode = spec
    rng = random.Random(seed)
    tasks = []
    for tid in range(1, n + 1):
        dur = [rng.randint(1, 20) for _ in range(nv)]
        if mode == "chain":
            edges = [(v - 1, v, rng.randint(1, 10)) for v in range(1, nv)]
        else:
            edges = [(rng.randrange(v), v, rng.randint(1, 10)) for v in range(1, nv)]
        if mode == "dense":
            present = set(edges)
            target = min(nv * 3, nv + max(1, nv // 2))
            while len(edges) < target:
                u = rng.randrange(nv - 1)
                v = rng.randrange(u + 1, nv)
                if (u, v) not in present:
                    present.add((u, v))
                    edges.append((u, v, rng.randint(1, 10)))
        edges.sort()
        total = sum(s for _, _, s in edges)
        if total > max(caps):
            caps = list(caps)
            caps[caps.index(max(caps))] = total
        if arrival_mode == "uniform":
            arrival = rng.randint(0, 200)
        elif arrival_mode == "burst":
            arrival = rng.choice([0, 0, 0, 5, 10, 20, 50])
        elif arrival_mode == "mixed":
            arrival = rng.choice([0, 0, 5, 10, 20, 50, rng.randint(0, 200)])
        else:
            arrival = min(300, int(rng.expovariate(1 / 30)))
        tasks.append(Task(tid, arrival, dur, edges))
    if all(t.arrival == 0 for t in tasks):
        tasks[-1].arrival = 1
    return name, Case(n, k, b, caps, tasks)


def run_stress(args):
    specs = [
        ("online_dense_n200_k8_b64", 200, 8, 64, [40, 50, 60, 70, 80, 100, 120, 160], 80, "dense", "uniform"),
        ("online_n200_k2_b1", 200, 2, 1, [30, 300], 120, "tree", "burst"),
        ("online_n150_k4_b16", 150, 4, 16, [50, 60, 80, 200], 150, "dense", "mixed"),
        ("online_n100_k8_b64_balanced", 100, 8, 64, [100] * 8, 100, "tree", "uniform"),
        ("online_n200_k3_b8_chain", 200, 3, 8, [20, 40, 400], 200, "chain", "heavy"),
        ("online_n75_k6_b24_dense", 75, 6, 24, [25, 35, 45, 55, 80, 160], 250, "dense", "burst"),
    ]
    rows = []
    for index, spec in enumerate(specs):
        name, case = make_stress_case(spec, args.seed + index)
        row = compare_case(Path(args.candidate), Path(args.current), case, index, name,
                           args.timeout, published=False)
        row["name"] = name
        rows.append(row)
        print(name, json.dumps(summarize([row]), sort_keys=True), flush=True)
    from validate_stress import parse_case
    for index, name in enumerate(("dense_n10_k8_b16.in", "stress_k64.in"), len(rows)):
        case = parse_case(ROOT / name)
        row = compare_case(Path(args.candidate), Path(args.current), case, index,
                           "all_at_once_" + name, args.timeout, published=False)
        row["name"] = "all_at_once_" + name
        rows.append(row)
        print(row["name"], json.dumps(summarize([row]), sort_keys=True), flush=True)
    return {"stress": {"summary": summarize(rows), "rows": rows}}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--mode", choices=["target", "controls", "stress", "all"], required=True)
    ap.add_argument("--candidate", default=str(ROOT / "e28_selector.exe"))
    ap.add_argument("--current", default=str(ROOT / "e28_base_reference.exe"))
    ap.add_argument("--tree", default=str(ROOT / "e28_tree.json"))
    ap.add_argument("--output", required=True)
    ap.add_argument("--count", type=int, default=360)
    ap.add_argument("--seed", type=int, default=20261223)
    ap.add_argument("--timeout", type=float, default=1.0)
    args = ap.parse_args()
    tree = json.loads(Path(args.tree).read_text(encoding="utf-8"))
    report = {"mode": args.mode, "candidate": args.candidate, "current": args.current,
              "seed": args.seed, "timeout": args.timeout, "groups": {}}
    if args.mode in ("target", "all"):
        report["groups"].update(run_target(args, tree["tree"]))
    if args.mode in ("controls", "all"):
        report["groups"].update(run_controls(args))
    if args.mode in ("stress", "all"):
        report["groups"].update(run_stress(args))
    unique = []
    if "target_all" in report["groups"]:
        unique += report["groups"]["target_all"]["rows"]
    for name, group in report["groups"].items():
        if name != "target_all" and not name.startswith("target_"):
            unique += group["rows"]
    report["overall"] = summarize(unique)
    Path(args.output).write_text(json.dumps(report, indent=2), encoding="utf-8")
    print("overall", json.dumps(report["overall"], sort_keys=True), flush=True)
    return 0 if report["overall"]["invalid"] == 0 and report["overall"]["runs_over_1s"] == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
