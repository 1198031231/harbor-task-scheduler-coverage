cmake_minimum_required(VERSION 3.20)
project(task_scheduler CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---------------------------------------------------------------------------
# Build options
# ---------------------------------------------------------------------------
option(BUILD_TESTING "Build the test suite" ON)
option(ENABLE_COVERAGE "Enable code coverage instrumentation" OFF)

# ---------------------------------------------------------------------------
# Coverage instrumentation
# ---------------------------------------------------------------------------
# NOTE: see cmake/CodeCoverage.cmake for the helper that turns coverage data
# into a gcovr report. When ENABLE_COVERAGE=ON the project is compiled with
# -fprofile-arcs -ftest-coverage so that .gcno / .gcda files are emitted.
# ---------------------------------------------------------------------------
if(ENABLE_COVERAGE)
    set(CMAKE_CXX_FLAGS
        "${CMAKE_CXX_FLAGS} -fprofile-arcs -ftest-coverage")
endif()

# ---------------------------------------------------------------------------
# The library under test
# ---------------------------------------------------------------------------
add_library(task_scheduler STATIC
    src/scheduler.cpp
    src/task.cpp
    src/thread_pool.cpp
)

target_include_directories(task_scheduler
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

find_package(Threads REQUIRED)
target_link_libraries(task_scheduler PUBLIC Threads::Threads)

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()

# ---------------------------------------------------------------------------
# Coverage helpers (only loaded when ENABLE_COVERAGE=ON so a plain build is
# never blocked by missing gcovr / python3)
# ---------------------------------------------------------------------------
if(ENABLE_COVERAGE)
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/CodeCoverage.cmake)
endif()
