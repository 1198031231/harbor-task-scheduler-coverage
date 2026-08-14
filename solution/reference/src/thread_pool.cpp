#include "thread_pool.h"

namespace task_scheduler::detail {

ThreadPool::ThreadPool(size_t worker_count) {
    if (worker_count == 0) {
        worker_count = 1;
    }
    workers_.reserve(worker_count);
    for (size_t i = 0; i < worker_count; ++i) {
        workers_.emplace_back([this] { worker_loop(); });
    }
}

ThreadPool::~ThreadPool() {
    shutdown();
}

void ThreadPool::submit(PrioritizedWork work) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (stop_.load(std::memory_order_relaxed)) {
            return;
        }
        queue_.push(std::move(work));
    }
    cv_.notify_one();
}

void ThreadPool::shutdown() {
    {
        std::unique_lock<std::mutex> lock(mutex_);
        if (stop_.load(std::memory_order_relaxed)) {
            return;
        }
        stop_.store(true, std::memory_order_relaxed);
    }
    cv_.notify_all();
    for (auto& t : workers_) {
        if (t.joinable()) {
            t.join();
        }
    }
}

void ThreadPool::worker_loop() {
    while (true) {
        PrioritizedWork work;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            cv_.wait(lock, [this] {
                return stop_.load(std::memory_order_relaxed) || !queue_.empty();
            });
            // REFERENCE FIX for Bug #2: on shutdown, drain every queued item
            // before exiting. The original returned immediately when stop_
            // became true, abandoning pending work.
            if (stop_.load(std::memory_order_relaxed) && queue_.empty()) {
                return;
            }
            if (queue_.empty()) {
                continue;
            }
            work = std::move(const_cast<PrioritizedWork&>(queue_.top()));
            queue_.pop();
        }
        if (work.work) {
            work.work();
        }
    }
}

} // namespace task_scheduler::detail
