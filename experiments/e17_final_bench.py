#!/usr/bin/env python3
import hashlib
import json
import sys
import time
from pathlib import Path

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT))

import e17_bench as bench


def sha256(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def check_row(case, base_value, cached):
    expected = (case.n, case.k, case.b, sum(t.n for t in case.tasks),
                sum(len(t.edges) for t in case.tasks), base_value)
    actual = (cached["tasks"], cached["gpus"], cached["concurrency"],
              cached["kernels"], cached["edges"], cached["baseline"])
    if expected != actual:
        raise RuntimeError(f"reference cache mismatch: {expected} != {actual}")


def main():
    solver = str((ROOT / "e17_tree_solution.exe").resolve())
    reference = str((ROOT / "Solution.exe").resolve())
    suite_cache_path = ROOT / "e17_reference_full.json"
    stress_cache_path = ROOT / "e17_reference_stress.json"
    output = str((ROOT / "e17_final_results.json").resolve())
    timeout = 0.95
    suite_cache = json.loads(suite_cache_path.read_text(encoding="utf-8"))
    stress_cache = json.loads(stress_cache_path.read_text(encoding="utf-8"))
    reference_hash = sha256(reference)
    if suite_cache["reference_sha256"] != reference_hash:
        raise RuntimeError("current Solution.exe does not match suite reference cache")
    if stress_cache.get("reference_sha256", reference_hash) != reference_hash:
        raise RuntimeError("current Solution.exe does not match stress reference cache")
    report = {
        "generated_at": time.strftime("%Y-%m-%dT%H:%M:%S"),
        "timeout_seconds": timeout,
        "solver": solver,
        "solver_sha256": sha256(solver),
        "reference": reference,
        "reference_sha256": reference_hash,
        "reference_suite_cache": str(suite_cache_path.resolve()),
        "reference_stress_cache": str(stress_cache_path.resolve()),
        "source": str((ROOT / "e17_tree_solution.cpp").resolve()),
        "source_sha256": sha256(ROOT / "e17_tree_solution.cpp"),
        "compile_command": "D:/huawei/w64devkit/w64devkit/bin/g++.exe -std=c++17 -O2 -static e17_tree_solution.cpp -o e17_tree_solution.exe",
        "output_path": output,
        "suites": {},
    }
    suites = bench.build_suites(False)
    for suite_name, cases in suites.items():
        cached_by_index = {row["index"]: row for row in suite_cache["suites"][suite_name]["rows"]}
        rows = []
        for index, case in enumerate(cases):
            if index not in cached_by_index:
                continue
            cached = cached_by_index[index]
            base_value = cached["baseline"]
            check_row(case, base_value, cached)
            ref = cached["reference"]
            sol = bench.run_case(solver, case, timeout)
            sol["score"] = bench.score(base_value, sol["value"]) if sol["valid"] else None
            delta = sol["score"] - ref["score"] if sol["score"] is not None and ref.get("score") is not None else None
            rows.append({
                "index": index, "tasks": case.n, "gpus": case.k,
                "concurrency": case.b, "kernels": sum(t.n for t in case.tasks),
                "edges": sum(len(t.edges) for t in case.tasks),
                "baseline": base_value, "reference": ref, "solver": sol,
                "score_delta": delta,
            })
        summary = bench.summarize_pair(rows)
        summary["baseline_skipped"] = suite_cache["suites"][suite_name]["summary"]["baseline_skipped"]
        report["suites"][suite_name] = {"summary": summary, "rows": rows}
        print(suite_name, json.dumps(summary, sort_keys=True), flush=True)
        Path(output).write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    Path(output).write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    stress_rows = []
    cached_stress = {Path(row["probe"]).name: row for row in stress_cache["stress"]["rows"]}
    for path in bench.stress_probes():
        cached = cached_stress[path.name]
        ref = cached["reference"]
        sol = bench.run_raw(solver, path, timeout)
        delta = ref["value"] - sol["value"] if ref["valid"] and sol["valid"] else None
        stress_rows.append({
            "probe": str(path), "reference": ref, "solver": sol,
            "value_delta": delta,
            "value_delta_pct": (delta / ref["value"] * 100.0
                                if delta is not None and ref["value"] else None),
        })
    stress_valid = [row for row in stress_rows if row["solver"]["valid"]]
    stress_deltas = [row["value_delta"] for row in stress_valid if row["value_delta"] is not None]
    stress_pcts = [row["value_delta_pct"] for row in stress_valid if row["value_delta_pct"] is not None]
    report["stress"] = {
        "summary": {
            "probes": len(stress_rows),
            "solver_valid": len(stress_valid),
            "solver_invalid": len(stress_rows) - len(stress_valid),
            "solver_only_invalid": sum((not row["solver"]["valid"]) and row["reference"]["valid"] for row in stress_rows),
            "shared_invalid": sum((not row["solver"]["valid"]) and (not row["reference"]["valid"]) for row in stress_rows),
            "solver_timeouts": sum(row["solver"]["timeout"] for row in stress_rows),
            "reference_valid": sum(row["reference"]["valid"] for row in stress_rows),
            "reference_timeouts": sum(row["reference"]["timeout"] for row in stress_rows),
            "value_delta_avg": sum(stress_deltas) / len(stress_deltas) if stress_deltas else None,
            "value_delta_pct": sum(stress_pcts) / len(stress_pcts) if stress_pcts else None,
            "solver_runtime_avg": sum(row["solver"]["seconds"] for row in stress_rows) / len(stress_rows) if stress_rows else None,
            "solver_runtime_max": max((row["solver"]["seconds"] for row in stress_rows), default=None),
            "reference_runtime_max": max((row["reference"]["seconds"] for row in stress_rows), default=None),
        },
        "rows": stress_rows,
    }
    print("stress", json.dumps(report["stress"]["summary"], sort_keys=True), flush=True)
    Path(output).write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    all_rows = [row for suite in report["suites"].values() for row in suite["rows"]]
    all_rows.extend(stress_rows)
    report["overall"] = {
        "runs": len(all_rows),
        "solver_valid": sum(row["solver"]["valid"] for row in all_rows),
        "solver_invalid": sum(not row["solver"]["valid"] for row in all_rows),
        "solver_only_invalid": sum((not row["solver"]["valid"]) and row["reference"]["valid"] for row in all_rows),
        "shared_invalid": sum((not row["solver"]["valid"]) and (not row["reference"]["valid"]) for row in all_rows),
        "solver_timeouts": sum(row["solver"]["timeout"] for row in all_rows),
        "solver_runtime_max": max((row["solver"]["seconds"] for row in all_rows), default=None),
    }
    Path(output).write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print("overall", json.dumps(report["overall"], sort_keys=True), flush=True)
    return 0 if report["overall"]["solver_only_invalid"] == 0 and report["overall"]["solver_timeouts"] == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
