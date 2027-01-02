# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/modules/test/c/test_object/CMakeLists.txt
#
#   Test leaf for modules/test/c/test_object.h and test_metadata.h, the shared
# test node and its container of borrowed rows, in the C spec form: the runner
# in this directory and the section translation units globbed from the tests
# tree. It compiles both sources, and DTest's C face for the runner.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.24
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/test/c")
set(_test_src  "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/test_object_tests_*.c")

djinterp_add_test_executable(c_test_object_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/test_object_tests_runner.c"
        ${_sections}
        "${_test_src}/test_object.c"
        "${_test_src}/test_metadata.c"
        "${_test_src}/test_suite.c"
    INCLUDES
        "${_tests_dir}")
