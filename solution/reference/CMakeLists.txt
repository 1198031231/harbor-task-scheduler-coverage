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
# REFERENCE FIX for Bug #4: the original CMakeLists only set CMAKE_CXX_FLAGS,
# which propagates to the compiler driver but NOT to the linker line. The
# resulting binaries failed to link with `undefined reference to __gcov_*`.
# Adding CMAKE_EXE_LINKER_FLAGS (or, equivalently, add_link_options) makes
# the linker pull in libgcov and emit .gcda files at runtime.
# ---------------------------------------------------------------------------
if(ENABLE_COVERAGE)
    set(CMAKE_CXX_FLAGS
        "${CMAKE_CXX_FLAGS} -fprofile-arcs -ftest-coverage")
    set(CMAKE_EXE_LINKER_FLAGS
        "${CMAKE_EXE_LINKER_FLAGS} --coverage")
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
# Coverage helpers
# ---------------------------------------------------------------------------
if(ENABLE_COVERAGE)
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/CodeCoverage.cmake)
endif()
