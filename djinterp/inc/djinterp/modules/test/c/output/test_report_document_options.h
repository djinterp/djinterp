/*******************************************************************************
* djinterp [test.output]                          test_report_document_options.h
*
* The report's page design for C: its options.
*   Which blocks the document that test_report_document.h composes carries, and
* its colours: struct dj_test_report_document_options, with its struct
* dj_test_report_palette, and the call that makes the defaults.
* test_report_document.h includes this header.
*
* HOW TO USE
* ----------
*     struct dj_test_report_document_options opts;
*
*     d_test_report_document_options_init(&opts);
*     opts.page_break_per_module = true;
*     d_test_report_render_document(&report, &renderer, &opts);
*
*   d_test_report_render_document is test_report_document.h's.
*
* OPTIONS
* -------
*   struct dj_test_report_document_options, with its struct
* dj_test_report_palette: the page design's choices, every block on by default
* and the slate palette the C++ uses.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/output/test_report_document_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE OPTIONS
    -----------
    1.  dj_test_report_palette
    2.  dj_test_report_document_options
    3.  d_test_report_document_options_init
*/

#ifndef DJINTERP_C_TEST_OUTPUT_TEST_REPORT_DOCUMENT_OPTIONS_H
#define DJINTERP_C_TEST_OUTPUT_TEST_REPORT_DOCUMENT_OPTIONS_H 1

// djinterp
#include "../../../../c/djinterp.h"  // framework root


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

D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_OUTPUT_TEST_REPORT_DOCUMENT_OPTIONS_H
