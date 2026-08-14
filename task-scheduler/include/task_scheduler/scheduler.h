#pragma once

#include "task.h"
#include <cstddef>
#include <memory>

namespace task_scheduler {

// A multi-threaded task scheduler.
//
// Tasks are submitted with an optional priority and optional timeout. The
// scheduler runs them on an internal thread pool, honoring priorities and
// (optionally) task dependencies.
//
// The scheduler is not copyable. Destroying a scheduler implicitly shuts it
// down; see the note in the destructor about queued-task draining.
class Scheduler {
public:
    explicit Scheduler(size_t worker_count = 4);
    ~Scheduler();

    Scheduler(const Scheduler&) = delete;
    Scheduler& operator=(const Scheduler&) = delete;

    // Submit a task for execution. Returns the assigned TaskId (>= 1).
    // Throws TaskError if the task has no work function.
    TaskId submit(Task task);

    // Extension #1: submit a task that is automatically cancelled if it has
    // not started within `timeout_ms` milliseconds. If the task starts
    // before the timeout, the timeout is not enforced after the fact.
    TaskId submit_with_timeout(Task task, int64_t timeout_ms);

    // Cancel a pending task. Returns true if the task was pending and is now
    // cancelled, false if it was already running/done or does not exist.
    bool cancel(TaskId id);

    // Query the status of a task by id. A non-existent id reports Cancelled.
    TaskStatus status(TaskId id) const;

    // True when no task is Pending or Running.
    bool is_empty() const;

    // Number of tasks currently in the Pending state.
    size_t pending_count() const;

    // Block the calling thread until every submitted task has reached a
    // terminal state (Done / Cancelled / TimedOut).
    void wait_all();

    // Stop the scheduler. Pending tasks still in the internal queue may or
    // may not be drained; see the implementation note.
    void shutdown();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace task_scheduler
