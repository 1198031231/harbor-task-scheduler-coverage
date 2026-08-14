#include "../include/task_scheduler/task.h"

namespace task_scheduler {

Task::Task(std::function<void()> work, Priority p)
    : impl_(std::make_shared<detail::TaskImpl>()) {
    impl_->work = std::move(work);
    impl_->priority = p;
}

} // namespace task_scheduler
