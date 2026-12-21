# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/c/util/dhash/CMakeLists.txt
#
#   Test leaf for c/util/dhash.h, header-only 64-bit hashing, in the C spec
# form: the runner in this directory, the section translation units globbed
# from the tests tree, and DTest's C face, from djinterp_c_test.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.19
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/c/util")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/dhash_tests_*.c")

djinterp_add_test_executable(c_util_dhash_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/dhash_tests_runner.c"
        ${_sections}
    LIBRARIES
        djinterp_c_test
    INCLUDES
        "${_tests_dir}")
