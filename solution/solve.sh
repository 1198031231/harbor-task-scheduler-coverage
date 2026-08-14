#!/usr/bin/env bash
# solve.sh — Apply the reference solution to the project.
#
# This copies every file from solution/reference/ over the top of
# task-scheduler/, turning the buggy project into the correct one. It is used
# by graders / CI to verify that the reference solution actually passes the
# test suite, and is NOT given to the agent.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"

SRC="${ROOT_DIR}/solution/reference"
DST="${ROOT_DIR}/task-scheduler"

if [ ! -d "${SRC}" ]; then
    echo "ERROR: reference solution not found at ${SRC}" >&2
    exit 1
fi
if [ ! -d "${DST}" ]; then
    echo "ERROR: target project not found at ${DST}" >&2
    exit 1
fi

echo "==> Applying reference solution to ${DST}"
cp -rT "${SRC}" "${DST}"

echo "==> Done. Run tests/test.sh to verify."
