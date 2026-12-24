# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/cpp/container/buffer_types/CMakeLists.txt
#
#   Test leaf for text_buffer.hpp and byte_buffer.hpp:
# the runner in this directory, the section units from the tests tree.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.22
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/cpp/container/buffer")
file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/buffer_types_tests_*.cpp")

djinterp_add_test_executable(buffer_types_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/buffer_types_tests_runner.cpp"
        ${_sections}
    INCLUDES
        "${_tests_dir}")
