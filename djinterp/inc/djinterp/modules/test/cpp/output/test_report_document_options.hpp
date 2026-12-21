/*******************************************************************************
* djinterp [test.output]                        test_report_document_options.hpp
*
* The report's page design, as a document template: its options.
*   Which blocks test_report_document.hpp's composition carries, and its
* colours: DReportDocumentOptions, with its DReportPalette.
* test_report_document.hpp includes this header. Its floor is C++11, as the
* composition's.
*
* HOW TO USE
* ----------
*     DReportDocumentOptions options;
*
*     options.page_break_per_module = true;
*     render_report_document(report, renderer, options);
*
*   render_report_document is test_report_document.hpp's.
*
* OPTIONS
* -------
*   DReportDocumentOptions, with its DReportPalette: the page design's choices,
* every block on by default and the slate palette.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/output/test_report_document_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE OPTIONS
    -----------
    1.  DReportPalette
    2.  DReportDocumentOptions
*/

#ifndef DJINTERP_TEST_OUTPUT_TEST_REPORT_DOCUMENT_OPTIONS_HPP
#define DJINTERP_TEST_OUTPUT_TEST_REPORT_DOCUMENT_OPTIONS_HPP 1

// the floor, for now: below C++11 this file is empty rather than an error
// (README rule 5), as test_report_document.hpp is.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <string>  // std::string
// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  THE OPTIONS
//==============================================================================

// 1.1    DReportPalette
//------------------------------------------------------------------------------
// DReportPalette
//   struct: the document's colours, as "#RRGGBB" tokens. They are data, so a
// caller restyles without touching the composition, and a dialect that cannot
// colour never reads them. Empty means no ground: a band with an empty fill
// renders as an ordinary heading.
struct DReportPalette
{
    /**
     * @brief Makes the slate palette the PDF painter used, so the composed
     *        document stays plainly the same one.
     *
     * @warning Allocates.
     */
    DReportPalette()
        : suite_band("#2F3A4A"),
          suite_text("#FFFFFF"),
          card_band ("#EEF1F5"),
          card_text ("#1B2430"),
          zebra     ("#F4F5F8")
    {}

    std::string suite_band;  // the ground behind a module's heading
    std::string suite_text;  // the type's colour on it
    std::string card_band;   // the lighter ground behind a unit's heading
    std::string card_text;   // the type's colour on it
    std::string zebra;       // the alternate rows' stripe, for a renderer
                             // that can stripe (the canvas's set_zebra; HTML
                             // by a stylesheet); not read here, but carried so
                             // one palette describes the whole document
};

// 1.2    DReportDocumentOptions
//------------------------------------------------------------------------------
// DReportDocumentOptions
//   struct: which blocks the document carries. Each is on by default; a caller
// building its own frame (a layout term giving the cover and the table of
// contents, say) turns off what it gives already.
struct DReportDocumentOptions
{
    /**
     * @brief Makes options with every block on, the default palette, and no
     *        page break before each module.
     *
     * @warning Allocates.
     */
    DReportDocumentOptions()
        : palette             (),
          title_block         (true),
          run_summary         (true),
          suite_bands         (true),
          card_bands          (true),
          module_summaries    (true),
          page_break_per_module(false)
    {}

    DReportPalette palette;                // the colours
    bool           title_block;            // the title, subtitle and author
    bool           run_summary;            // the whole run's figures
    bool           suite_bands;            // a module's heading on a ground
    bool           card_bands;             // a unit's heading on a ground
    bool           module_summaries;       // each module's figures
    bool           page_break_per_module;  // each module on a fresh page,
                                           // for a dialect with pages
};

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TEST_OUTPUT_TEST_REPORT_DOCUMENT_OPTIONS_HPP
