/*******************************************************************************
* djinterp [utility]                                       table_model_dialect.h
*
* A table model rendered as a whole document in a format, with that format's
* span and header defaults.
*   This is the C++ render_table_model_to_string (cpp/util/document/
* templates/table_model_dialect.hpp) in C. It stands apart from
* table_model_render.h, as the C++'s does, because it needs the dialects and
* every renderer behind them, and a caller holding a renderer of its own
* needs none of that. A format the dialects do not serve, PDF, TeX or wiki,
* renders to nothing; a PDF caller drives the canvas's document renderer
* through d_doc_render_table_model itself.
*
* HOW TO USE
* ----------
*   Fill a struct dj_doc_table_model and call d_doc_table_model_to_string
* with the format, the frame's hints and a string to append to.
*
* OPTIONS
* -------
*   The format, and the frame's hints, such as `title` for HTML.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/document/table_model_dialect.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHOLE DOCUMENTS
    ---------------
    1.  d_doc_table_model_to_string
*/

#ifndef DJINTERP_C_UTIL_DOCUMENT_TABLE_MODEL_DIALECT_H
#define DJINTERP_C_UTIL_DOCUMENT_TABLE_MODEL_DIALECT_H 1

// djinterp
#include "../../djinterp.h"         // framework root
#include "../../dstring.h"          // dj_string
#include "./document_attributes.h"  // dj_doc_attributes
#include "./table_model_render.h"   // dj_doc_table_model
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  WHOLE DOCUMENTS
//==============================================================================

// 1.1    d_doc_table_model_to_string
//------------------------------------------------------------------------------
/**
 * @brief Renders a model as a whole document in a format, with
 *        d_doc_table_render_defaults' options for it, and appends the text
 *        to a string; a format not served appends nothing.
 *
 * @param[in]     _model   the model.
 * @param[in]     _format  the format.
 * @param[in]     _frame   the frame's hints, or NULL for none.
 * @param[in,out] _out     the string.
 *
 * @return 1, also for a format not served; 0 when `_model` or `_out` is
 *         NULL, memory could not be had, or a call failed.
 */
int32_t
d_doc_table_model_to_string(
    const struct dj_doc_table_model* _model,
    int32_t                          _format,
    const struct dj_doc_attributes*  _frame,
    struct dj_string*                _out
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_DOCUMENT_TABLE_MODEL_DIALECT_H
