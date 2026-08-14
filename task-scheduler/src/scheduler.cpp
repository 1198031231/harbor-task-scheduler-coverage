#include "../include/task_scheduler/scheduler.h"
#include "../include/task_scheduler/exceptions.h"
#include "thread_pool.h"

#include <chrono>
#include <map>
#include <thread>

namespace task_scheduler {

struct Scheduler::Impl {
    explicit Impl(size_t n)
        : pool(n), next_id(1), next_seq(1) {}

    detail::ThreadPool pool;
    mutable std::mutex mutex;
    std::map<TaskId, std::shared_ptr<detail::TaskImpl>> tasks;
    TaskId next_id;
    uint64_t next_seq;
};

Scheduler::Scheduler(size_t worker_count)
    : impl_(std::make_unique<Impl>(worker_count)) {}

Scheduler::~Scheduler() {
    shutdown();
}

TaskId Scheduler::submit(Task task) {
    return submit_with_timeout(std::move(task), -1);
}

TaskId Scheduler::submit_with_timeout(Task task, int64_t timeout_ms) {
    auto impl = task.impl();
    if (!impl || !impl->work) {
        throw TaskError("Cannot submit an empty task");
    }

    {
        std::lock_guard<std::mutex> lock(impl_->mutex);
        impl->id = impl_->next_id++;
        impl->seq = impl_->next_seq++;
        impl->timeout_ms = timeout_ms;
        impl_->tasks[impl->id] = impl;
    }

    const TaskId task_id = impl->id;
    const uint64_t seq = impl->seq;

    impl_->pool.submit(detail::PrioritizedWork{
        impl->priority,
        seq,
        [this, task_id] {
            std::shared_ptr<detail::TaskImpl> ti;
            {
                std::lock_guard<std::mutex> lock(impl_->mutex);
                auto it = impl_->tasks.find(task_id);
                if (it == impl_->tasks.end()) {
                    return;
                }
                ti = it->second;
            }

            // Atomically transition Pending -> Running. If the task was
            // already cancelled (or timed out) the CAS fails and we abort.
            TaskStatus expected = TaskStatus::Pending;
            if (!ti->status.compare_exchange_strong(
                    expected, TaskStatus::Running)) {
                return;
            }

            // Honor dependency: wait until the dependency is Done. If it
            // terminates in a non-success state, cancel this task too.
            if (ti->dependency != 0) {
                while (true) {
                    std::shared_ptr<detail::TaskImpl> dep;
                    {
                        std::lock_guard<std::mutex> lock(impl_->mutex);
                        auto dit = impl_->tasks.find(ti->dependency);
                        if (dit == impl_->tasks.end()) {
                            break; // dependency gone; proceed
                        }
                        dep = dit->second;
                    }
                    if (!dep) {
                        break;
                    }
                    const auto s = dep->status.load();
                    if (s == TaskStatus::Done) {
                        break;
                    }
                    if (s == TaskStatus::Cancelled ||
                        s == TaskStatus::TimedOut) {
                        ti->status.store(TaskStatus::Cancelled);
                        return;
                    }
                    std::this_thread::sleep_for(
                        std::chrono::milliseconds(2));
                }
            }

            try {
                ti->work();
                ti->status.store(TaskStatus::Done);
            } catch (...) {
                ti->status.store(TaskStatus::Cancelled);
            }
        },
    });

    // Timeout handling: a detached watcher thread that flips Pending -> TimedOut
    // if the task has not started within the timeout window.
    if (timeout_ms > 0) {
        std::thread([this, task_id, timeout_ms] {
            std::this_thread::sleep_for(
                std::chrono::milliseconds(timeout_ms));
            std::lock_guard<std::mutex> lock(impl_->mutex);
            auto it = impl_->tasks.find(task_id);
            if (it == impl_->tasks.end()) {
                return;
            }
            TaskStatus expected = TaskStatus::Pending;
            it->second->status.compare_exchange_strong(
                expected, TaskStatus::TimedOut);
        }).detach();
    }

    return task_id;
}

bool Scheduler::cancel(TaskId id) {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    auto it = impl_->tasks.find(id);
    if (it == impl_->tasks.end()) {
        return false;
    }

    auto& ti = it->second;
    TaskStatus expected = TaskStatus::Pending;
    if (!ti->status.compare_exchange_strong(
            expected, TaskStatus::Cancelled)) {
        return false;
    }

    // BUG #1: the task was successfully transitioned to Cancelled, but the
    // std::function `work` captured by TaskImpl is NOT released. Anything
    // captured by that lambda (e.g. shared_ptr<UserData>) stays alive until
    // the whole scheduler is destroyed.
    //
    // Correct implementation should release the captured closure here, e.g.:
    //     ti->work = nullptr;
    // or erase the entry from the map:
    //     impl_->tasks.erase(it);

    return true;
}

TaskStatus Scheduler::status(TaskId id) const {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    auto it = impl_->tasks.find(id);
    if (it == impl_->tasks.end()) {
        return TaskStatus::Cancelled;
    }
    return it->second->status.load();
}

bool Scheduler::is_empty() const {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    for (const auto& kv : impl_->tasks) {
        const auto s = kv.second->status.load();
        if (s == TaskStatus::Pending || s == TaskStatus::Running) {
            return false;
        }
    }
    return true;
}

size_t Scheduler::pending_count() const {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    size_t count = 0;
    for (const auto& kv : impl_->tasks) {
        if (kv.second->status.load() == TaskStatus::Pending) {
            ++count;
        }
    }
    return count;
}

void Scheduler::wait_all() {
    while (!is_empty()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}

void Scheduler::shutdown() {
    impl_->pool.shutdown();
}

} // namespace task_scheduler
