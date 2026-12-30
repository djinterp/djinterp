# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/c/option/CMakeLists.txt
#
#   Test leaf for c/option's suites, ten CTest tests:
#     - c_option_conformance_tests: each claim of body-options.tex's table,
#       its stated non-properties among them, a named check, in DTest's C
#       face (modules/test/c/test_suite.h) with its runner in this
#       directory. They link option's common, set and override units
#       beside DTest's C face.
#     - c_option_core_tests: the core's contracts, option_common.h's and
#       option_override_common.h's functions each held to its header, in
#       DTest's C face, with its runner here and the same units.
#     - c_option_set_contracts_tests: the set's contracts, each function of
#       option_set_common.h held to its header, likewise.
#     - c_option_diff_contracts_tests: the difference's contracts, each
#       function of option_diff_common.h held to its header, likewise.
#     - c_option_set_tests: t_option_set.c, option_set.h's pristine mark
#       and by-value status.
#     - c_option_set_compact_tests: t_option_set_compact.c, removal and
#       compaction against a model.
#     - c_option_env_tests: tests/unintegrated's t_option_env.c, the
#       machine environment: declaring, binding, scopes, frames, scripts,
#       getenv, text, compaction and djins made from tables, against a
#       model.
#     - c_option_env_registry_tests: t_option_env_registry.c, the djin
#       registry.
#     - c_option_env_threads_tests: t_option_env_threads.c, readers and two
#       writers on one frame, with D_CFG_OPTION_THREADSAFE at 1 and c/sync's
#       library, which brings the platform's threads.
#     - c_option_env_host_reader_tests: t_option_env_host_reader.c, imports
#       through the build's reader alone, with D_CFG_OPTION_ENV_GETENV_C at
#       0 and D_CFG_OPTION_ENV_GETENV naming the test's, as a wasm module
#       names its host's.
#   The last six are standalone programs that exit 0 only when every check
# passes.
#
#
# path:      /build/cmake/config/testing/djinterp/c/option/CMakeLists.txt
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.14
#                                                            revised: 2026.12.28
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/c/option")
set(_dtest     "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c")
set(_c         "${DJINTERP_SRC_ROOT}/djinterp/c")

djinterp_add_test_executable(c_option_conformance_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/option_conformance_tests_runner.c"
        "${_tests_dir}/option_conformance_tests.c"
        "${_c}/option/option_common.c"
        "${_c}/option/option_set_common.c"
        "${_c}/option/option_override_common.c"
        "${_dtest}"
    INCLUDES  "${_tests_dir}")

djinterp_add_test_executable(c_option_core_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/option_core_tests_runner.c"
        "${_tests_dir}/option_core_tests.c"
        "${_c}/option/option_common.c"
        "${_c}/option/option_set_common.c"
        "${_c}/option/option_override_common.c"
        "${_dtest}"
    INCLUDES  "${_tests_dir}")

djinterp_add_test_executable(c_option_set_contracts_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/option_set_contracts_tests_runner.c"
        "${_tests_dir}/option_set_contracts_tests.c"
        "${_c}/option/option_common.c"
        "${_c}/option/option_set_common.c"
        "${_dtest}"
    INCLUDES  "${_tests_dir}")

djinterp_add_test_executable(c_option_diff_contracts_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/option_diff_contracts_tests_runner.c"
        "${_tests_dir}/option_diff_contracts_tests.c"
        "${_c}/option/option_common.c"
        "${_c}/option/option_set_common.c"
        "${_c}/option/option_diff_common.c"
        "${_dtest}"
    INCLUDES  "${_tests_dir}")

djinterp_add_test_executable(c_option_set_tests
    SOURCES
        "${_tests_dir}/t_option_set.c"
        "${_c}/option/option_set.c"
        "${_c}/option/option_common.c")

djinterp_add_test_executable(c_option_set_compact_tests
    SOURCES
        "${_tests_dir}/t_option_set_compact.c"
        "${_c}/option/option_set_common.c"
        "${_c}/option/option_common.c")

set(_unintegrated "${DJINTERP_TESTS_ROOT}/unintegrated/c/option")

djinterp_add_test_executable(c_option_env_tests
    SOURCES
        "${_unintegrated}/t_option_env.c"
        "${_c}/option/option_env.c"
        "${_c}/option/option_env_report.c"
        "${_c}/option/option_set_common.c"
        "${_c}/option/option_common.c"
        "${_c}/util/ostream/ostream_console.c")

djinterp_add_test_executable(c_option_env_registry_tests
    SOURCES
        "${_unintegrated}/t_option_env_registry.c"
        "${_c}/option/option_env.c"
        "${_c}/option/option_env_registry.c"
        "${_c}/option/option_set_common.c"
        "${_c}/option/option_common.c")

djinterp_add_test_executable(c_option_env_threads_tests
    SOURCES
        "${_unintegrated}/t_option_env_threads.c"
        "${_c}/option/option_env.c"
        "${_c}/option/option_env_registry.c"
        "${_c}/option/option_env_report.c"
        "${_c}/option/option_set_common.c"
        "${_c}/option/option_common.c"
        "${_c}/util/ostream/ostream_console.c"
    DEFINES   D_CFG_OPTION_THREADSAFE=1
    LIBRARIES djinterp_c_sync)

djinterp_add_test_executable(c_option_env_host_reader_tests
    SOURCES
        "${_unintegrated}/t_option_env_host_reader.c"
        "${_c}/option/option_env.c"
        "${_c}/option/option_set_common.c"
        "${_c}/option/option_common.c"
    DEFINES   D_CFG_OPTION_ENV_GETENV_C=0
              D_CFG_OPTION_ENV_GETENV=d_tests_option_env_host_getenv)
