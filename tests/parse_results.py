#!/usr/bin/env python3
"""parse_results.py

Reads the Harbor test log and the gcovr JSON report (if present) and emits a
structured pass/fail verdict.

Stages tracked:
  configure        - cmake configure reached
  build            - cmake build reached
  test             - ctest reached
  coverage_report  - gcovr report generation reached
  interface_check  - assert_iface_coverage.py reached
  final            - "Coverage check passed"

A pass requires check_rc == 0 (every stage succeeded).
"""
import argparse
import json
import os
import sys


def parse_stages(log: str) -> dict:
    stages = {}
    markers = [
        ("configure", "==> Configuring"),
        ("build", "==> Building"),
        ("test", "==> Running tests"),
        ("coverage_report", "==> Generating coverage report"),
        ("interface_check", "==> Asserting interface coverage"),
        ("final_pass", "==> Coverage check passed"),
    ]
    for key, marker in markers:
        stages[key] = marker in log
    return stages


def detect_failure_reason(log: str, stages: dict) -> str:
    """Best-effort diagnosis of why the run failed."""
    if not stages.get("configure"):
        return "configure_failed"
    if not stages.get("build"):
        if "__gcov" in log and "undefined reference" in log:
            return "coverage_link_failure"
        return "build_failed"
    if not stages.get("test"):
        return "test_failure"
    if not stages.get("coverage_report"):
        return "coverage_report_failed"
    if not stages.get("interface_check"):
        return "interface_coverage_below_threshold"
    return "unknown"


def parse_coverage(build_dir: str) -> dict:
    cov_path = os.path.join(build_dir, "coverage.json")
    if not os.path.exists(cov_path):
        return {}
    try:
        with open(cov_path, "r", encoding="utf-8") as f:
            data = json.load(f)
    except (OSError, json.JSONDecodeError):
        return {}

    summary = data.get("summary", {})
    return {
        "line_percent": round(summary.get("percent_covered", 0.0), 2),
        "covered_lines": summary.get("covered_lines", 0),
        "total_lines": summary.get("total_lines", 0),
        "covered_branches": summary.get("covered_branches", 0),
        "total_branches": summary.get("total_branches", 0),
    }


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--log", required=True)
    parser.add_argument("--build-dir", required=True)
    parser.add_argument("--check-rc", type=int, required=True)
    args = parser.parse_args()

    log = ""
    if os.path.exists(args.log):
        with open(args.log, "r", encoding="utf-8", errors="replace") as f:
            log = f.read()

    stages = parse_stages(log)
    coverage = parse_coverage(args.build_dir)
    passed = args.check_rc == 0
    reason = "all_passed" if passed else detect_failure_reason(log, stages)

    result = {
        "pass": passed,
        "check_rc": args.check_rc,
        "reason": reason,
        "stages": stages,
        "coverage": coverage,
    }

    print(json.dumps(result, indent=2))
    status = "PASS" if passed else "FAIL"
    print(f"\nHARBOR_RESULT: {status}  (reason: {reason})")
    return 0 if passed else 1


if __name__ == "__main__":
    sys.exit(main())
