# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/modules/test/c/test_env/CMakeLists.txt
#
#   Test leaf for modules/test/env/, the test-framework environment headers, in
# the C spec form: the runner in this directory and the section translation
# units globbed from the tests tree. The headers are header-only, so the only
# source is DTest's C face, which djinterp_c_runtime does not carry, so the
# leaf compiles it. The C++ leaf, ../../cpp/test_env/, runs the C++ side.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.12
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/test/c")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/test_env_tests_*.c")

djinterp_add_test_executable(c_test_env_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/test_env_tests_runner.c"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c"
    INCLUDES
        "${_tests_dir}")
