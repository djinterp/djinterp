/*******************************************************************************
* djinterp [test.output]                                     test_report_pdf.hpp
*
* A finished report, as a PDF.
*   The PDF entry points for a finished report: what replaced
* test_render_pdf_table.hpp's `render_report_pdf_bytes_table`, and the reason
* that file could be deleted.
*
*   Why a header of its own. test_report_document.hpp describes the document
* and carries no PDF dependency on purpose, so a text-only build includes it
* freely. This header pairs that description with the canvas renderer, and is
* the one place in DTest's output layer that reaches pdf.hpp: the same opt-in
* split the document layer keeps between document_renderer.hpp and
* pdf_document_renderer.hpp.
*
*   What replaced what. The old entry point painted every cell on DPdfDocument
* itself (filled rectangles for backgrounds, stroked ones for rules, glyphs
* placed by their metrics: 882 lines), as the foundation's table helper could
* not fill a cell of its own. It can now (DPdfCanvas's DCellFormat), and the
* page's design is a template (test_report_document.hpp), so this is all that
* is left: register the verdicts' palette, set the stripe, compose, and ask for
* the bytes.
*
*   The same document, not the same millimetres. The painter fixed the design
* reference's margins and card metrics; the template leaves geometry to the
* renderer. The output is plainly the same report (banded suites, ruled and
* shaded tables of assertions, coloured verdicts, headers repeated across page
* breaks), but it does not match the old painter's to the byte, and the status
* chips fill their cell rather than sitting inset in it.
*
*   Its floor is the renderer's, C++11, but the font.hpp it reaches needs
* C++17, so the header is empty below that.
*
* HOW TO USE
* ----------
*   Render a finished report to PDF through a DPdfCanvasDocumentRenderer, after
* apply_report_pdf_palette has set its colours.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/output/test_report_pdf.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.24
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE PALETTE
    -----------
2.  THE ENTRY POINTS
    ----------------
*/

#ifndef DJINTERP_TEST_OUTPUT_TEST_REPORT_PDF_HPP
#define DJINTERP_TEST_OUTPUT_TEST_REPORT_PDF_HPP 1

// the floor, for now: below C++17 this file is empty rather than an error
// (README rule 5). Its module's floor is C++11, but the font.hpp it reaches
// needs C++17. Every level compiles first; a port down waits until something
// needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <string>  // std::string
// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../../../../cpp/util/pdf/pdf_canvas_document_renderer.hpp"  // renderer
#include "../../../../cpp/util/document/templates/document_attributes.hpp"  // DDocAttributes
#include "../../../../cpp/util/pdf/pdf_canvas.hpp"  // DCanvasStyle
#include "../../../../cpp/util/pdf/pdf_primitives.hpp"  // DPdfColor,
                                                        // DPdfTextAlign
#include "./test_report_document.hpp"    // render_report_document
#include "./test_report.hpp"             // DTestReport


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  THE PALETTE
//==============================================================================

/**
 * @brief Registers the verdicts' styles the content's emitters name
 *        (`verdict.pass` and the rest, a `style` hint on each RESULT cell) and
 *        the rows' stripe.
 *
 * @warning Allocates.
 *
 * @param[in,out] _renderer  the renderer.
 *
 * It stands apart, so a caller may restyle by calling register_style itself
 * after it, rather than forking the entry point.
 */
inline
void
apply_report_pdf_palette(
    DPdfCanvasDocumentRenderer& _renderer
)
{
    DCanvasStyle pass{};
    DCanvasStyle fail{};
    DCanvasStyle skip{};
    DCanvasStyle pend{};
    DCanvasStyle error{};

    pass.color  = DPdfColor(0.00,
                            0.50,
                            0.15);
    fail.color  = DPdfColor(0.80,
                            0.05,
                            0.05);
    skip.color  = DPdfColor(0.45,
                            0.45,
                            0.45);
    pend.color  = DPdfColor(0.35,
                            0.35,
                            0.55);
    error.color = DPdfColor(0.60,
                            0.30,
                            0.00);

    // a verdict reads as a chip: centred in its cell
    pass.align  = DPdfTextAlign::center;
    fail.align  = DPdfTextAlign::center;
    skip.align  = DPdfTextAlign::center;
    pend.align  = DPdfTextAlign::center;
    error.align = DPdfTextAlign::center;

    _renderer.register_style(std::string("verdict.pass"),
                             pass);
    _renderer.register_style(std::string("verdict.fail"),
                             fail);
    _renderer.register_style(std::string("verdict.skip"),
                             skip);
    _renderer.register_style(std::string("verdict.pend"),
                             pend);
    _renderer.register_style(std::string("verdict.error"),
                             error);

    _renderer.set_zebra(DPdfColor::from_rgb255(244,
                                               245,
                                               248));

    return;
}


//==============================================================================
// 2.  THE ENTRY POINTS
//==============================================================================

/**
 * @brief Gives `_report` as a PDF: banded suites, a card for each test, and a
 *        ruled, shaded table of assertions for each card, across pages.
 *
 * @warning Allocates.
 *
 * @param[in] _report  the report.
 * @param[in] _opts    the document's options.
 * @return the PDF's bytes.
 *
 * Its signature is that of the header it replaced, so the runner's calls are
 * unchanged.
 */
D_NODISCARD inline
std::string
render_report_pdf_bytes_table(
    const DTestReport&            _report,
    const DReportDocumentOptions& _opts = DReportDocumentOptions()
)
{
    DPdfCanvasDocumentRenderer renderer{};

    apply_report_pdf_palette(renderer);

    renderer.begin_document(DDocAttributes());

    render_report_document(_report,
                           renderer,
                           _opts);

    renderer.end_document();

    return renderer.to_bytes();
}

/**
 * @brief Gives `_report` as a PDF with a page for each suite: what the old
 *        test_render_pdf.hpp entry point made, now an option rather than a
 *        second renderer and a second walk.
 *
 * @warning Allocates.
 *
 * @param[in] _report  the report.
 * @return the PDF's bytes.
 */
D_NODISCARD inline
std::string
render_report_pdf_bytes(
    const DTestReport& _report
)
{
    DReportDocumentOptions opts{};

    opts.page_break_per_module = true;

    return render_report_pdf_bytes_table(_report,
                                         opts);
}

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_TEST_OUTPUT_TEST_REPORT_PDF_HPP
