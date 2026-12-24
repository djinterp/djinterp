# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/modules/parse/cpp/parser/CMakeLists.txt
#
#   Test leaf for parser/combinators.hpp, parser/parser.hpp and primitives.hpp:
# the runner in this directory, the section units from the tests tree.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.22
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/parse/cpp/parser")
file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/combinator_tests_*.cpp")

djinterp_add_test_executable(combinator_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/combinator_tests_runner.cpp"
        ${_sections}
    INCLUDES
        "${_tests_dir}")
