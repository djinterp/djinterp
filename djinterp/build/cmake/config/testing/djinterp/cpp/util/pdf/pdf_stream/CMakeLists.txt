# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/cpp/util/pdf/
#                      pdf_stream/CMakeLists.txt
#
#   Test leaf for the C++ PDF writer's stream suite, in DTest's C face: the
# runner in this directory, the suite's translation units globbed from the
# tests tree, the units the stream's string destination needs, the C PDF it
# is held to, from djinterp_c_pdf, and DTest's C face, from djinterp_c_test.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.11.09
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/cpp/util/pdf")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/pdf_stream_tests*.cpp")

djinterp_add_test_executable(pdf_stream_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/pdf_stream_tests_runner.cpp"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/ostream/ostream_string.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/ostream/ostream_file.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/ostream/ostream_console.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/dstring.c"
    LIBRARIES
        djinterp_c_pdf
        djinterp_c_filesys
        djinterp_c_test
    INCLUDES
        "${_tests_dir}")
