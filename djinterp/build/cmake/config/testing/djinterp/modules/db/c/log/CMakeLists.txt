# =============================================================================
# djinterp [test] -
# build/cmake/config/testing/djinterp/modules/db/c/log/CMakeLists.txt
#
#   Test leaf for db's codes for the log (modules/db/c/db_log.h), in DTest's C
# face, a CTest test with its runner in this directory:
#     - c_db_log_tests: both tables, their registration, the vendor's
#       message, and db's own djin. It links the log and option_env, as a
#       program that logs db's failures does, and none of the vendors'
#       clients.
#     - c_db_log_no_message_tests: the same suite built with
#       D_CFG_DB_LOG_VENDOR_MESSAGE 0, where the run's setting cannot let a
#       vendor's message in.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.11.19
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/db/c")
set(_c         "${DJINTERP_SRC_ROOT}/djinterp/c")
set(_dtest     "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c")

find_package(Threads REQUIRED)

set(_db_log_suite
        "${CMAKE_CURRENT_SOURCE_DIR}/db_log_tests_runner.c"
        "${_tests_dir}/db_log_tests.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/db/c/db_log.c"
        "${_c}/log/log.c"
        "${_c}/log/log_writers.c"
        ${DJINTERP_LOG_CODES_SOURCES}
        "${_c}/desc/desc_machines.c"
        "${_c}/desc/desc_units.c"
        "${_c}/desc/desc_options.c"
        "${_c}/option/option_env.c"
        "${_c}/option/option_env_registry.c"
        "${_c}/option/option_set_common.c"
        "${_c}/option/option_common.c"
        "${_c}/util/ostream/ostream_console.c"
        "${_c}/util/ostream/ostream_file.c"
        "${_c}/text/ostream_template.c"
        "${_c}/sync/dmutex.c"
        "${_dtest}")

djinterp_add_test_executable(c_db_log_tests
    SOURCES   ${_db_log_suite}
    INCLUDES  "${_tests_dir}"
    LIBRARIES djinterp_c_filesys)
target_link_libraries(c_db_log_tests PRIVATE Threads::Threads)

# the suite where the build leaves a vendor's message out, and a run's
# setting is refused when it would let it in
djinterp_add_test_executable(c_db_log_no_message_tests
    SOURCES   ${_db_log_suite}
    INCLUDES  "${_tests_dir}"
    DEFINES   D_CFG_DB_LOG_VENDOR_MESSAGE=0
    LIBRARIES djinterp_c_filesys)
target_link_libraries(c_db_log_no_message_tests PRIVATE Threads::Threads)
