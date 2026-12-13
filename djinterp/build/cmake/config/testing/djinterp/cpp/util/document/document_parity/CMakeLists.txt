# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/cpp/util/document/
#                      document_parity/CMakeLists.txt
#
#   Test leaf for the document model's parity suite, in DTest's C face: the
# runner in this directory, the suite's translation units globbed from the
# tests tree, the string and stream units it writes through, c/util/document
# with the scanner its layout parser reads with, from djinterp_c_document,
# and DTest's C face, from djinterp_c_test.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.10
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/cpp/util/document")
set(_src_dir "${DJINTERP_SRC_ROOT}/djinterp/c")
file(GLOB _sections CONFIGURE_DEPENDS
    "${_tests_dir}/document_parity_tests*.cpp")

djinterp_add_test_executable(document_parity_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/document_parity_tests_runner.cpp"
        ${_sections}
        "${_src_dir}/util/ostream/ostream_file.c"
        "${_src_dir}/util/ostream/ostream_string.c"
        "${_src_dir}/dstring.c"
        "${DJINTERP_SRC_ROOT}/djinterp/cpp/util/compress/compress.cpp"
        "${DJINTERP_SRC_ROOT}/djinterp/cpp/util/archive/archive.cpp"
    LIBRARIES
        djinterp_c_document
        djinterp_c_test
        djinterp_c_runtime
        djinterp_c_filesys
    INCLUDES
        "${_tests_dir}")
