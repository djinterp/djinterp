# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/c/option/CMakeLists.txt
#
#   Test leaf for c/option's suites, three CTest tests:
#     - c_option_conformance_tests: each claim of body-options.tex's table,
#       its stated non-properties among them, a named check, in DTest's C
#       face (modules/test/c/test_suite.h) with its runner in this
#       directory. They link option's common, set and override units
#       beside DTest's C face.
#     - c_option_set_tests: t_option_set.c, option_set.h's pristine mark
#       and by-value status.
#     - c_option_set_compact_tests: t_option_set_compact.c, removal and
#       compaction against a model.
#   The last two are standalone programs that exit 0 only when every check
# passes.
#
#
# path:      /build/cmake/config/testing/djinterp/c/option/CMakeLists.txt
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.14
#                                                            revised: 2026.12.22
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
