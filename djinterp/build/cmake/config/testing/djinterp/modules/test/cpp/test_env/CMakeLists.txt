# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/modules/test/cpp/test_env/CMakeLists.txt
#
#   Test leaf for modules/test/env/, the test-framework environment headers,
# read in C++: the runner in this directory and the section translation units
# globbed from the tests tree, in DTest's C face, whose source the leaf
# compiles as the C leaf, ../../c/test_env/, does.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.12
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/test/cpp")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/test_env_tests_*.cpp")

djinterp_add_test_executable(cpp_test_env_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/test_env_tests_runner.cpp"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c"
    INCLUDES
        "${_tests_dir}")
