# =============================================================================
# djinterp [test] -
# build/cmake/config/testing/djinterp/c/util/dvalue/CMakeLists.txt
#
#   Test leaf for c/util/dvalue.h, the tagged value, in the C spec form, two
# CTest tests with their runners in this directory:
#     - c_dvalue_tests: the value's behaviour, its sections globbed from the
#       tests tree, against dvalue.c.
#     - c_dvalue_alloc_tests: every allocation failed in turn, white box: its
#       suite includes dvalue.c, so the target links no copy of it.
# DTest's C face comes from djinterp_c_test, which every test program links.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.02
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/c/util/dvalue")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/dvalue_tests_*.c")

djinterp_add_test_executable(c_dvalue_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/dvalue_tests_runner.c"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/dvalue.c"
    INCLUDES
        "${_tests_dir}")

djinterp_add_test_executable(c_dvalue_alloc_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/dvalue_alloc_tests_runner.c"
        "${_tests_dir}/dvalue_alloc_tests.c"
    INCLUDES
        "${_tests_dir}")
