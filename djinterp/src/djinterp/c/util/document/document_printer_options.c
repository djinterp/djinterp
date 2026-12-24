/*******************************************************************************
* djinterp [utility]                                  document_printer_options.c
*
* The document printer's options: DPrintOptions' defaults, in C.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/document/document_printer_options.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/document/document_printer_options.h"  // corresponding header
// std
#include <stddef.h>  // NULL


//==============================================================================
// 1.  OPTIONS
//==============================================================================

/*
d_doc_print_options_init
  DPrintOptions' defaults.
*/
void
d_doc_print_options_init(
    struct dj_doc_print_options* _options
)
{
    if (_options == NULL)
    {
        return;
    }

    _options->indent  = D_DOC_PRINT_DEFAULT_INDENT;
    _options->newline = "\n";
    _options->pretty  = 1;

    return;
}
