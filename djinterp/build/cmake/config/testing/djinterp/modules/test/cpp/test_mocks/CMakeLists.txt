# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/modules/test/cpp/test_mocks/CMakeLists.txt
#
#   Test leaf for mock classes written of a header's interfaces,
# scripts/dtest/dtest_mocks.py run by dtest_mocks (dtest_mocks.cmake) as the
# program builds: cpp_test_mocks_tests, registered tests of the mocks of
# shapes.hpp's classes. Where the configure step finds no libclang to write
# them, its tests skip.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.27
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/test/cpp/mocks")

if (TARGET djinterp_c_test_main)
    djinterp_add_test_executable(cpp_test_mocks_tests
        SOURCES
            "${_tests_dir}/mocks_tests.cpp"
        LIBRARIES
            djinterp_c_test_main)
    dtest_mocks(cpp_test_mocks_tests
        HEADER "${_tests_dir}/shapes.hpp")
endif()
