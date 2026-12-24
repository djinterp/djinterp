# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/cpp/container/tree/nary/CMakeLists.txt
#
#   Test leaf for nary_tree.hpp:
# the runner in this directory, the section units from the tests tree.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.22
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/cpp/container/tree/nary")
file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/nary_tree_tests_*.cpp")

djinterp_add_test_executable(nary_tree_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/nary_tree_tests_runner.cpp"
        ${_sections}
    INCLUDES
        "${_tests_dir}")
