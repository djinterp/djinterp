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
* dj_test_report_palette: the page design's choices.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/modules/test/c/output/test_report_document.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.13
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE OPTIONS
    -----------
    1.  dj_test_report_palette
    2.  dj_test_report_document_options
    3.  d_test_report_document_options_init
2.  THE COMPOSITION
    ---------------
*/

#ifndef DJINTERP_C_TEST_OUTPUT_TEST_REPORT_DOCUMENT_H
#define DJINTERP_C_TEST_OUTPUT_TEST_REPORT_DOCUMENT_H 1

// djinterp
#include "../../../../c/djinterp.h"                          // framework root
#include "../../../../c/util/document/document_renderer.h"  // dj_doc_renderer
#include "./test_report.h"                                  // dj_test_report


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE OPTIONS
//==============================================================================

// 1.1    dj_test_report_palette
//------------------------------------------------------------------------------
// dj_test_report_palette
//   struct: the document's colours, as "#RRGGBB" tokens the caller keeps. An
// empty or NULL ground means none: a band with no fill renders as an
// ordinary heading.
struct dj_test_report_palette
{
    const char* suite_band;  // the ground behind a module's heading
    const char* suite_text;  // the type's colour on it
    const char* card_band;   // the lighter ground behind a unit's heading
    const char* card_text;   // the type's colour on it
    const char* zebra;       // the alternate rows' stripe, for a renderer
                             // that can stripe; not read here, but carried
                             // so one palette describes the whole document
};

// 1.2    dj_test_report_document_options
//------------------------------------------------------------------------------
// dj_test_report_document_options
//   struct: which blocks the document carries, and its palette. Each block is
// on by default; a caller building its own frame turns off what it gives.
struct dj_test_report_document_options
{
    struct dj_test_report_palette palette;                // the colours
    bool                          title_block;            // title, subtitle
                                                          // and author
    bool                          run_summary;            // the run's figures
    bool                          suite_bands;            // a module's heading
                                                          // on a ground
    bool                          card_bands;             // a unit's heading
                                                          // on a ground
    bool                          module_summaries;       // each module's
                                                          // figures
    bool                          page_break_per_module;  // each module on a
                                                          // fresh page
};

// 1.3    d_test_report_document_options_init
//------------------------------------------------------------------------------
/**
 * @brief Makes options with every block on, the slate palette, and no page
 *        break before each module.
 *
 * @param[out] _options  the options; `NULL` is ignored.
 */
void
d_test_report_document_options_init(
    struct dj_test_report_document_options* _options
);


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
