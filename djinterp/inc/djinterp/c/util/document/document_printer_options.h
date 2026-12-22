/*******************************************************************************
* djinterp [utility]                                  document_printer_options.h
*
* The document printer's options.
*   How document_printer.h lays a tree out: a level's indent, the line end,
* and whether to indent and break lines at all: struct
* dj_doc_print_options, with D_DOC_PRINT_DEFAULT_INDENT and the call that
* makes the defaults. document_printer.h includes this header.
*
* HOW TO USE
* ----------
*     struct dj_doc_print_options opts;
*
*     d_doc_print_options_init(&opts);
*     opts.pretty = 0;
*     d_doc_print_to_string(&writer, 0, &opts, NULL, &out);
*
*   d_doc_print_to_string is document_printer.h's.
*
* OPTIONS
* -------
*   struct dj_doc_print_options: a level's indent and the line end, borrowed,
* and whether to indent and end lines at all; two spaces, "\n" and pretty by
* default.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/document/document_printer_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE OPTIONS
    -----------
    1.  D_DOC_PRINT_DEFAULT_INDENT
    2.  dj_doc_print_options
    3.  d_doc_print_options_init
*/

#ifndef DJINTERP_C_UTIL_DOCUMENT_PRINTER_OPTIONS_H
#define DJINTERP_C_UTIL_DOCUMENT_PRINTER_OPTIONS_H 1

// djinterp
#include "../../djinterp.h"  // framework root
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE OPTIONS
//==============================================================================

// 1.1    D_DOC_PRINT_DEFAULT_INDENT
//------------------------------------------------------------------------------
// D_DOC_PRINT_DEFAULT_INDENT
//   constant: a level's indent by default, D_XML_DEFAULT_INDENT's default.
#define D_DOC_PRINT_DEFAULT_INDENT "  "

// 1.2    dj_doc_print_options
//------------------------------------------------------------------------------
// dj_doc_print_options
//   struct: DPrintOptions: a level's indent and the line end, borrowed, NULL
// being empty; and whether to indent and end lines at all.
struct dj_doc_print_options
{
    const char* indent;
    const char* newline;
    int32_t     pretty;
};

// 1.3    d_doc_print_options_init
//------------------------------------------------------------------------------
/**
 * @brief The defaults: two spaces, "\n", pretty; it cannot fail.
 *
 * @param[out] _options  the options.
 */
void
d_doc_print_options_init(
    struct dj_doc_print_options* _options
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_DOCUMENT_PRINTER_OPTIONS_H
