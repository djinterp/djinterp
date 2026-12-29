# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/modules/test/cpp/test_transcript/CMakeLists.txt
#
#   Test leaf for the C++ face's transcripts: cpp_test_transcript_tests,
# registered tests of the shell and the update mode the C++ face's runner
# gives a transcript checked with no suite, linking djinterp_c_test_text.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.27
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/test/cpp/transcript")

if ( (TARGET djinterp_c_test_main) AND
     (TARGET djinterp_c_test_text) )
    djinterp_add_test_executable(cpp_test_transcript_tests
        SOURCES
            "${_tests_dir}/transcript_tests.cpp"
        LIBRARIES
            djinterp_c_test_main
            djinterp_c_test_text)
endif()
