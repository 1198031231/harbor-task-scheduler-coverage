include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.tar.gz
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(test_scheduler_basic
    test_scheduler_basic.cpp)
target_link_libraries(test_scheduler_basic PRIVATE task_scheduler GTest::gtest_main)

add_executable(test_scheduler_edge
    test_scheduler_edge.cpp)
target_link_libraries(test_scheduler_edge PRIVATE task_scheduler GTest::gtest_main)

add_executable(test_scheduler_concurrency
    test_scheduler_concurrency.cpp)
target_link_libraries(test_scheduler_concurrency PRIVATE task_scheduler GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(test_scheduler_basic)
gtest_discover_tests(test_scheduler_edge)
gtest_discover_tests(test_scheduler_concurrency)
