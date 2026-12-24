/*******************************************************************************
* djinterp [test.output]                                       test_report_pdf.h
*
* A finished report, as a PDF, for C.
*   The C face of test_report_pdf.hpp: the page design (test_report_document.h)
* paired with the canvas's document renderer. Register the verdicts' styles
* and the rows' stripe, compose, and take the bytes: banded suites, a card for
* each test, a ruled and shaded table of assertions, coloured verdicts, and
* headers repeated across page breaks. A parity block of the C++ suite holds
* it to the C++, byte for byte with the creation date masked.
*
*   It is the one place in DTest's C output that reaches the PDF engine, as
* the C++ header is for its face.
*
* HOW TO USE
* ----------
*     struct dj_string pdf = { 0u, NULL, 0u };
*     d_test_report_render_pdf_table(&report, NULL, &pdf);
*
*   Or compose into a canvas renderer of the caller's, after
* d_test_report_apply_pdf_palette.
*
* OPTIONS
* -------
*   struct dj_test_report_document_options, as test_report_document.h gives.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The PDF writer's own knobs (cfg_pdf.h)
* choose its compression, as they do for the C++.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/output/test_report_pdf.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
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

#ifndef DJINTERP_C_TEST_OUTPUT_TEST_REPORT_PDF_H
#define DJINTERP_C_TEST_OUTPUT_TEST_REPORT_PDF_H 1

// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "../../../../c/dstring.h"   // dj_string
#include "../../../../c/util/pdf/pdf_canvas_document_renderer.h"  // the canvas's renderer
#include "./test_report.h"           // dj_test_report
#include "./test_report_document_options.h"  // dj_test_report_document_options


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE PALETTE
//==============================================================================

/**
 * @brief Registers the verdicts' styles the content's emitters name
 *        (`verdict.pass` and the rest, on each RESULT cell) and the rows'
 *        stripe.
 *
 * @warning Allocates.
 *
 * @param[in,out] _pdf  the renderer.
 * @return `false` when `_pdf` is `NULL` or memory could not be had.
 *
 * It stands apart, so a caller restyles by registering its own styles after
 * it.
 */
bool
d_test_report_apply_pdf_palette(
    struct dj_pdf_canvas_document_renderer* _pdf
);


//==============================================================================
// 2.  THE ENTRY POINTS
//==============================================================================

/**
 * @brief Appends `_report` as a PDF: banded suites, a card for each test,
 *        and a ruled, shaded table of assertions for each card, across
 *        pages, on Letter pages as the C++'s default renderer has them.
 *
 * @warning Allocates.
 *
 * @param[in]     _report   the report.
 * @param[in]     _options  the document's options; `NULL` for the defaults.
 * @param[in,out] _out      the bytes, appended.
 * @return `false` when `_report` or `_out` is `NULL`, memory could not be
 *         had, or the writer failed; `_out` may then hold part of a file.
 */
bool
d_test_report_render_pdf_table(
    const struct dj_test_report*                  _report,
    const struct dj_test_report_document_options* _options,
    struct dj_string*                             _out
);

/**
 * @brief Appends `_report` as a PDF with a page for each suite: the default
 *        options with a page break before each module.
 *
 * @warning Allocates.
 *
 * @param[in]     _report  the report.
 * @param[in,out] _out     the bytes, appended.
 * @return as d_test_report_render_pdf_table.
 */
bool
d_test_report_render_pdf(
    const struct dj_test_report* _report,
    struct dj_string*            _out
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_OUTPUT_TEST_REPORT_PDF_H
