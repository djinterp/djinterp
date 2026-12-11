# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/c/util/pdf/
#                      pdf_canvas/CMakeLists.txt
#
#   Test leaf for the PDF canvas's C suite, in DTest's C face: the runner in
# this directory, the suite's translation units globbed from the tests tree,
# the canvas and the C PDF units under it, the string stream it gives bytes
# through, c/filesys, which the writer saves a file through, from
# djinterp_c_filesys, and DTest's C face, from djinterp_c_test.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.09
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/c/util/pdf")
file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/pdf_canvas_tests*.c")

djinterp_add_test_executable(c_pdf_canvas_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/pdf_canvas_tests_runner.c"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/pdf/pdf_canvas.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/pdf/pdf_metrics.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/pdf/pdf_builtin_backend.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/pdf/pdf_builtin_writer.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/pdf/pdf_document.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/pdf/pdf_backend.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/pdf/pdf_primitives.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/ostream/ostream_string.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/dstring.c"
    LIBRARIES
        djinterp_c_filesys
        djinterp_c_test
    INCLUDES
        "${_tests_dir}")
