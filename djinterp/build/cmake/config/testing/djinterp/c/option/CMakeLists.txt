# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/c/option/CMakeLists.txt
#
#   Test leaf for c/option's conformance suite, in DTest's C face
# (modules/test/c/test_suite.h), a CTest test with its runner in this
# directory:
#     - c_option_conformance_tests: each claim of body-options.tex's table,
#       its stated non-properties among them, a named check. They link
#       option's common, set and override units beside DTest's C face.
#
#
# path:      /build/cmake/config/testing/djinterp/c/option/CMakeLists.txt
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.14
#                                                            revised: 2026.12.14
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
