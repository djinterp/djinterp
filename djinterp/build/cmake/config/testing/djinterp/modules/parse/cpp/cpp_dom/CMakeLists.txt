# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/modules/parse/cpp/cpp_dom/CMakeLists.txt
#
#   Test leaf for parsers/cpp/cpp_dom.hpp and token/token.hpp:
# the runner in this directory, the section units from the tests tree.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.22
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/parse/cpp/parsers/cpp")
file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/cpp_dom_tests_*.cpp")

djinterp_add_test_executable(cpp_dom_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/cpp_dom_tests_runner.cpp"
        ${_sections}
    INCLUDES
        "${_tests_dir}")
