# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/c/log/CMakeLists.txt
#
#   Test leaf for c/log's suite, in DTest's C face
# (modules/test/c/test_suite.h), a CTest test with its runner in this
# directory:
#     - c_log_tests: the log's levels, codes, settings, records, writers and
#       times. They link the log's two units, desc's machines and units,
#       option_env's, the stream's console, file and template units with
#       c/filesys's library, which the file unit calls (as the stream's
#       own leaf links it), and c/sync's mutex (the runtime has the stream
#       itself), beside DTest's C face.
#     - c_log_contracts_tests: each of log.h's and log_options.h's functions
#       held to its header, null and edge arguments among them; the same
#       units, and event's djin, its own runner.
#     - c_log_lines_contracts_tests: whatever a record holds, one line of it
#       from each of the log's own writers, over random records too; the
#       same units, its own runner.
#     - c_log_own_hash_tests: the same suite and units built with a hash of
#       the suite's own for the codes' keys (D_CFG_EVENT_KEY_HASH), and the
#       keys always compared (D_CFG_EVENT_KEY_CHECK 2).
#     - c_log_no_options_tests: the same suite and units built without the
#       log's djin (D_CFG_LOG_OPTIONS 0), where the knobs decide alone.
#
#
# path:      /build/cmake/config/testing/djinterp/c/log/CMakeLists.txt
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.13
#                                                            revised: 2026.12.30
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/c/log")
set(_dtest     "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c")
set(_c         "${DJINTERP_SRC_ROOT}/djinterp/c")

find_package(Threads REQUIRED)

set(_log_units
    "${_c}/log/log.c"
    "${_c}/log/log_writers.c"
    ${DJINTERP_LOG_CODES_SOURCES}
    "${_c}/event/event_options.c"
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

djinterp_add_test_executable(c_log_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/log_tests_runner.c"
        "${_tests_dir}/log_tests.c"
        ${_log_units}
    INCLUDES  "${_tests_dir}"
    LIBRARIES djinterp_c_filesys)

target_link_libraries(c_log_tests PRIVATE Threads::Threads)

djinterp_add_test_executable(c_log_contracts_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/log_contracts_tests_runner.c"
        "${_tests_dir}/log_contracts_tests.c"
        ${_log_units}
    INCLUDES  "${_tests_dir}"
    LIBRARIES djinterp_c_filesys)

target_link_libraries(c_log_contracts_tests PRIVATE Threads::Threads)

djinterp_add_test_executable(c_log_lines_contracts_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/log_lines_contracts_tests_runner.c"
        "${_tests_dir}/log_lines_contracts_tests.c"
        ${_log_units}
    INCLUDES  "${_tests_dir}"
    LIBRARIES djinterp_c_filesys)

target_link_libraries(c_log_lines_contracts_tests PRIVATE Threads::Threads)

djinterp_add_test_executable(c_log_own_hash_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/log_contracts_tests_runner.c"
        "${_tests_dir}/log_contracts_tests.c"
        ${_log_units}
    INCLUDES  "${_tests_dir}"
    LIBRARIES djinterp_c_filesys
    DEFINES   D_CFG_EVENT_KEY_HASH=d_tests_log_key_hash
              D_CFG_EVENT_KEY_BASIS=5381u
              D_CFG_EVENT_KEY_CHECK=2)

target_link_libraries(c_log_own_hash_tests PRIVATE Threads::Threads)

djinterp_add_test_executable(c_log_no_options_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/log_contracts_tests_runner.c"
        "${_tests_dir}/log_contracts_tests.c"
        ${_log_units}
    INCLUDES  "${_tests_dir}"
    LIBRARIES djinterp_c_filesys
    DEFINES   D_CFG_LOG_OPTIONS=0)

target_link_libraries(c_log_no_options_tests PRIVATE Threads::Threads)
