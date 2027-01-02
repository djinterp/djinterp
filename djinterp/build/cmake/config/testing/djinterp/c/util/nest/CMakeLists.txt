# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/c/util/nest/CMakeLists.txt
#
#   Test leaf for c/util/nest.h, one walker for n-ary nodes, in the C spec
# form: the runner in this directory, the section translation units globbed
# from the tests tree, and DTest's C face, from djinterp_c_test.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2027.01.01
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/c/util")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/nest_tests_*.c")

djinterp_add_test_executable(c_util_nest_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/nest_tests_runner.c"
        ${_sections}
    LIBRARIES
        djinterp_c_core
        djinterp_c_test
    INCLUDES
        "${_tests_dir}")
