# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/modules/test/c/test_suite/CMakeLists.txt
#
#   Test leaf for DTest's C face, modules/test/c/test_suite.h, in the C spec
# form: the runner in this directory, the section translation units globbed
# from the tests tree, and the module's one source, which djinterp_c_runtime
# does not carry, so the leaf compiles it. The same suite runs again in
# jobs and with its children run again, and is built again with worker
# threads (D_CFG_TEST_JOBS_THREADS), over c/sync's threads.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.11.05
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/test/c")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/test_suite_tests_*.c")

djinterp_add_test_executable(c_test_suite_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/test_suite_tests_runner.c"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c"
    INCLUDES
        "${_tests_dir}")

#   The same suite in jobs, four tests at a time (test_jobs.h), in worker
# processes: forks, or on Windows the program run again; where none are
# built it runs one at a time and says why. Its tests keep their files and
# directories apart, so its verdicts are those of the run one at a time.
if (BUILD_TESTING)
    add_test(NAME              c_test_suite_tests_jobs
             COMMAND           c_test_suite_tests --jobs=4
             WORKING_DIRECTORY "$<TARGET_FILE_DIR:c_test_suite_tests>")
    get_test_property(c_test_suite_tests LABELS _labels)
    if (_labels)
        set_tests_properties(c_test_suite_tests_jobs PROPERTIES
                             LABELS "${_labels}")
    endif()
endif()

#   The same suite with each test's children the program run again
# (test_child.h, --child=exec): every ending check's child runs the suite
# again, as far as the check, as Windows' always do.
if (BUILD_TESTING)
    add_test(NAME              c_test_suite_tests_exec
             COMMAND           c_test_suite_tests --child=exec
             WORKING_DIRECTORY "$<TARGET_FILE_DIR:c_test_suite_tests>")
    get_test_property(c_test_suite_tests LABELS _labels)
    if (_labels)
        set_tests_properties(c_test_suite_tests_exec PROPERTIES
                             LABELS "${_labels}")
    endif()
endif()

#   The same suite in jobs whose workers are the program run again
# (test_child.h, --child=exec), as Windows' always are: each worker runs the
# suite again and takes its tests by their places in the run's modules.
if (BUILD_TESTING AND (NOT WIN32))
    add_test(NAME              c_test_suite_tests_jobs_exec
             COMMAND           c_test_suite_tests --jobs=4 --child=exec
             WORKING_DIRECTORY "$<TARGET_FILE_DIR:c_test_suite_tests>")
    get_test_property(c_test_suite_tests LABELS _labels)
    if (_labels)
        set_tests_properties(c_test_suite_tests_jobs_exec PROPERTIES
                             LABELS "${_labels}")
    endif()
endif()

#   The same suite built with worker threads (test_jobs.h), which need
# c/sync's threads, and run in four of them: DTest's own state each thread's
# own, and the blocks whose tests use what the whole process shares tagged
# serial in this build, so each of their tests runs alone.
djinterp_add_test_executable(c_test_suite_threads_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/test_suite_tests_runner.c"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c"
    DEFINES
        D_CFG_TEST_JOBS_THREADS=1
    INCLUDES
        "${_tests_dir}"
    LIBRARIES
        djinterp_c_sync)

if (BUILD_TESTING)
    add_test(NAME              c_test_suite_tests_threads
             COMMAND           c_test_suite_threads_tests --jobs=4
                               --jobs-mode=thread
             WORKING_DIRECTORY "$<TARGET_FILE_DIR:c_test_suite_threads_tests>")
    get_test_property(c_test_suite_threads_tests LABELS _labels)
    if (_labels)
        set_tests_properties(c_test_suite_tests_threads PROPERTIES
                             LABELS "${_labels}")
    endif()
endif()
