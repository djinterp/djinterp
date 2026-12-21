/*******************************************************************************
* djinterp [utility]                              pdf_canvas_document_renderer.h
*
* The document renderer that lays a document out on the PDF canvas.
*   This is the C++ DPdfCanvasDocumentRenderer
* (cpp/util/pdf/pdf_canvas_document_renderer.hpp) in C: a renderer in the
* protocol of c/util/document/document_renderer.h that drives the canvas of
* pdf_canvas.h, so a document template's paragraphs wrap on measured widths
* and its tables become ruled grids whose header repeats on each page. A
* suite holds the two to one file for the same calls.
*   EVERY BLOCK IS A PARAGRAPH, OR A BAND. A paragraph, a key-value line
* ("key: value"), a bare line, and a heading that carries a `style` or a
* `background` hint, are paragraphs in their resolved style; one with a
* `background` of "#RRGGBB" is drawn as a band of that colour (white for any
* other spelling). A heading without either hint is the canvas's own, sized
* by its level. A rule is a 1-point line in the style's colour; space below 0
* or of 0 is 6 points; a list item is a paragraph, "N. " or "- " before it,
* indented 18 points a level below the first.
*   A STYLE RESOLVES from the body style, or the registered style the `style`
* hint names (an unregistered name keeps the body style), then `align`, a
* `size` above 0, a `color` of "#RRGGBB", and the face that `font` ("mono",
* "monospace", "Courier" or "courier"; "serif", "Times" or "times"), `bold`
* and `italic` name: with none of the three, the face is the base style's.
*   A TABLE IS HELD until it closes, as the canvas lays a grid out whole: its
* columns' headers are its first row, and each cell keeps its hints, which
* give its format as the canvas paints it: a registered style's colour, face
* and alignment, then `background`, `color` and `align` over them, over the
* zebra stripe, when set, on every other data row.
*   THE RENDERER DRAWS ON A CANVAS IT IS GIVEN, OR ON ITS OWN, as the canvas
* draws on a document; either way it is used where it was set up, and not
* moved.
*
* HOW TO USE
* ----------
*   Keep a struct dj_pdf_canvas_document_renderer and a struct dj_doc_renderer;
* d_pdf_canvas_document_renderer_init fills the table over a canvas of its own,
* d_pdf_canvas_document_renderer_init_on over the caller's. Drive the table with
* the d_doc_render_ calls, or hand it to a template; then save, or take the
* bytes with d_pdf_canvas_document_renderer_to_bytes, and end with
* d_pdf_canvas_document_renderer_free.
*
* OPTIONS
* -------
*   Named styles, which a hint's `style` selects, from
* d_pdf_canvas_document_renderer_register_style; the body style; the zebra
* stripe on a table's rows; and each call's hints: align, size, color, font,
* bold, italic and background.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The built-in backend's are
* pdf_builtin_writer.h's.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/pdf/pdf_canvas_document_renderer.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.17
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
2.  LIFECYCLE
    ---------
3.  STYLES AND STRIPES
    ------------------
4.  OUTPUT
    ------
*/

#ifndef DJINTERP_C_UTIL_PDF_CANVAS_DOCUMENT_RENDERER_H
#define DJINTERP_C_UTIL_PDF_CANVAS_DOCUMENT_RENDERER_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"                 // framework root
#include "../document/document_renderer.h"  // dj_doc_renderer
#include "./pdf_canvas.h"                   // dj_pdf_canvas
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN

// forward declarations
struct dj_ostream;
struct dj_string;


//==============================================================================
// 1.  TYPES
//==============================================================================

// dj_pdf_doc_style
//   struct: a registered style: its name, owned, and the canvas style.
struct dj_pdf_doc_style
{
    char*                      name;
    struct dj_pdf_canvas_style style;
};

// dj_pdf_doc_cell
//   struct: a held table cell: its text and its hints, owned.
struct dj_pdf_doc_cell
{
    char*                    text;
    struct dj_doc_attributes attrs;
};

// dj_pdf_doc_row
//   struct: a held table row.
struct dj_pdf_doc_row
{
    struct dj_pdf_doc_cell* cells;
    size_t                  count;
    size_t                  capacity;
};

// dj_pdf_canvas_document_renderer
//   struct: the renderer's state: the canvas it draws on, its own when `owns`
// is set; the registered styles and the body style; the table held, its
// header first when it has one, and the row being filled; the zebra stripe;
// the open lists; and whether any call has failed. Its members are its own.
struct dj_pdf_canvas_document_renderer
{
    struct dj_pdf_canvas*      canvas;
    struct dj_pdf_canvas       own_canvas;
    int32_t                    owns;
    int32_t                    failed;
    struct dj_pdf_doc_style*   styles;
    size_t                     style_count;
    size_t                     style_capacity;
    struct dj_pdf_canvas_style body;
    struct dj_pdf_doc_row*     grid;
    size_t                     grid_count;
    size_t                     grid_capacity;
    struct dj_pdf_doc_row      row;
    int32_t                    have_header;
    int32_t                    zebra;
    struct dj_pdf_color        zebra_fill;
    int32_t*                   ordered;
    size_t*                    counters;
    size_t                     depth;
    size_t                     depth_capacity;
};


//==============================================================================
// 2.  LIFECYCLE
//==============================================================================

/**
 * @brief Sets up a renderer over a canvas of its own, written by the
 *        built-in writer, and fills a table over it.
 *
 * @param[out] _pdf       the renderer; it is not moved after this.
 * @param[out] _renderer  the table to call it through.
 * @param[in]  _page      the size of each page.
 * @param[in]  _options   the writer's options, or NULL for the knobs'.
 *
 * @return 1, or 0 when a pointer is null or the options are not valid.
 */
int32_t
d_pdf_canvas_document_renderer_init(
    struct dj_pdf_canvas_document_renderer* _pdf,
    struct dj_doc_renderer*                 _renderer,
    struct dj_pdf_size                      _page,
    const struct dj_pdf_builtin_options*    _options
);

/**
 * @brief Sets up a renderer over a canvas the caller keeps, so the caller
 *        may draw before and after the document, and fills a table over it.
 *
 * @param[out] _pdf       the renderer; it is not moved after this.
 * @param[out] _renderer  the table to call it through.
 * @param[in]  _canvas    the canvas, borrowed for the renderer's life.
 *
 * @return 1, or 0 when a pointer is null.
 */
int32_t
d_pdf_canvas_document_renderer_init_on(
    struct dj_pdf_canvas_document_renderer* _pdf,
    struct dj_doc_renderer*                 _renderer,
    struct dj_pdf_canvas*                   _canvas
);

/**
 * @brief Releases what the renderer holds, its own canvas among it; it
 *        cannot fail.
 *
 * @param[in,out] _pdf  the renderer, or NULL.
 */
void
d_pdf_canvas_document_renderer_free(
    struct dj_pdf_canvas_document_renderer* _pdf
);

/**
 * @brief Gives the canvas the renderer draws on, to draw on it directly; it
 *        cannot fail.
 *
 * @param[in] _pdf  the renderer.
 *
 * @return the canvas.
 */
struct dj_pdf_canvas*
d_pdf_canvas_document_renderer_canvas(
    struct dj_pdf_canvas_document_renderer* _pdf
);

/**
 * @brief Tells whether any call has failed; it cannot fail.
 *
 * @param[in] _pdf  the renderer.
 *
 * @return 1 or 0.
 */
int32_t
d_pdf_canvas_document_renderer_failed(
    const struct dj_pdf_canvas_document_renderer* _pdf
);


//==============================================================================
// 3.  STYLES AND STRIPES
//==============================================================================

/**
 * @brief Registers a style under a name, replacing one of that name.
 *
 * @param[in,out] _pdf    the renderer.
 * @param[in]     _name   the name, as a `style` hint gives it, copied.
 * @param[in]     _style  the style.
 *
 * @return 1, or 0 on a null argument or when memory could not be had.
 */
int32_t
d_pdf_canvas_document_renderer_register_style(
    struct dj_pdf_canvas_document_renderer* _pdf,
    const char*                             _name,
    const struct dj_pdf_canvas_style*       _style
);

/**
 * @brief Sets the style every block starts from; it cannot fail.
 *
 * @param[in,out] _pdf    the renderer.
 * @param[in]     _style  the style.
 */
void
d_pdf_canvas_document_renderer_set_body_style(
    struct dj_pdf_canvas_document_renderer* _pdf,
    const struct dj_pdf_canvas_style*       _style
);

/**
 * @brief Stripes every other data row of the tables that follow; a cell's
 *        own `background` still wins; it cannot fail.
 *
 * @param[in,out] _pdf   the renderer.
 * @param[in]     _fill  the stripe's colour.
 */
void
d_pdf_canvas_document_renderer_set_zebra(
    struct dj_pdf_canvas_document_renderer* _pdf,
    struct dj_pdf_color                     _fill
);

/**
 * @brief Drops the stripe; it cannot fail.
 *
 * @param[in,out] _pdf  the renderer.
 */
void
d_pdf_canvas_document_renderer_clear_zebra(
    struct dj_pdf_canvas_document_renderer* _pdf
);


//==============================================================================
// 4.  OUTPUT
//==============================================================================

/**
 * @brief Closes the document and appends its bytes to a string.
 *
 * @param[in,out] _pdf  the renderer.
 * @param[in,out] _out  the string; the caller releases it.
 *
 * @return 1, or 0 when the canvas could not.
 */
int32_t
d_pdf_canvas_document_renderer_to_bytes(
    struct dj_pdf_canvas_document_renderer* _pdf,
    struct dj_string*                       _out
);

/**
 * @brief Closes the document and writes it to a file.
 *
 * @param[in,out] _pdf   the renderer.
 * @param[in]     _path  the file's path.
 *
 * @return 1, or 0 when the canvas could not.
 */
int32_t
d_pdf_canvas_document_renderer_save(
    struct dj_pdf_canvas_document_renderer* _pdf,
    const char*                             _path
);

/**
 * @brief Closes the document and writes it to a stream.
 *
 * @param[in,out] _pdf  the renderer.
 * @param[in,out] _os   the stream.
 *
 * @return 1 when the stream took every byte, or 0.
 */
int32_t
d_pdf_canvas_document_renderer_save_to(
    struct dj_pdf_canvas_document_renderer* _pdf,
    struct dj_ostream*                      _os
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_PDF_CANVAS_DOCUMENT_RENDERER_H
