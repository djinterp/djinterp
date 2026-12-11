# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/cpp/util/document/
#                      document_parity/CMakeLists.txt
#
#   Test leaf for the document model's parity suite, in DTest's C face: the
# runner in this directory, the suite's translation units globbed from the
# tests tree, c/util/document's sources, the string and stream units they
# write through, the C parse module's scanner and the units it stands on,
# which the layout parser reads with, and DTest's C face, from
# djinterp_c_test.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.10
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/cpp/util/document")
set(_src_dir   "${DJINTERP_SRC_ROOT}/djinterp/c")
set(_parse_dir "${DJINTERP_SRC_ROOT}/djinterp/modules/parse/c")
file(GLOB _sections CONFIGURE_DEPENDS
    "${_tests_dir}/document_parity_tests*.cpp")

djinterp_add_test_executable(document_parity_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/document_parity_tests_runner.cpp"
        ${_sections}
        "${_src_dir}/util/document/document_attributes.c"
        "${_src_dir}/util/document/document_bundle.c"
        "${_src_dir}/util/document/document.c"
        "${_src_dir}/util/document/document_dialect.c"
        "${_src_dir}/util/document/document_format.c"
        "${_src_dir}/util/document/document_renderer.c"
        "${_src_dir}/util/document/document_printer.c"
        "${_src_dir}/util/document/markdown_document_renderer.c"
        "${_src_dir}/util/document/markup_document_renderer.c"
        "${_src_dir}/util/document/document_table.c"
        "${_src_dir}/util/document/document_template.c"
        "${_src_dir}/util/document/document_writer.c"
        "${_src_dir}/util/document/layout/layout.c"
        "${_src_dir}/util/document/layout/layout_build.c"
        "${_src_dir}/util/document/layout/layout_interpret.c"
        "${_src_dir}/util/document/layout/layout_parse.c"
        "${_src_dir}/util/document/report_dialect.c"
        "${_src_dir}/util/document/report_surfaces.c"
        "${_src_dir}/util/document/title_page.c"
        "${_src_dir}/util/document/table_model_render.c"
        "${_src_dir}/util/document/table_model_dialect.c"
        "${_src_dir}/text/text_placeholder.c"
        "${_src_dir}/util/output/output_packaging.c"
        "${_src_dir}/util/ostream/ostream_file.c"
        "${_src_dir}/util/ostream/ostream_string.c"
        "${_src_dir}/dstring.c"
        "${DJINTERP_SRC_ROOT}/djinterp/cpp/util/compress/compress.cpp"
        "${DJINTERP_SRC_ROOT}/djinterp/cpp/util/archive/archive.cpp"
        "${_parse_dir}/expr/scan.c"
        "${_parse_dir}/expr/signature.c"
        "${_parse_dir}/storage.c"
        "${_parse_dir}/diagnostic.c"
    LIBRARIES
        djinterp_c_test
        djinterp_c_runtime
        djinterp_c_filesys
    INCLUDES
        "${_tests_dir}")
