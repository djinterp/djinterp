/*******************************************************************************
* djinterp [test.output]                          test_report_document_options.c
*
* The report's page design for C: the options' defaults, every block on
* and the slate palette.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/output/test_report_document_options.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/test/c/output/test_report_document_options.h"  // corresponding header
// std
#include <stddef.h>  // NULL
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"  // framework root


//==============================================================================
// 1.  THE OPTIONS
//==============================================================================

/*
d_test_report_document_options_init
  Makes options with every block on and the slate palette.
*/
void
d_test_report_document_options_init(
    struct dj_test_report_document_options* _options
)
{
    // parameter validation
    if (_options == NULL)
    {
        return;
    }

    _options->palette.suite_band     = "#2F3A4A";
    _options->palette.suite_text     = "#FFFFFF";
    _options->palette.card_band      = "#EEF1F5";
    _options->palette.card_text      = "#1B2430";
    _options->palette.zebra          = "#F4F5F8";
    _options->title_block            = true;
    _options->run_summary            = true;
    _options->suite_bands            = true;
    _options->card_bands             = true;
    _options->module_summaries       = true;
    _options->page_break_per_module  = false;

    return;
}
