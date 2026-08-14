# task_scheduler

A small multi-threaded task scheduling library written in C++17.

## Public API at a glance

```cpp
namespace task_scheduler {

enum class Priority    { Low, Normal, High, Critical };
enum class TaskStatus  { Pending, Running, Done, Cancelled, TimedOut };
using TaskId = uint64_t;

class Task {
public:
    explicit Task(std::function<void()> work, Priority p = Priority::Normal);
    TaskId id() const;
    Priority priority() const;
    void set_priority(Priority p);
    TaskStatus status() const;
    void depends_on(TaskId other);   // wait for `other` to be Done
    TaskId dependency() const;
};

class Scheduler {
public:
    explicit Scheduler(size_t worker_count = 4);
    ~Scheduler();
    TaskId submit(Task task);
    TaskId submit_with_timeout(Task task, int64_t timeout_ms);
    bool cancel(TaskId id);
    TaskStatus status(TaskId id) const;
    bool is_empty() const;
    size_t pending_count() const;
    void wait_all();
    void shutdown();
};

}
```

## Building

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
ctest --test-dir build --output-on-failure
```

## Coverage

```bash
cmake -S . -B build -DENABLE_COVERAGE=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
ctest --test-dir build --output-on-failure
gcovr --root . --build-root build --json-coverage-pretty build/coverage.json
```

Or use the bundled wrapper which also asserts thresholds:

```bash
./scripts/check_coverage.sh
```

## Notes

- The library is header + static lib; tests link against `task_scheduler`.
- GoogleTest is fetched at configure time via CMake `FetchContent`.
- The implementation currently has a few known rough edges; see the task
  description for what you are expected to improve.
