#pragma once

#include <stdexcept>
#include <string>

namespace task_scheduler {

// Base error type for all task_scheduler exceptions.
class TaskError : public std::runtime_error {
public:
    explicit TaskError(const std::string& msg) : std::runtime_error(msg) {}
};

// Thrown when a task is in a state that does not allow the requested operation.
class InvalidTaskState : public TaskError {
public:
    using TaskError::TaskError;
};

// Thrown when a dependency cannot be resolved (missing, cycle, etc.).
class InvalidDependency : public TaskError {
public:
    using TaskError::TaskError;
};

} // namespace task_scheduler
