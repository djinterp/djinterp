# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/c/meta/type_info_c/CMakeLists.txt
#
#   Test leaf for c/meta/type_info_c.h in the C spec form: the runner in this
# directory and the section translation units globbed from the tests tree. The
# header needs no source. DTest's C face comes from djinterp_c_test.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.28
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/c/meta")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/type_info_c_tests_*.c")

djinterp_add_test_executable(c_type_info_c_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/type_info_c_tests_runner.c"
        ${_sections}
    LIBRARIES
        djinterp_c_test
    INCLUDES
        "${_tests_dir}")
