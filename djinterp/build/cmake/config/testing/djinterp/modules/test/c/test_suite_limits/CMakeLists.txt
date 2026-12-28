# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/modules/test/c/test_suite_limits/CMakeLists.txt
#
#   Test leaf for the time limits of modules/test/c/test_suite.h that a build
# opts into: the watchdog (D_CFG_TEST_TIMEOUT_WATCHDOG) and isolation
# (D_CFG_TEST_ISOLATE), which this leaf sets. Isolation runs a test in a fork,
# or in the program run again for it, as on Windows, where the watchdog's cases
# skip. The runner in this directory, the section translation units globbed
# from the tests tree, DTest's C face built with the knobs, and the watchdog's
# thread (dmutex.c) and what it stands on.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.03
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/test/c")

file(GLOB _sections CONFIGURE_DEPENDS
     "${_tests_dir}/test_suite_limits_tests_*.c")

djinterp_add_test_executable(c_test_suite_limits_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/test_suite_limits_tests_runner.c"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/sync/dmutex.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/dtime.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/string_fn.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/memory/dmemory.c"
    DEFINES
        D_CFG_TEST_TIMEOUT_WATCHDOG=1
        D_CFG_TEST_ISOLATE=1
    INCLUDES
        "${_tests_dir}")

find_package(Threads REQUIRED)
target_link_libraries(c_test_suite_limits_tests PRIVATE Threads::Threads)

#   The same suite with each test's children the program run again
# (test_child.h, --child=exec): every isolated test runs in the suite run
# again for it, as Windows' always do.
if (BUILD_TESTING AND (NOT WIN32))
    add_test(NAME              c_test_suite_limits_tests_exec
             COMMAND           c_test_suite_limits_tests --child=exec
             WORKING_DIRECTORY "$<TARGET_FILE_DIR:c_test_suite_limits_tests>")
    get_test_property(c_test_suite_limits_tests LABELS _labels)
    if (_labels)
        set_tests_properties(c_test_suite_limits_tests_exec PROPERTIES
                             LABELS "${_labels}")
    endif()
endif()
