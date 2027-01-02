# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/modules/test/cpp/test_pattern/CMakeLists.txt
#
#   Test leaf for the C++ face's patterns (modules/test/cpp/test_pattern.hpp):
# cpp_test_pattern_tests, registered tests of the matcher met and failed,
# its patterns given and in a file, its options, and its check as a run
# records it, linking djinterp_c_test_text.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.27
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/test/cpp/pattern")

if ( (TARGET djinterp_c_test_main) AND
     (TARGET djinterp_c_test_text) )
    djinterp_add_test_executable(cpp_test_pattern_tests
        SOURCES
            "${_tests_dir}/pattern_tests.cpp"
        LIBRARIES
            djinterp_c_test_main
            djinterp_c_test_text)
endif()
