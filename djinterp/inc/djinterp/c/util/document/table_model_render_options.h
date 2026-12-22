/*******************************************************************************
* djinterp [utility]                                table_model_render_options.h
*
* The table model's rendering options.
*   How table_model_render.h renders a struct dj_doc_table_model: the span
* policy, the header-level policy and what joins levels, whether row headers
* are written, and each column's alignment: struct
* dj_doc_table_render_options, with the calls that make it for every dialect
* or for one format. table_model_render.h includes this header.
*
* HOW TO USE
* ----------
*     struct dj_doc_table_render_options opts;
*
*     opts = d_doc_table_render_defaults(D_DOC_FORMAT_HTML);
*     opts.emit_row_headers = 0;
*     d_doc_render_table_model(&model, &renderer, &opts);
*
*   d_doc_render_table_model is table_model_render.h's, and so are the
* policies' values, D_DOC_SPAN_HINT and the rest; D_DOC_FORMAT_HTML is
* document_format.h's.
*
* OPTIONS
* -------
*   struct dj_doc_table_render_options: the span policy, the header-level
* policy and its separator, whether row headers are written, and each
* column's alignment; filled spans, joined levels split by " / ", row
* headers written and no alignments by default.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/document/table_model_render_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE OPTIONS
    -----------
    1.  dj_doc_table_render_options
    2.  d_doc_table_render_options_init
    3.  d_doc_table_render_defaults
*/

#ifndef DJINTERP_C_UTIL_DOCUMENT_TABLE_MODEL_RENDER_OPTIONS_H
#define DJINTERP_C_UTIL_DOCUMENT_TABLE_MODEL_RENDER_OPTIONS_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"  // framework root
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE OPTIONS
//==============================================================================

// 1.1    dj_doc_table_render_options
//------------------------------------------------------------------------------
// dj_doc_table_render_options
//   struct: DTableRenderOptions: the span policy; the header-level policy and
// what joins levels; whether the model's row headers are written; and each
// data column's alignment, as enum dj_text_align values, NULL or short for
// columns left unaligned. The alignments are borrowed.
struct dj_doc_table_render_options
{
    int32_t        spans;
    int32_t        header_levels;
    const char*    level_separator;
    int32_t        emit_row_headers;
    const int32_t* column_aligns;
    size_t         column_align_count;
};

// 1.2    d_doc_table_render_options_init
//------------------------------------------------------------------------------
/**
 * @brief Gives the options every dialect can take: filled spans, joined
 *        levels split by " / ", row headers written, no alignments; it
 *        cannot fail.
 *
 * @return the options.
 */
struct dj_doc_table_render_options
d_doc_table_render_options_init(void);

// 1.3    d_doc_table_render_defaults
//------------------------------------------------------------------------------
/**
 * @brief Gives the options that suit a format: hinted spans for XML and
 *        HTML, filled for the rest, the other options as
 *        d_doc_table_render_options_init's; it cannot fail.
 *
 * @param[in] _format  the format, as an enum dj_doc_format is stored.
 *
 * @return the options.
 */
struct dj_doc_table_render_options
d_doc_table_render_defaults(
    int32_t _format
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_DOCUMENT_TABLE_MODEL_RENDER_OPTIONS_H
