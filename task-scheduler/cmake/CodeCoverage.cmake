# CodeCoverage.cmake
#
# Provides the `coverage_report` custom target that runs the test suite and
# produces a JSON coverage report via gcovr. Expects ENABLE_COVERAGE=ON at the
# top-level CMakeLists so that compilation flags (-fprofile-arcs
# -ftest-coverage) are in effect.
#
# Outputs:
#   ${CMAKE_BINARY_DIR}/coverage.json   - machine-readable report
#   ${CMAKE_BINARY_DIR}/coverage.html   - human-readable report
#
# The scripts/check_coverage.sh wrapper asserts the thresholds and is what
# the Harbor test runner invokes.

find_program(GCOVR_EXECUTABLE gcovr)

if(NOT GCOVR_EXECUTABLE)
    message(WARNING "gcovr not found; coverage_report target will be unavailable")
    return()
endif()

add_custom_target(coverage_report
    # 1. Run the tests so .gcda files are written out.
    COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure
    # 2. Generate JSON + HTML reports.
    COMMAND ${GCOVR_EXECUTABLE}
        --root ${CMAKE_SOURCE_DIR}
        --build-root ${CMAKE_BINARY_DIR}
        --json-coverage-pretty ${CMAKE_BINARY_DIR}/coverage.json
        --html ${CMAKE_BINARY_DIR}/coverage.html
        --exclude ${CMAKE_BINARY_DIR}/_deps
        --exclude ${CMAKE_SOURCE_DIR}/tests
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    COMMENT "Running tests and generating coverage report"
    VERBATIM
)
