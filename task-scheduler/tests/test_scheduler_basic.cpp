#include "../include/task_scheduler/scheduler.h"
#include "../include/task_scheduler/task.h"
#include "../include/task_scheduler/exceptions.h"

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <future>
#include <thread>

using namespace task_scheduler;

// A few happy-path tests. These are intentionally shallow and do NOT exercise
// the full public API surface; raising the interface coverage to the required
// threshold means adding more tests of your own.
//
// Note: the bugs intentionally left in the implementation are NOT exercised
// by these tests. Finding and fixing them is part of the task.

TEST(SchedulerBasic, SubmitsAndRunsTask) {
    Scheduler scheduler(2);
    std::atomic<bool> ran{false};
    scheduler.submit(Task([&ran] { ran.store(true); }));
    scheduler.wait_all();
    EXPECT_TRUE(ran.load());
}

TEST(SchedulerBasic, ReportsDoneStatus) {
    Scheduler scheduler(2);
    std::promise<void> p;
    auto f = p.get_future();
    const TaskId id = scheduler.submit(Task([&p] { p.set_value(); }));
    f.get();
    scheduler.wait_all();
    EXPECT_EQ(scheduler.status(id), TaskStatus::Done);
}

TEST(SchedulerBasic, EmptyTaskThrows) {
    Scheduler scheduler(2);
    EXPECT_THROW(
        scheduler.submit(Task(std::function<void()>())),
        TaskError);
}
