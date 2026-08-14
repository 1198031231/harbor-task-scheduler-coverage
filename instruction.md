# Task: Debug, Extend, and Reach Coverage Target

You are given a small C++17 task-scheduling library located in
`task-scheduler/`. It compiles, runs, and ships with a few basic tests — but
the implementation is not production-ready.

## What you need to accomplish

This is a combined task with **three** goals that must all be met before the
task is considered complete:

1. **Fix the bugs.** Users have reported the symptoms listed below. Find the
   root cause in the code and fix it. The bugs are independent — fixing one
   will not fix the others.

2. **Add the two missing features.** The public API declares two features that
   are partially or not yet wired up end-to-end. Implement them so that the
   behaviour matches the descriptions in this document.

3. **Reach the coverage target.** The existing test suite is intentionally
   shallow. Add tests (new files under `tests/` are fine) until the
   public-API coverage is at or above the threshold defined in
   `scripts/check_coverage.sh`.

When you believe you are done, run:

```bash
cd task-scheduler
./scripts/check_coverage.sh
```

If it prints `==> Coverage check passed` and exits `0`, the task is complete.

## Known user-reported symptoms (do NOT assume this list is exhaustive)

These are real user reports. They are clues, not full bug reports — you must
find the actual defect in the code yourself.

- **Symptom A — memory growth after cancellation.** A long-running service
  that submits and cancels many tasks observes steady memory growth even
  though the cancelled tasks never ran. Users suspect the work closures are
  not being released.

- **Symptom B — tasks lost on shutdown.** Under load, when the scheduler is
  destroyed (or `shutdown()` is called) while tasks are still queued, some
  tasks silently disappear and never execute.

- **Symptom C — ordering surprises.** Tasks submitted with the **same**
  priority sometimes execute out of submission order. The team expected
  FIFO among equal-priority tasks.

- **Symptom D — coverage build is broken.** When the project is configured
  with `-DENABLE_COVERAGE=ON`, the build fails. Something in the CMake
  coverage configuration is incomplete.

## Features to add

### Feature 1 — task timeout (`submit_with_timeout`)

The `Scheduler::submit_with_timeout(Task, int64_t timeout_ms)` method already
exists in the header and is partially implemented. Make it correct:

- If `timeout_ms <= 0`, the task behaves like a normal `submit()` (no
  timeout). A negative value means "no timeout".
- If `timeout_ms > 0` and the task has **not started** within that many
  milliseconds, the task's status becomes `TimedOut` and it must not run
  later.
- If the task has already started (Running or Done), the timeout has no
  further effect.

### Feature 2 — task dependency (`Task::depends_on`)

The `Task::depends_on(TaskId other)` method already exists in the header and
is partially implemented. Make it correct:

- A task with a dependency must not start executing until the dependency
  reaches `Done`.
- If the dependency is `Cancelled` or `TimedOut`, the dependent task is also
  marked `Cancelled` and does not run.
- A `TaskId` of `0` means "no dependency" (the default).

## Coverage target

The `scripts/check_coverage.sh` script enforces:

- **Line coverage >= 75%** across all source files under `src/` (the library
  implementation).
- **Branch coverage >= 50%** across `src/`.
- **Interface coverage >= 90%** — computed over `src/` by
  `scripts/assert_iface_coverage.py`. If any public method has an
  unexercised branch, you will fall below this bar.

The test binaries must be built with `-DENABLE_COVERAGE=ON`, so fixing
Symptom D is a prerequisite to measuring coverage at all.

## Constraints

- Stay within the existing public API declared in `include/task_scheduler/`.
  You may add private helpers, but do not change public signatures.
- You may add new test files under `tests/` and register them in
  `tests/CMakeLists.txt`.
- Do not modify `scripts/check_coverage.sh` or
  `scripts/assert_iface_coverage.py` — they define the pass criteria.
- Do not disable, skip, or weaken any test to make it pass artificially.
- The project must build with `cmake -S . -B build -DENABLE_COVERAGE=ON` and
  pass `ctest` with the same configuration.

## How to work

1. Read `README.md` and the headers under `include/task_scheduler/` to
   understand the public API.
2. Read the implementation under `src/`.
3. Run `./scripts/check_coverage.sh` to see the current (failing) state.
4. Iterate: fix a bug or add a feature, add a test, re-run the check script.
5. Repeat until `check_coverage.sh` exits `0`.

Good luck.
