#include "../include/task_scheduler/scheduler.h"
#include "../include/task_scheduler/task.h"
#include "../include/task_scheduler/exceptions.h"

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

using namespace task_scheduler;

// ===========================================================================
// Bug #1 — cancel() must release the captured closure.
// ===========================================================================
TEST(SchedulerEdge, CancelReleasesCapturedClosure) {
    Scheduler scheduler(2);
    auto captured = std::make_shared<int>(42);
    std::weak_ptr<int> weak = captured;
    const TaskId id = scheduler.submit(
        Task([captured] { /* would run, but is cancelled first */ }));
    EXPECT_TRUE(scheduler.cancel(id));
    captured.reset();  // drop our local strong reference
    EXPECT_TRUE(weak.expired())
        << "captured closure was not released after cancel";
}

TEST(SchedulerEdge, CancelNonExistentReturnsFalse) {
    Scheduler scheduler(2);
    EXPECT_FALSE(scheduler.cancel(9999));
}

TEST(SchedulerEdge, CancelAlreadyRunningReturnsFalse) {
    Scheduler scheduler(1);
    std::promise<void> gate;
    auto gf = gate.get_future();
    const TaskId id = scheduler.submit(
        Task([&gf] { gf.get(); }));
    // Give the worker a moment to start the task.
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_FALSE(scheduler.cancel(id));  // already Running, cannot cancel
    gate.set_value();
    scheduler.wait_all();
}

// ===========================================================================
// Bug #3 — equal-priority tasks must execute in FIFO order.
// ===========================================================================
TEST(SchedulerEdge, FifoOrderForSamePriority) {
    Scheduler scheduler(1);  // single worker => serial execution
    std::vector<int> order;
    std::mutex m;
    for (int i = 0; i < 8; ++i) {
        scheduler.submit(Task([&order, &m, i] {
            std::lock_guard<std::mutex> lock(m);
            order.push_back(i);
        }, Priority::Normal));
    }
    scheduler.wait_all();
    EXPECT_EQ(order, (std::vector<int>{0, 1, 2, 3, 4, 5, 6, 7}));
}

TEST(SchedulerEdge, HigherPriorityRunsFirst) {
    Scheduler scheduler(1);
    // Block the worker so we can queue several tasks before any runs.
    std::promise<void> gate;
    auto gf = gate.get_future();
    scheduler.submit(Task([&gf] { gf.get(); }));

    std::vector<int> order;
    std::mutex m;
    scheduler.submit(Task([&order, &m] {
        std::lock_guard<std::mutex> lock(m); order.push_back(1);
    }, Priority::Low));
    scheduler.submit(Task([&order, &m] {
        std::lock_guard<std::mutex> lock(m); order.push_back(2);
    }, Priority::Critical));
    scheduler.submit(Task([&order, &m] {
        std::lock_guard<std::mutex> lock(m); order.push_back(3);
    }, Priority::Normal));

    gate.set_value();
    scheduler.wait_all();
    // Critical(2) before Normal(3) before Low(1).
    EXPECT_EQ(order, (std::vector<int>{2, 3, 1}));
}

// ===========================================================================
// Extension #1 — submit_with_timeout.
// ===========================================================================
TEST(SchedulerEdge, SubmitWithTimeoutMarksTimedOut) {
    Scheduler scheduler(1);
    // Block the single worker so the second task cannot start in time.
    std::promise<void> gate;
    auto gf = gate.get_future();
    scheduler.submit(Task([&gf] { gf.get(); }));

    const TaskId id = scheduler.submit_with_timeout(
        Task([] { /* no-op */ }), 50);
    std::this_thread::sleep_for(std::chrono::milliseconds(150));
    EXPECT_EQ(scheduler.status(id), TaskStatus::TimedOut);
    gate.set_value();
    scheduler.wait_all();
}

// ===========================================================================
// Extension #2 — task dependency.
// ===========================================================================
TEST(SchedulerEdge, TaskDependencyBlocksExecution) {
    // Two workers: one will spin-wait on the dependency while the other
    // runs the dependency to completion.
    Scheduler scheduler(2);
    std::vector<int> order;
    std::mutex m;

    const TaskId a = scheduler.submit(Task([&order, &m] {
        std::this_thread::sleep_for(std::chrono::milliseconds(40));
        std::lock_guard<std::mutex> lock(m);
        order.push_back(1);
    }));

    Task b_task([&order, &m] {
        std::lock_guard<std::mutex> lock(m);
        order.push_back(2);
    }, Priority::Critical);  // higher priority, but depends on A
    b_task.depends_on(a);
    scheduler.submit(std::move(b_task));

    scheduler.wait_all();
    ASSERT_EQ(order.size(), 2u);
    EXPECT_EQ(order[0], 1);  // A ran first despite B's higher priority
    EXPECT_EQ(order[1], 2);
}

TEST(SchedulerEdge, TaskDependencyPropagatesCancel) {
    Scheduler scheduler(2);
    std::promise<void> gate;
    auto gf = gate.get_future();

    const TaskId a = scheduler.submit(Task([&gf] { gf.get(); }));

    Task b_task([] { /* should never run */ }, Priority::Critical);
    b_task.depends_on(a);
    const TaskId b = scheduler.submit(std::move(b_task));

    // Cancel A while it is still pending (blocked on the gate).
    EXPECT_TRUE(scheduler.cancel(a));
    gate.set_value();
    scheduler.wait_all();
    // B depends on a cancelled task => B is cancelled too.
    EXPECT_EQ(scheduler.status(b), TaskStatus::Cancelled);
}

// ===========================================================================
// Status / count / emptiness queries.
// ===========================================================================
TEST(SchedulerEdge, StatusOfNonExistentIsCancelled) {
    Scheduler scheduler(2);
    EXPECT_EQ(scheduler.status(12345), TaskStatus::Cancelled);
}

TEST(SchedulerEdge, IsEmptyAndPendingCount) {
    Scheduler scheduler(1);
    EXPECT_TRUE(scheduler.is_empty());
    EXPECT_EQ(scheduler.pending_count(), 0u);

    std::promise<void> gate;
    auto gf = gate.get_future();
    scheduler.submit(Task([&gf] { gf.get(); }));
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_FALSE(scheduler.is_empty());  // one Running
    gate.set_value();
    scheduler.wait_all();
    EXPECT_TRUE(scheduler.is_empty());
    EXPECT_EQ(scheduler.pending_count(), 0u);
}

TEST(SchedulerEdge, PendingCountReportsQueuedTasks) {
    Scheduler scheduler(1);
    std::promise<void> gate;
    auto gf = gate.get_future();
    scheduler.submit(Task([&gf] { gf.get(); }));  // block the worker
    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    for (int i = 0; i < 5; ++i) {
        scheduler.submit(Task([] {}));
    }
    EXPECT_EQ(scheduler.pending_count(), 5u);
    gate.set_value();
    scheduler.wait_all();
}

// ===========================================================================
// Task handle API.
// ===========================================================================
TEST(SchedulerEdge, TaskPriorityAccessors) {
    Task t([] {}, Priority::High);
    EXPECT_EQ(t.priority(), Priority::High);
    t.set_priority(Priority::Critical);
    EXPECT_EQ(t.priority(), Priority::Critical);
}

TEST(SchedulerEdge, TaskDependencyAccessor) {
    Task t([] {});
    EXPECT_EQ(t.dependency(), 0u);
    t.depends_on(42);
    EXPECT_EQ(t.dependency(), 42u);
}

TEST(SchedulerEdge, SubmitWithTimeoutNegativeMeansNoTimeout) {
    Scheduler scheduler(2);
    std::atomic<bool> ran{false};
    const TaskId id = scheduler.submit_with_timeout(
        Task([&ran] { ran.store(true); }), -1);
    scheduler.wait_all();
    EXPECT_TRUE(ran.load());
    EXPECT_EQ(scheduler.status(id), TaskStatus::Done);
}
