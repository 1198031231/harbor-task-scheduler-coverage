#!/usr/bin/env python3
"""assert_iface_coverage.py

Reads a gcovr JSON report and asserts that the *public API* of the
task_scheduler library is covered at or above the given threshold.

"Public API" here means every non-inline function/method declared in the
headers under include/task_scheduler/ and defined in src/. We approximate
this by selecting source files under src/ (the library implementation, not
the tests and not vendored deps) and computing (lines_covered / lines_total)
across those files only.

Usage:
    assert_iface_coverage.py <coverage.json> <threshold_pct>
"""
import json
import sys


def main() -> int:
    if len(sys.argv) != 3:
        print("usage: assert_iface_coverage.py <coverage.json> <threshold>",
              file=sys.stderr)
        return 2

    path = sys.argv[1]
    threshold = float(sys.argv[2])

    with open(path, "r", encoding="utf-8") as f:
        report = json.load(f)

    covered = 0
    total = 0
    files_examined = 0

    files = report.get("files", {})
    for fname, fdata in files.items():
        # Only consider library implementation files under src/.
        if "/src/" not in fname and "\\src\\" not in fname:
            continue
        # Skip vendored / build artifacts.
        if "_deps" in fname or "build" in fname:
            continue
        files_examined += 1
        line_data = fdata.get("lines", {})
        for _ln, ld in line_data.items():
            if ld.get("count", 0) > 0:
                covered += 1
            total += 1

    if total == 0:
        print("ERROR: no covered source lines found under src/. "
              "Did the build actually enable coverage instrumentation?",
              file=sys.stderr)
        return 2

    pct = 100.0 * covered / total
    print(f"Interface coverage: {covered}/{total} = {pct:.2f}% "
          f"(threshold {threshold:.2f}%)")
    print(f"Files examined: {files_examined}")

    if pct < threshold:
        print(f"FAIL: interface coverage {pct:.2f}% < {threshold:.2f}%",
              file=sys.stderr)
        return 1

    print("PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
