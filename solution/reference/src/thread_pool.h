#pragma once

#include "../include/task_scheduler/task.h"
#include <condition_variable>
#include <functional>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>
#include <atomic>

namespace task_scheduler::detail {

// A piece of work tagged with a priority and a monotonic submission sequence
// number so that the scheduler can establish a stable execution order.
struct PrioritizedWork {
    Priority priority = Priority::Normal;
    uint64_t seq = 0;
    std::function<void()> work;
};

// Comparator used by the internal priority_queue.
//
// priority_queue is a max-heap: the element for which Compare(top, x) is
// false for every x is the one that comes out first. So returning true means
// "left should come AFTER right".
//
// REFERENCE FIX for Bug #3: the original comparator only compared `priority`,
// so two items with the same priority came out in an unspecified order. We
// now break ties using the submission sequence number: among equal-priority
// items, the one submitted earlier (smaller seq) must come out first. Since
// the heap treats "greater" as "comes out first", a larger seq must compare
// as "less" (return true) so it sinks below a smaller seq.
struct WorkCompare {
    bool operator()(const PrioritizedWork& left,
                    const PrioritizedWork& right) const {
        if (left.priority != right.priority) {
            return left.priority < right.priority;
        }
        return left.seq > right.seq;
    }
};

// A simple fixed-size thread pool that executes work items in priority order.
class ThreadPool {
public:
    explicit ThreadPool(size_t worker_count);
    ~ThreadPool();

    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;

    void submit(PrioritizedWork work);
    void shutdown();

private:
    void worker_loop();

    std::vector<std::thread> workers_;
    std::priority_queue<PrioritizedWork,
                        std::vector<PrioritizedWork>,
                        WorkCompare> queue_;
    mutable std::mutex mutex_;
    std::condition_variable cv_;
    std::atomic<bool> stop_{false};
};

} // namespace task_scheduler::detail
