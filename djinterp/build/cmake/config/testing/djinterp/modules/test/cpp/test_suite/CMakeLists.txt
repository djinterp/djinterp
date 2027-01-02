# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/modules/test/cpp/test_suite/CMakeLists.txt
#
#   Test leaf for DTest's C face, modules/test/c/test_suite.h, as C++ suites
# use it: the runner in this directory, which hands the suite's spec to C++'s
# run_module, the section translation units globbed from the tests tree, and
# the C face's one source, which djinterp_c_runtime does not yet carry; and
# test_options.c and test_cvar.c, with the containers they use, which the C
# linkage section calls from C++. The C face's own suite is
# c_test_suite_tests, in modules/test/c/test_suite. The same suite runs again
# with its children run again, and is built again with worker threads
# (D_CFG_TEST_JOBS_THREADS), over c/sync's threads.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.11.15
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/test/cpp")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/test_suite_tests_*.cpp")
list(FILTER _sections EXCLUDE REGEX "_tests_(runner|main)\\.cpp$")

djinterp_add_test_executable(test_suite_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/test_suite_tests_runner.cpp"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_options.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_cvar.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/container/map/min_enum_map.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/container/registry/registry.c"
    INCLUDES
        "${_tests_dir}")

#   The same suite with each ending check's child the program run again
# (c/test_child.h, --child=exec), as Windows' always is.
if (BUILD_TESTING)
    add_test(NAME              test_suite_tests_exec
             COMMAND           test_suite_tests --child=exec
             WORKING_DIRECTORY "$<TARGET_FILE_DIR:test_suite_tests>")
    get_test_property(test_suite_tests LABELS _labels)
    if (_labels)
        set_tests_properties(test_suite_tests_exec PROPERTIES
                             LABELS "${_labels}")
    endif()
endif()

#   The same suite in jobs whose workers are the program run again
# (c/test_child.h, --child=exec), as Windows' always are: each worker runs
# the suite again and takes its tests by where they were written.
if (BUILD_TESTING AND (NOT WIN32))
    add_test(NAME              test_suite_tests_jobs_exec
             COMMAND           test_suite_tests --jobs=4 --child=exec
             WORKING_DIRECTORY "$<TARGET_FILE_DIR:test_suite_tests>")
    get_test_property(test_suite_tests LABELS _labels)
    if (_labels)
        set_tests_properties(test_suite_tests_jobs_exec PROPERTIES
                             LABELS "${_labels}")
    endif()
endif()

#   The same suite built with worker threads (c/test_jobs.h), which need
# c/sync's threads: its jobs block runs inner modules in them.
djinterp_add_test_executable(test_suite_threads_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/test_suite_tests_runner.cpp"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_options.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_cvar.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/container/map/min_enum_map.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/container/registry/registry.c"
    DEFINES
        D_CFG_TEST_JOBS_THREADS=1
    INCLUDES
        "${_tests_dir}"
    LIBRARIES
        djinterp_c_sync)
