#include "../include/task_scheduler/scheduler.h"
#include "../include/task_scheduler/task.h"

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <mutex>
#include <thread>
#include <vector>

using namespace task_scheduler;

// ===========================================================================
// Bug #2 — the scheduler destructor must drain queued tasks, not abandon them.
// ===========================================================================
TEST(SchedulerConcurrency, DestructorDrainsQueue) {
    std::atomic<int> counter{0};
    constexpr int N = 200;
    {
        Scheduler scheduler(1);  // single worker
        // Block the worker so N tasks pile up in the queue.
        std::promise<void> gate;
        auto gf = gate.get_future();
        scheduler.submit(Task([&gf] { gf.get(); }));
        for (int i = 0; i < N; ++i) {
            scheduler.submit(Task([&counter] {
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
                counter++;
            }));
        }
        // Release the gate and immediately let the scheduler go out of scope.
        gate.set_value();
    }
    // If the destructor drained the queue, every task ran.
    EXPECT_EQ(counter.load(), N)
        << "tasks were lost during scheduler destruction";
}

// A gentler variant with multiple workers and a shorter per-task cost.
TEST(SchedulerConcurrency, ShutdownDrainsQueue) {
    std::atomic<int> counter{0};
    constexpr int N = 100;
    Scheduler scheduler(4);
    std::promise<void> gate;
    auto gf = gate.get_future();
    scheduler.submit(Task([&gf] { gf.get(); }));
    for (int i = 0; i < N; ++i) {
        scheduler.submit(Task([&counter] { counter++; }));
    }
    gate.set_value();
    scheduler.shutdown();  // explicit shutdown, should drain
    EXPECT_EQ(counter.load(), N);
}

// ===========================================================================
// Concurrency safety — many producers submitting simultaneously.
// ===========================================================================
TEST(SchedulerConcurrency, ConcurrentSubmitsAreSafe) {
    Scheduler scheduler(8);
    std::atomic<int> counter{0};
    constexpr int THREADS = 8;
    constexpr int PER_THREAD = 50;

    std::vector<std::thread> producers;
    producers.reserve(THREADS);
    for (int t = 0; t < THREADS; ++t) {
        producers.emplace_back([&scheduler, &counter] {
            for (int i = 0; i < PER_THREAD; ++i) {
                scheduler.submit(Task([&counter] { counter++; }));
            }
        });
    }
    for (auto& t : producers) {
        t.join();
    }
    scheduler.wait_all();
    EXPECT_EQ(counter.load(), THREADS * PER_THREAD);
}

// Many consumers reading status while workers run.
TEST(SchedulerConcurrency, ConcurrentStatusReadersAreSafe) {
    Scheduler scheduler(4);
    std::atomic<int> counter{0};
    constexpr int N = 200;
    std::vector<TaskId> ids;
    ids.reserve(N);
    std::promise<void> gate;
    auto gf = gate.get_future();
    ids.push_back(scheduler.submit(Task([&gf] { gf.get(); })));
    for (int i = 0; i < N; ++i) {
        ids.push_back(scheduler.submit(Task([&counter] { counter++; })));
    }

    std::vector<std::thread> readers;
    readers.reserve(4);
    for (int r = 0; r < 4; ++r) {
        readers.emplace_back([&scheduler, &ids] {
            for (TaskId id : ids) {
                // should not crash / race
                (void)scheduler.status(id);
            }
        });
    }
    gate.set_value();
    for (auto& t : readers) {
        t.join();
    }
    scheduler.wait_all();
    EXPECT_EQ(counter.load(), N);
}
