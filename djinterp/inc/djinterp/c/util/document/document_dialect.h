/*******************************************************************************
* djinterp [utility]                                          document_dialect.h
*
* The renderer a document format names, and a template rendered whole in any
* of them.
*   This is the C++ DDocumentDialect and make_document_dialect, with
* render_to_string (cpp/util/document/templates/document_dialect.hpp), in C.
* A dialect holds the renderer for its format: the plain renderer for text,
* the Markdown renderer for Markdown, and the markup renderer with XML's or
* HTML's escape and profile for XML and HTML. PDF is served elsewhere, by the
* canvas's document renderer, which this header does not pull in; TeX and
* wiki have no renderer yet. A dialect for any of those three is not valid:
* it holds no renderer, gives no text, frees and clears as nothing, and says
* its format is text, as the C++'s default dialect does. A
* value outside the catalogue is served as text, as the C++'s switch falls
* through to text.
*   The renderer lives inside the dialect, and its table points into it, so
* a dialect is not moved once it is set up.
*   d_doc_render_to_string renders a template as a whole document: the frame
* opened around it, which gives HTML its shell and XML its declaration and
* root, then closed. A caller putting several templates into one document
* drives a dialect itself, opening and closing the frame once around them.
*
* HOW TO USE
* ----------
*   Keep a struct dj_doc_dialect and set it up with d_doc_dialect_init for a
* format; when d_doc_dialect_valid says so, stream templates through
* d_doc_dialect_renderer, take the text with d_doc_dialect_text, and start
* again with d_doc_dialect_clear; d_doc_dialect_free ends it. For one template
* as a whole document, d_doc_render_to_string with its dj_doc_render_fn, such
* as d_doc_table_render_template.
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
* path:      /inc/djinterp/c/util/document/document_dialect.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  dj_doc_dialect
2.  THE DIALECT
    -----------
    1.  d_doc_dialect_init
    2.  d_doc_dialect_free
    3.  d_doc_dialect_valid
    4.  d_doc_dialect_format
    5.  d_doc_dialect_renderer
    6.  d_doc_dialect_text
    7.  d_doc_dialect_failed
    8.  d_doc_dialect_clear
3.  WHOLE DOCUMENTS
    ---------------
    1.  d_doc_render_to_string
*/

#ifndef DJINTERP_C_UTIL_DOCUMENT_DIALECT_H
#define DJINTERP_C_UTIL_DOCUMENT_DIALECT_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"                // framework root
#include "../../dstring.h"                 // dj_string
#include "./document_attributes.h"         // dj_doc_attributes
#include "./document_format.h"             // dj_doc_format
#include "./document_renderer.h"           // dj_doc_renderer,
                                           // dj_doc_plain_renderer
#include "./markdown_document_renderer.h"  // dj_doc_markdown_renderer
#include "./markup_document_renderer.h"    // dj_doc_markup_renderer
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    dj_doc_dialect
//------------------------------------------------------------------------------
// dj_doc_dialect
//   struct: a format's renderer: the format, whether it is served, the table
// to call the renderer through, and the renderer itself, the one `format`
// names. Its members are its own.
struct dj_doc_dialect
{
    int32_t                format;
    int32_t                valid;
    struct dj_doc_renderer renderer;
    union
    {
        struct dj_doc_plain_renderer    plain;
        struct dj_doc_markdown_renderer markdown;
        struct dj_doc_markup_renderer   markup;
    } as;
};


//==============================================================================
// 2.  THE DIALECT
//==============================================================================

// 2.1    d_doc_dialect_init
//------------------------------------------------------------------------------
/**
 * @brief Sets up the dialect a format names, empty.
 *
 * @param[out] _dialect  the dialect; it is not moved after this.
 * @param[in]  _format   the format; one outside the catalogue is text.
 *
 * @return 1 when the format is served; 0 when it is not (PDF, TeX, wiki),
 *         and the dialect is then not valid, or when `_dialect` is NULL.
 */
int32_t
d_doc_dialect_init(
    struct dj_doc_dialect* _dialect,
    int32_t                _format
);

// 2.2    d_doc_dialect_free
//------------------------------------------------------------------------------
/**
 * @brief Releases what a dialect holds; it cannot fail.
 *
 * @param[in,out] _dialect  the dialect, or NULL.
 */
void
d_doc_dialect_free(
    struct dj_doc_dialect* _dialect
);

// 2.3    d_doc_dialect_valid
//------------------------------------------------------------------------------
/**
 * @brief Tells whether a dialect holds a renderer; it cannot fail.
 *
 * @param[in] _dialect  the dialect.
 *
 * @return 1 or 0.
 */
int32_t
d_doc_dialect_valid(
    const struct dj_doc_dialect* _dialect
);

// 2.4    d_doc_dialect_format
//------------------------------------------------------------------------------
/**
 * @brief Gives the format a dialect realises; it cannot fail.
 *
 * @param[in] _dialect  the dialect.
 *
 * @return the format, as an enum dj_doc_format is stored; text for a
 *         dialect not valid.
 */
int32_t
d_doc_dialect_format(
    const struct dj_doc_dialect* _dialect
);

// 2.5    d_doc_dialect_renderer
//------------------------------------------------------------------------------
/**
 * @brief Gives the table to stream templates through; it cannot fail.
 *
 * @param[in] _dialect  the dialect.
 *
 * @return the table, or NULL for a dialect that is not valid.
 */
const struct dj_doc_renderer*
d_doc_dialect_renderer(
    const struct dj_doc_dialect* _dialect
);

// 2.6    d_doc_dialect_text
//------------------------------------------------------------------------------
/**
 * @brief Gives what the dialect has rendered so far; it cannot fail.
 *
 * @param[in]  _dialect  the dialect.
 * @param[out] _length   its length in bytes, or NULL.
 *
 * @return its bytes, owned by the dialect, NUL-terminated; "" when empty or
 *         not valid.
 */
const char*
d_doc_dialect_text(
    const struct dj_doc_dialect* _dialect,
    size_t*                      _length
);

// 2.7    d_doc_dialect_failed
//------------------------------------------------------------------------------
/**
 * @brief Tells whether any call of the renderer since the last clear
 *        failed; it cannot fail.
 *
 * @param[in] _dialect  the dialect.
 *
 * @return 1 or 0; 0 for a dialect that is not valid.
 */
int32_t
d_doc_dialect_failed(
    const struct dj_doc_dialect* _dialect
);

// 2.8    d_doc_dialect_clear
//------------------------------------------------------------------------------
/**
 * @brief Drops what has been rendered, to render again; nothing for a
 *        dialect that is not valid; it cannot fail.
 *
 * @param[in,out] _dialect  the dialect.
 */
void
d_doc_dialect_clear(
    struct dj_doc_dialect* _dialect
);


//==============================================================================
// 3.  WHOLE DOCUMENTS
//==============================================================================

// 3.1    d_doc_render_to_string
//------------------------------------------------------------------------------
/**
 * @brief Renders a template as a whole document in a format: the frame
 *        opened with its hints, the template, the frame closed; and appends
 *        the text to a string. A format not served appends nothing.
 *
 * @param[in]     _format    the format.
 * @param[in]     _render    what streams the template.
 * @param[in]     _template  the template.
 * @param[in]     _frame     the frame's hints, or NULL for none.
 * @param[in,out] _out       the string.
 *
 * @return 1, also for a format not served; 0 when `_render` or `_out` is
 *         NULL, memory could not be had, or a call failed.
 */
int32_t
d_doc_render_to_string(
    int32_t                         _format,
    dj_doc_render_fn                _render,
    const void*                     _template,
    const struct dj_doc_attributes* _frame,
    struct dj_string*               _out
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_DOCUMENT_DIALECT_H
