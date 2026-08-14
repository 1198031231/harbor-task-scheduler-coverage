#!/usr/bin/env bash
# test.sh — Harbor test entry point for task-scheduler-coverage-target.
#
# Usage:
#   ./test.sh [workspace_dir]
#
# The workspace dir defaults to /workspace and must contain the agent-modified
# task-scheduler/ project. This script runs the full coverage check, captures
# the log, and asks parse_results.py to emit a structured pass/fail verdict.
set -uo pipefail

WORKSPACE="${1:-/workspace}"
PROJECT_DIR="${WORKSPACE}/task-scheduler"
BUILD_DIR="${PROJECT_DIR}/build_harbor"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

if [ ! -d "${PROJECT_DIR}" ]; then
    echo "ERROR: project directory not found: ${PROJECT_DIR}" >&2
    exit 2
fi

mkdir -p "${BUILD_DIR}"
LOG_FILE="${BUILD_DIR}/harbor_test.log"

echo "==> Running coverage check in ${PROJECT_DIR}"
cd "${PROJECT_DIR}"

# The check script is the single source of truth for pass criteria. We run
# it with the build dir and capture every byte of output.
bash ./scripts/check_coverage.sh "${BUILD_DIR}" >"${LOG_FILE}" 2>&1
CHECK_RC=$?

# Echo the tail of the log so the agent (and humans) can see what happened.
echo "----- last 40 lines of log -----"
tail -n 40 "${LOG_FILE}"
echo "----- end log -----"

# Parse and emit the structured verdict.
python3 "${SCRIPT_DIR}/parse_results.py" \
    --log "${LOG_FILE}" \
    --build-dir "${BUILD_DIR}" \
    --check-rc "${CHECK_RC}"
PARSE_RC=$?

exit "${PARSE_RC}"
