# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/cpp/util/pdf/
#                      pdf_canvas/CMakeLists.txt
#
#   Test leaf for the PDF canvas's suite, in DTest's C face: the runner in
# this directory, the suite's translation units globbed from the tests tree,
# the C canvas, its document renderer, the PDF template and its options, and
# the C PDF, document, template and placeholder units under them, the units
# their string output needs, and DTest's C face, from djinterp_c_test.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.09
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/cpp/util/pdf")
file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/pdf_canvas_tests*.cpp")

djinterp_add_test_executable(pdf_canvas_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/pdf_canvas_tests_runner.cpp"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/pdf/pdf_canvas.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/pdf/pdf_canvas_document_renderer.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/pdf/pdf_template.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/pdf/pdf_options.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/document/document_template.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/text/text_placeholder.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/document/document_attributes.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/document/document_renderer.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/pdf/pdf_metrics.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/pdf/pdf_builtin_backend.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/pdf/pdf_builtin_writer.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/pdf/pdf_document.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/pdf/pdf_backend.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/pdf/pdf_primitives.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/ostream/ostream_string.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/ostream/ostream_file.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/ostream/ostream_console.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/dstring.c"
    LIBRARIES
        djinterp_c_filesys
        djinterp_c_test
    INCLUDES
        "${_tests_dir}")
