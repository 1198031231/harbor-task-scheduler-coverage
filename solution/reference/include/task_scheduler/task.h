#pragma once

#include <functional>
#include <atomic>
#include <memory>
#include <cstdint>

namespace task_scheduler {

// Task priority levels. Higher value = higher priority = executed first.
enum class Priority : int {
    Low      = 0,
    Normal   = 1,
    High     = 2,
    Critical = 3,
};

// Task lifecycle states.
enum class TaskStatus : int {
    Pending   = 0,
    Running   = 1,
    Done      = 2,
    Cancelled = 3,
    TimedOut  = 4,
};

// Opaque 64-bit identifier assigned by the Scheduler at submit time.
// A value of 0 means "no task" / "unassigned".
using TaskId = uint64_t;

namespace detail {

// Internal representation of a Task. Shared between the public Task handle and
// the Scheduler so that status changes are observable from both sides.
struct TaskImpl {
    TaskId id = 0;
    std::function<void()> work;
    Priority priority = Priority::Normal;
    std::atomic<TaskStatus> status{TaskStatus::Pending};
    uint64_t seq = 0;            // submission order, assigned by Scheduler
    TaskId dependency = 0;        // 0 means "no dependency"
    int64_t timeout_ms = -1;     // -1 means "no timeout"
};

} // namespace detail

// A unit of work that can be submitted to a Scheduler.
class Task {
public:
    explicit Task(std::function<void()> work, Priority p = Priority::Normal);

    TaskId id() const { return impl_->id; }
    Priority priority() const { return impl_->priority; }
    void set_priority(Priority p) { impl_->priority = p; }

    TaskStatus status() const { return impl_->status.load(); }

    // Extension #2: declare that this task must not start until `other` is Done.
    // If `other` is cancelled or times out, this task is also cancelled.
    void depends_on(TaskId other) { impl_->dependency = other; }
    TaskId dependency() const { return impl_->dependency; }

    // Access the underlying impl. Mainly for Scheduler and tests.
    std::shared_ptr<detail::TaskImpl> impl() const { return impl_; }

private:
    std::shared_ptr<detail::TaskImpl> impl_;
};

} // namespace task_scheduler
