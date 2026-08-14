#!/usr/bin/env bash
# check_coverage.sh
#
# Builds the project with coverage enabled, runs the tests, generates the
# gcovr JSON report, and asserts that both line coverage and the public-API
# interface coverage meet their thresholds.
#
# Exit codes:
#   0  - all thresholds met
#   1  - build or test failure
#   2  - coverage threshold not met
#
# Usage:
#   ./scripts/check_coverage.sh [build_dir]
set -euo pipefail

BUILD_DIR="${1:-build}"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"

cd "${PROJECT_DIR}"

echo "==> Configuring (ENABLE_COVERAGE=ON)"
cmake -S . -B "${BUILD_DIR}" -DENABLE_COVERAGE=ON -DCMAKE_BUILD_TYPE=Debug

echo "==> Building"
cmake --build "${BUILD_DIR}" -j"$(nproc 2>/dev/null || echo 4)"

echo "==> Running tests"
ctest --test-dir "${BUILD_DIR}" --output-on-failure

echo "==> Generating coverage report"
gcovr \
    --root "${PROJECT_DIR}" \
    --build-root "${BUILD_DIR}" \
    --json-coverage-pretty "${BUILD_DIR}/coverage.json" \
    --html "${BUILD_DIR}/coverage.html" \
    --exclude "${BUILD_DIR}/_deps" \
    --exclude "${PROJECT_DIR}/tests" \
    --fail-under-line 75 \
    --fail-under-branch 50

echo "==> Asserting interface coverage >= 90%"
python3 "${SCRIPT_DIR}/assert_iface_coverage.py" \
    "${BUILD_DIR}/coverage.json" 90

echo "==> Coverage check passed"
