# =============================================================================
# djinterp - build/cmake/djinterp/document.cmake
#
#   djinterp_c_pdf: c/util/pdf's C, the PDF writer and its canvas: the
# objects, the backend's table and the built-in backend, the writer, the
# document, the metrics and the canvas. It stands on its own, over the
# runtime and c/filesys, which the writer opens its file with.
#   djinterp_c_document: c/util/document's C, over djinterp_c_pdf: the
# document model, its renderers, dialects, templates and tables, the title
# page, the bundle, the layout language, and the bridge between a document
# and the PDF canvas (pdf_canvas_document_renderer.c). The PDF template and
# its options go with the bridge: pdf_template.c applies a template to a
# canvas through it, and pdf_options.c sets a template's options, so in
# djinterp_c_pdf either would call into this library. Beside them,
# c/text/text_placeholder.c, which the templates fill, and
# c/util/output/output_packaging.c, which the bundle packs with. Libraries
# follow modules (ruled 2026.12.13), so a program that writes a PDF with no
# document model links djinterp_c_pdf alone.
# =============================================================================

set(_djinterp_pdf_src "${DJINTERP_SRC_ROOT}/djinterp/c/util/pdf")
set(_djinterp_doc_src "${DJINTERP_SRC_ROOT}/djinterp/c/util/document")
set(_djinterp_parse_src "${DJINTERP_SRC_ROOT}/djinterp/modules/parse/c")

djinterp_add_library(djinterp_c_pdf
    SOURCES
        "${_djinterp_pdf_src}/pdf_backend.c"
        "${_djinterp_pdf_src}/pdf_builtin_backend.c"
        "${_djinterp_pdf_src}/pdf_builtin_writer.c"
        "${_djinterp_pdf_src}/pdf_canvas.c"
        "${_djinterp_pdf_src}/pdf_canvas_options.c"
        "${_djinterp_pdf_src}/pdf_document.c"
        "${_djinterp_pdf_src}/pdf_metrics.c"
        "${_djinterp_pdf_src}/pdf_primitives.c"
    LINKS
        djinterp_c_runtime
        djinterp_c_filesys)

djinterp_add_library(djinterp_c_document
    SOURCES
        "${_djinterp_doc_src}/document.c"
        "${_djinterp_doc_src}/document_attributes.c"
        "${_djinterp_doc_src}/document_bundle.c"
        "${_djinterp_doc_src}/document_dialect.c"
        "${_djinterp_doc_src}/document_format.c"
        "${_djinterp_doc_src}/document_printer.c"
        "${_djinterp_doc_src}/document_printer_options.c"
        "${_djinterp_doc_src}/document_renderer.c"
        "${_djinterp_doc_src}/document_table.c"
        "${_djinterp_doc_src}/document_template.c"
        "${_djinterp_doc_src}/document_writer.c"
        "${_djinterp_doc_src}/markdown_document_renderer.c"
        "${_djinterp_doc_src}/markup_document_renderer.c"
        "${_djinterp_doc_src}/report_dialect.c"
        "${_djinterp_doc_src}/report_surfaces.c"
        "${_djinterp_doc_src}/table_model_dialect.c"
        "${_djinterp_doc_src}/table_model_render.c"
        "${_djinterp_doc_src}/table_model_render_options.c"
        "${_djinterp_doc_src}/title_page.c"
        "${_djinterp_doc_src}/layout/layout.c"
        "${_djinterp_doc_src}/layout/layout_build.c"
        "${_djinterp_doc_src}/layout/layout_interpret.c"
        "${_djinterp_doc_src}/layout/layout_parse.c"
        "${_djinterp_pdf_src}/pdf_canvas_document_renderer.c"
        "${_djinterp_pdf_src}/pdf_template.c"
        "${_djinterp_pdf_src}/pdf_options.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/text/text_placeholder.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/output/output_packaging.c"
        #   parse's scanner, which reads the layout language (ruled
        # 2026.12.11): its units are this library's own only until parse
        # builds a library of its own; then they leave this list for a link
        # to it (ruled 2026.12.13). The day parse's library lists them, the
        # configure stops, naming both libraries (djinterp_add_library,
        # library.cmake), so that day cannot pass unseen.
        "${_djinterp_parse_src}/expr/scan.c"
        "${_djinterp_parse_src}/expr/signature.c"
        "${_djinterp_parse_src}/storage.c"
        "${_djinterp_parse_src}/diagnostic.c"
    LINKS
        djinterp_c_pdf)
