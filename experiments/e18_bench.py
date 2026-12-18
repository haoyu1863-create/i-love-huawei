#!/usr/bin/env python3
import argparse
import hashlib
import json
import sys
import time
from pathlib import Path

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT))

import e17_bench as bench
from analyze_case import generate_cases
from e18_targeted_cases import targeted_branch_cases
from judge import baseline
from review_bench import build_review_suites
from tree_bench import gen_tree_cases
from tree_special_bench import gen_tree_special

TIMEOUT = 0.95
SOLVER = ROOT / "e18_solution.exe"
REFERENCE = ROOT / "Solution.exe"
OUTPUT = ROOT / "e18_bench_results.json"
REPORT = ROOT / "e18_bench_report.md"


def sha256(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def score(base_value, value):
    return bench.score(base_value, value)


def run_pair(name, case, index):
    try:
        base_value = baseline(case)[1]
        base_error = ""
    except RuntimeError as exc:
        base_value = None
        base_error = str(exc)
    ref = bench.run_case(str(REFERENCE), case, TIMEOUT)
    sol = bench.run_case(str(SOLVER), case, TIMEOUT)
    if base_value is not None and ref["valid"]:
        ref["score"] = score(base_value, ref["value"])
    else:
        ref["score"] = None
    if base_value is not None and sol["valid"]:
        sol["score"] = score(base_value, sol["value"])
    else:
        sol["score"] = None
    delta = (sol["score"] - ref["score"]
             if sol["score"] is not None and ref["score"] is not None else None)
    value_delta = (ref["value"] - sol["value"]
                   if ref["value"] is not None and sol["value"] is not None else None)
    return {
        "suite": name, "index": index, "tasks": case.n, "gpus": case.k,
        "concurrency": case.b, "kernels": sum(t.n for t in case.tasks),
        "edges": sum(len(t.edges) for t in case.tasks), "baseline": base_value,
        "baseline_error": base_error, "reference": ref, "solver": sol,
        "score_delta": delta, "value_delta": value_delta,
    }


def summarize(rows, stress=False):
    sol_valid = [r for r in rows if r["solver"]["valid"]]
    ref_valid = [r for r in rows if r["reference"]["valid"]]
    paired = [r for r in rows if r["reference"]["valid"] and r["solver"]["valid"]]
    if stress:
        deltas = [r["value_delta"] for r in paired if r["value_delta"] is not None]
        pcts = [d / r["reference"]["value"] * 100.0 for r in paired
                if (d := r["value_delta"]) is not None and r["reference"]["value"]]
        metric = "value_delta"
    else:
        deltas = [r["score_delta"] for r in paired if r["score_delta"] is not None]
        pcts = [d * 100.0 for d in deltas]
        metric = "score_delta"
    return {
        "cases": len(rows), "reference_valid": len(ref_valid),
        "reference_invalid": len(rows) - len(ref_valid),
        "reference_timeouts": sum(r["reference"]["timeout"] for r in rows),
        "solver_valid": len(sol_valid), "solver_invalid": len(rows) - len(sol_valid),
        "solver_only_invalid": sum((not r["solver"]["valid"]) and r["reference"]["valid"] for r in rows),
        "shared_invalid": sum((not r["solver"]["valid"]) and (not r["reference"]["valid"]) for r in rows),
        "solver_timeouts": sum(r["solver"]["timeout"] for r in rows),
        "paired": len(paired), f"{metric}_avg": sum(deltas) / len(deltas) if deltas else None,
        f"{metric}_pct": sum(pcts) / len(pcts) if pcts else None,
        "wins": sum(d > 1e-12 for d in deltas), "ties": sum(abs(d) <= 1e-12 for d in deltas),
        "losses": sum(d < -1e-12 for d in deltas),
        "reference_score_avg": (sum(r["reference"]["score"] for r in ref_valid if r["reference"].get("score") is not None) /
                                max(1, sum(r["reference"].get("score") is not None for r in ref_valid))),
        "solver_score_avg": (sum(r["solver"]["score"] for r in sol_valid if r["solver"].get("score") is not None) /
                             max(1, sum(r["solver"].get("score") is not None for r in sol_valid))),
        "reference_runtime_avg": sum(r["reference"]["seconds"] for r in rows) / len(rows) if rows else None,
        "reference_runtime_max": max((r["reference"]["seconds"] for r in rows), default=None),
        "solver_runtime_avg": sum(r["solver"]["seconds"] for r in rows) / len(rows) if rows else None,
        "solver_runtime_max": max((r["solver"]["seconds"] for r in rows), default=None),
    }


def save(report):
    OUTPUT.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


def markdown(report):
    lines = [
        "# E18 local cross-GPU branch parallelism benchmark", "",
        f"- Solver: `{SOLVER.resolve()}`",
        f"- Reference: `{REFERENCE.resolve()}`",
        f"- Timeout: {TIMEOUT:.2f}s per solver run",
        f"- Source: `{(ROOT / 'e18_solution.cpp').resolve()}`",
        f"- Results: `{OUTPUT.resolve()}`", "",
        "| Suite | Cases | Valid | Ref valid | Score/value delta avg | Wins | Ties | Losses | Solver max s | Ref max s |",
        "|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|",
    ]
    for name, suite in report["suites"].items():
        s = suite["summary"]
        metric = s.get("score_delta_avg", s.get("value_delta_avg"))
        lines.append(f"| {name} | {s['cases']} | {s['solver_valid']} | {s['reference_valid']} | "
                     f"{metric:.9f} | {s['wins']} | {s['ties']} | {s['losses']} | "
                     f"{s['solver_runtime_max']:.6f} | {s['reference_runtime_max']:.6f} |")
    lines += ["", "## Overall", "", "```json", json.dumps(report["overall"], indent=2), "```", ""]
    return "\n".join(lines)


def stress_paths():
    paths = list(bench.stress_probes())
    paths.append(ROOT / "E17_worst_runtime.in")
    paths.extend(sorted(ROOT.glob("E17_case_*.in")))
    seen, unique = set(), []
    for path in paths:
        path = path.resolve()
        if path.exists() and path not in seen:
            seen.add(path)
            unique.append(path)
    return unique


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--skip-stress", action="store_true")
    args = parser.parse_args()
    suites = {
        "random_online": generate_cases(300, seed=20261218)[1:],
        "tree_online": gen_tree_cases(150, seed=20261221, all_at_once=False),
        "tree_special": gen_tree_special(300),
        "mixed_online": build_review_suites(seed=20261219)["mixed_online"],
    }
    report = {
        "generated_at": time.strftime("%Y-%m-%dT%H:%M:%S"),
        "timeout_seconds": TIMEOUT,
        "solver": str(SOLVER.resolve()), "solver_sha256": sha256(SOLVER),
        "reference": str(REFERENCE.resolve()), "reference_sha256": sha256(REFERENCE),
        "source": str((ROOT / "e18_solution.cpp").resolve()),
        "source_sha256": sha256(ROOT / "e18_solution.cpp"),
        "compile_command": "D:/huawei/w64devkit/w64devkit/bin/g++.exe -std=c++17 -O2 -static e18_solution.cpp -o e18_solution.exe",
        "output_path": str(OUTPUT.resolve()), "suites": {},
    }
    all_rows = []
    for suite_name, cases in suites.items():
        rows = []
        for index, case in enumerate(cases):
            row = run_pair(suite_name, case, index)
            rows.append(row)
            all_rows.append(row)
            if index % 25 == 0 or index + 1 == len(cases):
                print(f"{suite_name} {index + 1}/{len(cases)}", flush=True)
                save(report)
        report["suites"][suite_name] = {"summary": summarize(rows), "rows": rows}
        print(suite_name, json.dumps(report["suites"][suite_name]["summary"], sort_keys=True), flush=True)
        save(report)

    targeted_rows = []
    for index, (name, case) in enumerate(targeted_branch_cases()):
        row = run_pair("targeted_branch", case, index)
        row["name"] = name
        targeted_rows.append(row)
        all_rows.append(row)
    report["suites"]["targeted_branch"] = {"summary": summarize(targeted_rows), "rows": targeted_rows}
    print("targeted_branch", json.dumps(report["suites"]["targeted_branch"]["summary"], sort_keys=True), flush=True)
    save(report)

    if not args.skip_stress:
        stress_rows = []
        for index, path in enumerate(stress_paths()):
            ref = bench.run_raw(str(REFERENCE), path, TIMEOUT)
            sol = bench.run_raw(str(SOLVER), path, TIMEOUT)
            value_delta = (ref["value"] - sol["value"]
                           if ref["value"] is not None and sol["value"] is not None else None)
            row = {
                "suite": "stress", "index": index, "probe": str(path),
                "reference": ref, "solver": sol, "value_delta": value_delta,
                "value_delta_pct": (value_delta / ref["value"] * 100.0
                                    if value_delta is not None and ref["value"] else None),
            }
            stress_rows.append(row)
            all_rows.append(row)
            print(f"stress {index + 1}/{len(stress_paths())} {path.name}", flush=True)
            save(report)
        report["suites"]["stress"] = {"summary": summarize(stress_rows, stress=True), "rows": stress_rows}
        print("stress", json.dumps(report["suites"]["stress"]["summary"], sort_keys=True), flush=True)

    report["overall"] = {
        "runs": len(all_rows),
        "solver_valid": sum(r["solver"]["valid"] for r in all_rows),
        "solver_invalid": sum(not r["solver"]["valid"] for r in all_rows),
        "solver_only_invalid": sum((not r["solver"]["valid"]) and r["reference"]["valid"] for r in all_rows),
        "shared_invalid": sum((not r["solver"]["valid"]) and (not r["reference"]["valid"]) for r in all_rows),
        "solver_timeouts": sum(r["solver"]["timeout"] for r in all_rows),
        "reference_timeouts": sum(r["reference"]["timeout"] for r in all_rows),
        "solver_runtime_max": max(r["solver"]["seconds"] for r in all_rows),
        "reference_runtime_max": max(r["reference"]["seconds"] for r in all_rows),
    }
    save(report)
    REPORT.write_text(markdown(report), encoding="utf-8")
    print("overall", json.dumps(report["overall"], sort_keys=True), flush=True)
    print(f"results={OUTPUT.resolve()}", flush=True)
    print(f"report={REPORT.resolve()}", flush=True)
    return 0 if report["overall"]["solver_only_invalid"] == 0 and report["overall"]["solver_timeouts"] == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
