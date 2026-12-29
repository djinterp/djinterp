# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/modules/test/c/test_transcript/CMakeLists.txt
#
#   Test leaf for transcripts (modules/test/c/test_transcript.h):
# c_test_transcript_tests, registered tests of a transcript and a folder of
# them, a run that differs settled in each snapshot mode, a shell that ends
# early, the transcripts that are not well formed and the options, linking
# djinterp_c_test_text.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.27
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/test/c/transcript")

if ( (TARGET djinterp_c_test_main) AND
     (TARGET djinterp_c_test_text) )
    djinterp_add_test_executable(c_test_transcript_tests
        SOURCES
            "${_tests_dir}/transcript_tests.c"
        LIBRARIES
            djinterp_c_test_main
            djinterp_c_test_text)
endif()
