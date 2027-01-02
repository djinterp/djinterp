# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/modules/test/c/test_wrap/CMakeLists.txt
#
#   Test leaf for the wrappers of the C library's time and file calls,
# modules/test/c/test_wrap.c and test_wrap_files.c: a program of registered
# tests whose link wraps each call (dtest_wrap_libc), so a test's clock and
# its faults reach code that calls the C library directly. Built where the
# wrap is: an ELF system.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.26
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/test/c/wrap")

if ( (TARGET djinterp_c_test_main) AND
     (TARGET djinterp_c_test_wrap) AND
     (CMAKE_EXECUTABLE_FORMAT STREQUAL "ELF") )
    djinterp_add_test_executable(c_test_wrap_tests
        SOURCES
            "${_tests_dir}/wrap_tests.c"
        LIBRARIES
            djinterp_c_test_main)
    dtest_wrap_libc(c_test_wrap_tests TIME FILES)
endif()
