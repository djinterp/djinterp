/*******************************************************************************
* djinterp [utility]                                              pdf_template.h
*
* A document template laid out as PDF: a template's elements, tokens, styles,
* repeats and frame, with what only PDF has added: the page, its margins, a
* PDF form for each named style and the body, the document's metadata, and
* how its streams are compressed.
*   This is the C++ pdf_template (cpp/util/pdf/pdf_template.hpp) in C, and a
* suite holds the two to one file, byte for byte, for the same template and
* bindings. Everything a template is lives in document_template.h, which
* this embeds; the layout is the canvas's, through the canvas's document
* renderer (pdf_canvas_document_renderer.h), which measures with the fonts'
* metrics and breaks the pages.
*   STYLES AND METADATA are kept in key order, as the C++'s maps keep them,
* and given to the renderer in that order; setting a name again replaces it.
*   COMPRESSION goes to the canvas's document, as the C++'s does, through
* d_pdf_document_set_compression and _level: on a canvas the template makes,
* and on a caller's. A backend without those slots keeps its own setting, as
* a C++ backend that does not override them does.
*
* HOW TO USE
* ----------
*   Start a struct dj_pdf_template with d_pdf_template_init, add elements to
* d_pdf_template_elements with document_template.h's d_doc_elements_add
* functions, bind styles, margins and metadata, and render with
* d_pdf_template_render_pdf, d_pdf_template_save_pdf or
* d_pdf_template_render_into; end with d_pdf_template_free. pdf_options.h
* sets the PDF side from one description.
*
* OPTIONS
* -------
*   The page, the margins, each style's PDF form, the body's, the metadata,
* the compression and its level; the bindings of each render.
*
* CONFIGURATION
* -------------
*   D_CFG_PDF_COMPRESS and D_CFG_PDF_COMPRESS_LEVEL (cfg_pdf.h), through the
* writer, when the template leaves its compression to them.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/pdf/pdf_template.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE TEMPLATE
    ------------
    1.  dj_pdf_template_style
    2.  dj_pdf_template_meta
    3.  dj_pdf_template
2.  BUILDING
    --------
    1.  d_pdf_template_init
    2.  d_pdf_template_free
    3.  d_pdf_template_elements
    4.  d_pdf_template_base
    5.  d_pdf_template_set_page
    6.  d_pdf_template_set_margins
    7.  d_pdf_template_style
    8.  d_pdf_template_body_style
    9.  d_pdf_template_metadata
    10. d_pdf_template_set_compression
    11. d_pdf_template_set_compression_level
3.  RENDERING
    ---------
    1.  d_pdf_template_render_pdf
    2.  d_pdf_template_save_pdf
    3.  d_pdf_template_render_into
*/

#ifndef DJINTERP_C_UTIL_PDF_TEMPLATE_H
#define DJINTERP_C_UTIL_PDF_TEMPLATE_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"                 // framework root
#include "../../dstring.h"                  // dj_string
#include "../document/document_template.h"  // dj_doc_template
#include "./pdf_canvas.h"                   // dj_pdf_canvas,
                                            // dj_pdf_canvas_style
#include "./pdf_primitives.h"               // dj_pdf_size
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE TEMPLATE
//==============================================================================

// 1.1    dj_pdf_template_style
//------------------------------------------------------------------------------
// dj_pdf_template_style
//   struct: a style's name, owned, and its PDF form.
struct dj_pdf_template_style
{
    char*                      name;
    struct dj_pdf_canvas_style style;
};

// 1.2    dj_pdf_template_meta
//------------------------------------------------------------------------------
// dj_pdf_template_meta
//   struct: a metadata key and its value, both owned.
struct dj_pdf_template_meta
{
    char* key;
    char* value;
};

// 1.3    dj_pdf_template
//------------------------------------------------------------------------------
// dj_pdf_template
//   struct: pdf_template: the template it is; the page; the margins and
// whether they were set; the body's style and whether it was set; the styles
// and the metadata, each in key order with its count and room; and the
// compression, an enum dj_pdf_compression, and its level, 0 for the knob's.
struct dj_pdf_template
{
    struct dj_doc_template        base;
    struct dj_pdf_size            page;
    double                        margin_left;
    double                        margin_right;
    double                        margin_top;
    double                        margin_bottom;
    int32_t                       have_margins;
    int32_t                       have_body;
    struct dj_pdf_canvas_style    body;
    struct dj_pdf_template_style* styles;
    size_t                        style_count;
    size_t                        style_capacity;
    struct dj_pdf_template_meta*  meta;
    size_t                        meta_count;
    size_t                        meta_capacity;
    int32_t                       compression;
    int32_t                       compression_level;
};


//==============================================================================
// 2.  BUILDING
//==============================================================================

// 2.1    d_pdf_template_init
//------------------------------------------------------------------------------
/**
 * @brief pdf_template: an empty template on a page, with margins of 54
 *        points left unset, the body unset, no styles, no metadata, and the
 *        build's compression; it cannot fail.
 *
 * @param[out] _template  the template.
 * @param[in]  _page      the page, as d_pdf_page_size gives one.
 */
void
d_pdf_template_init(
    struct dj_pdf_template* _template,
    struct dj_pdf_size      _page
);

// 2.2    d_pdf_template_free
//------------------------------------------------------------------------------
/**
 * @brief Releases everything the template holds, and zeroes it; it cannot
 *        fail.
 *
 * @param[in,out] _template  the template, or NULL.
 */
void
d_pdf_template_free(
    struct dj_pdf_template* _template
);

// 2.3    d_pdf_template_elements
//------------------------------------------------------------------------------
/**
 * @brief The template's elements, to add to; it cannot fail.
 *
 * @param[in,out] _template  the template, or NULL.
 *
 * @return the elements, or NULL.
 */
struct dj_doc_elements*
d_pdf_template_elements(
    struct dj_pdf_template* _template
);

// 2.4    d_pdf_template_base
//------------------------------------------------------------------------------
/**
 * @brief The document template it is, for document_template.h's calls; it
 *        cannot fail.
 *
 * @param[in,out] _template  the template, or NULL.
 *
 * @return the document template, or NULL.
 */
struct dj_doc_template*
d_pdf_template_base(
    struct dj_pdf_template* _template
);

// 2.5    d_pdf_template_set_page
//------------------------------------------------------------------------------
/**
 * @brief page: the page the output is laid on; it cannot fail.
 *
 * @param[in,out] _template  the template, or NULL.
 * @param[in]     _page      the page.
 */
void
d_pdf_template_set_page(
    struct dj_pdf_template* _template,
    struct dj_pdf_size      _page
);

// 2.6    d_pdf_template_set_margins
//------------------------------------------------------------------------------
/**
 * @brief margins: the four margins, installed on a canvas the template makes;
 *        it cannot fail.
 *
 * @param[in,out] _template  the template, or NULL.
 * @param[in]     _left      points.
 * @param[in]     _right     points.
 * @param[in]     _top       points.
 * @param[in]     _bottom    points.
 */
void
d_pdf_template_set_margins(
    struct dj_pdf_template* _template,
    double                  _left,
    double                  _right,
    double                  _top,
    double                  _bottom
);

// 2.7    d_pdf_template_style
//------------------------------------------------------------------------------
/**
 * @brief style: binds a style's name to its PDF form, replacing any.
 *
 * @param[in,out] _template  the template.
 * @param[in]     _name      the name, or NULL for an empty one.
 * @param[in]     _style     the form.
 *
 * @return 1, or 0 when a pointer is null or memory could not be had, in
 *         which case the styles are as they were.
 */
int32_t
d_pdf_template_style(
    struct dj_pdf_template*           _template,
    const char*                       _name,
    const struct dj_pdf_canvas_style* _style
);

// 2.8    d_pdf_template_body_style
//------------------------------------------------------------------------------
/**
 * @brief body_style: the form of text with no named style; it cannot fail.
 *
 * @param[in,out] _template  the template, or NULL.
 * @param[in]     _style     the form, or NULL to do nothing.
 */
void
d_pdf_template_body_style(
    struct dj_pdf_template*           _template,
    const struct dj_pdf_canvas_style* _style
);

// 2.9    d_pdf_template_metadata
//------------------------------------------------------------------------------
/**
 * @brief metadata: sets a key of the document's Info, replacing any.
 *
 * @param[in,out] _template  the template.
 * @param[in]     _key       the key, or NULL for an empty one.
 * @param[in]     _value     the value, or NULL for an empty one.
 *
 * @return 1, or 0 when the template is null or memory could not be had, in
 *         which case the metadata is as it was.
 */
int32_t
d_pdf_template_metadata(
    struct dj_pdf_template* _template,
    const char*             _key,
    const char*             _value
);

// 2.10   d_pdf_template_set_compression
//------------------------------------------------------------------------------
/**
 * @brief compression: how the streams are written; the built-in backend
 *        writes them raw for a value it does not know, as the C++'s does;
 *        it cannot fail.
 *
 * @param[in,out] _template     the template, or NULL.
 * @param[in]     _compression  an enum dj_pdf_compression.
 */
void
d_pdf_template_set_compression(
    struct dj_pdf_template* _template,
    int32_t                 _compression
);

// 2.11   d_pdf_template_set_compression_level
//------------------------------------------------------------------------------
/**
 * @brief compression_level: Flate's level, 1 to 9, or 0 for the knob's; a
 *        level out of range is kept, and refused by the backend when
 *        rendering, as the C++'s is; it cannot fail.
 *
 * @param[in,out] _template  the template, or NULL.
 * @param[in]     _level     the level.
 */
void
d_pdf_template_set_compression_level(
    struct dj_pdf_template* _template,
    int32_t                 _level
);


//==============================================================================
// 3.  RENDERING
//==============================================================================

// 3.1    d_pdf_template_render_pdf
//------------------------------------------------------------------------------
/**
 * @brief render_pdf: the template rendered with bindings onto a canvas it
 *        makes, as a PDF file's bytes.
 *
 * @param[in]     _template  the template.
 * @param[in]     _context   the bindings, sequences and slots, or NULL for
 *                           none.
 * @param[in,out] _out       the bytes, appended.
 *
 * @return 1, or 0 when a pointer is null, memory could not be had, or the
 *         render failed.
 */
int32_t
d_pdf_template_render_pdf(
    const struct dj_pdf_template*         _template,
    const struct dj_doc_template_context* _context,
    struct dj_string*                     _out
);

// 3.2    d_pdf_template_save_pdf
//------------------------------------------------------------------------------
/**
 * @brief save_pdf: d_pdf_template_render_pdf, into a file.
 *
 * @param[in] _template  the template.
 * @param[in] _path      the file's path.
 * @param[in] _context   the bindings, or NULL for none.
 *
 * @return 1 when the file was written whole, else 0.
 */
int32_t
d_pdf_template_save_pdf(
    const struct dj_pdf_template*         _template,
    const char*                           _path,
    const struct dj_doc_template_context* _context
);

// 3.3    d_pdf_template_render_into
//------------------------------------------------------------------------------
/**
 * @brief render_into: the template rendered with bindings onto a caller's
 *        canvas, which keeps its margins.
 *
 * @param[in]     _template  the template.
 * @param[in,out] _canvas    the canvas.
 * @param[in]     _context   the bindings, or NULL for none.
 *
 * @return 1, or 0 when a pointer is null, memory could not be had, or the
 *         render failed.
 */
int32_t
d_pdf_template_render_into(
    const struct dj_pdf_template*         _template,
    struct dj_pdf_canvas*                 _canvas,
    const struct dj_doc_template_context* _context
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_PDF_TEMPLATE_H
