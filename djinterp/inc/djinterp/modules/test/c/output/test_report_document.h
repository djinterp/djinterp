/*******************************************************************************
* djinterp [test.output]                                  test_report_document.h
*
* The report's page design, as a document template, for C.
*   The C face of test_report_document.hpp: the report composed as calls on a
* struct dj_doc_renderer, not painted. A title block, the run's figures, a
* banded heading for each module with its figures, and a card for each unit
* carrying its table of assertions. A band is a heading with `background`
* and `color` hints; each dialect honours what it can and drops the rest, so
* the same calls make the PDF's filled strips, HTML's styled headings and
* plain text's underlined ones. A parity block of the C++ suite holds it to
* the C++, byte for byte through each renderer.
*
*   The palette is data, so a caller restyles without touching the
* composition. The default is the slate palette the C++ uses.
*
*   It decides no page geometry, margins or fonts: those are the
* renderer's. It has no PDF dependency, so a text-only caller uses it freely;
* test_report_pdf.h pairs it with the canvas.
*
* HOW TO USE
* ----------
*     struct dj_test_report_document_options opts;
*     d_test_report_document_options_init(&opts);
*     d_doc_render_begin_document(&renderer, NULL);
*     d_test_report_render_document(&report, &renderer, &opts);
*     d_doc_render_end_document(&renderer);
*
* OPTIONS
* -------
*   struct dj_test_report_document_options, with its struct
* dj_test_report_palette, test_report_document_options.h's: the page design's
* choices.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/output/test_report_document.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE OPTIONS (test_report_document_options.h)
    -----------
2.  THE COMPOSITION
    ---------------
*/

#ifndef DJINTERP_C_TEST_OUTPUT_TEST_REPORT_DOCUMENT_H
#define DJINTERP_C_TEST_OUTPUT_TEST_REPORT_DOCUMENT_H 1

// djinterp
#include "../../../../c/djinterp.h"                          // framework root
#include "../../../../c/util/document/document_renderer.h"  // dj_doc_renderer
#include "./test_report.h"                                  // dj_test_report
#include "./test_report_document_options.h"                 // the options


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE OPTIONS
//==============================================================================

// dj_test_report_palette, dj_test_report_document_options and
// d_test_report_document_options_init are test_report_document_options.h's,
// included above.


//==============================================================================
// 2.  THE COMPOSITION
//==============================================================================

/**
 * @brief Composes the whole report into `_renderer`: its title block and run
 *        summary, then a banded section for each module holding a card for
 *        each unit, each card carrying its table of assertions.
 *
 * @warning Allocates.
 *
 * @param[in] _report    the report.
 * @param[in] _renderer  the renderer, inside its document's frame.
 * @param[in] _options   which blocks, and the palette; `NULL` for the
 *                       defaults.
 * @return `false` when a pointer but `_options` is `NULL`, memory could not
 *         be had, or a call failed; the composition stops there.
 *
 * The document's frame (begin_document, end_document) is the caller's, so
 * several reports may be composed into one document.
 */
bool
d_test_report_render_document(
    const struct dj_test_report*                  _report,
    const struct dj_doc_renderer*                 _renderer,
    const struct dj_test_report_document_options* _options
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_OUTPUT_TEST_REPORT_DOCUMENT_H
