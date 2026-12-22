/*******************************************************************************
* djinterp [utility]                                        pdf_canvas_options.h
*
* The PDF canvas's styles and table options.
*   How pdf_canvas.h presents what it writes: struct dj_pdf_canvas_style for
* each call that flows text, and struct dj_pdf_table_options, with its
* struct dj_pdf_cell_format and dj_pdf_cell_format_fn, for each table; with
* the calls that make the usual ones. They are pdf_canvas_options.hpp's
* DCanvasStyle and DTableOptions, in C. pdf_canvas.h includes this header.
*
* HOW TO USE
* ----------
*     struct dj_pdf_table_options opts;
*
*     opts = d_pdf_table_options_init();
*     opts.fill_header = 0;
*     d_pdf_canvas_table(&canvas, rows, row_count, &opts);
*
*   d_pdf_canvas_table is pdf_canvas.h's.
*
* OPTIONS
* -------
*   struct dj_pdf_canvas_style, at each call that flows text; struct
* dj_pdf_table_options, with its struct dj_pdf_cell_format and
* dj_pdf_cell_format_fn, at each table.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/pdf/pdf_canvas_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CANVAS STYLE
    ------------
    1.  dj_pdf_canvas_style
    2.  d_pdf_canvas_style_init
    3.  d_pdf_canvas_style_for
2.  TABLE OPTIONS
    -------------
    1.  dj_pdf_cell_format
    2.  dj_pdf_cell_format_fn
    3.  dj_pdf_table_options
    4.  d_pdf_cell_format_init
    5.  d_pdf_table_options_init
*/

#ifndef DJINTERP_C_UTIL_PDF_CANVAS_OPTIONS_H
#define DJINTERP_C_UTIL_PDF_CANVAS_OPTIONS_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"    // framework root
#include "./pdf_primitives.h"  // dj_pdf_font, dj_pdf_color
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CANVAS STYLE
//==============================================================================

// 1.1    dj_pdf_canvas_style
//------------------------------------------------------------------------------
// dj_pdf_canvas_style
//   struct: how a run of flowed text is presented: its face and size, colour,
// alignment (enum dj_text_align), the distance from one baseline to the next,
// a left indent, and the space left after it; distances are in points.
struct dj_pdf_canvas_style
{
    struct dj_pdf_font  font;
    struct dj_pdf_color color;
    int32_t             align;
    int32_t             reserved;  // pad; must be 0
    double              leading;
    double              indent;
    double              space_after;
};

// 1.2    d_pdf_canvas_style_init
//------------------------------------------------------------------------------
/**
 * @brief Gives the usual style for body text: Helvetica at 11 points, black,
 *        at the left, 14 points from baseline to baseline, no indent, and 6
 *        points after; it cannot fail.
 *
 * @return the style.
 */
struct dj_pdf_canvas_style
d_pdf_canvas_style_init(void);

// 1.3    d_pdf_canvas_style_for
//------------------------------------------------------------------------------
/**
 * @brief Gives a style for a face: black, at the left, no indent, its
 *        baselines 1.3 times its size apart, and half its size after; it
 *        cannot fail.
 *
 * @param[in] _font  the face and size.
 *
 * @return the style.
 */
struct dj_pdf_canvas_style
d_pdf_canvas_style_for(
    struct dj_pdf_font _font
);


//==============================================================================
// 2.  TABLE OPTIONS
//==============================================================================

// 2.1    dj_pdf_cell_format
//------------------------------------------------------------------------------
// dj_pdf_cell_format
//   struct: what one table cell changes of its row's style: a fill behind it,
// its text's colour, its alignment, its face. Each applies only where its
// has_ flag is set, so a cleared format changes nothing.
struct dj_pdf_cell_format
{
    int32_t             has_fill;
    int32_t             has_text_color;
    int32_t             has_align;
    int32_t             has_font;
    struct dj_pdf_color fill;
    struct dj_pdf_color text_color;
    int32_t             align;     // enum dj_text_align
    int32_t             reserved;  // pad; must be 0
    struct dj_pdf_font  font;
};

// 2.2    dj_pdf_cell_format_fn
//------------------------------------------------------------------------------
// dj_pdf_cell_format_fn
//   type: the format of the cell at a row and column. The header, when the
// table has one, is row 0, and the other rows keep their index in the rows
// given, so a stripe on every other row reads as `(_row % 2) == 0`.
typedef struct dj_pdf_cell_format (*dj_pdf_cell_format_fn)(void*  _context,
                                                           size_t _row,
                                                           size_t _column);

// 2.3    dj_pdf_table_options
//------------------------------------------------------------------------------
// dj_pdf_table_options
//   struct: how a table is drawn: its columns' widths (when `column_count` is
// 0, equal columns across the content width, as many as the longest row has),
// each cell's padding, the rows' height, the body's and the header's styles,
// the grid's colour and width, whether the first row is a header repeated at
// the top of each page, whether the header row is filled and with what, and
// a function giving each cell's format, with its context (NULL for none).
struct dj_pdf_table_options
{
    const double*              column_widths;
    size_t                     column_count;
    double                     padding;
    double                     row_height;
    struct dj_pdf_canvas_style body_style;
    struct dj_pdf_canvas_style header_style;
    struct dj_pdf_color        grid_color;
    double                     grid_width;
    int32_t                    has_header;
    int32_t                    fill_header;
    struct dj_pdf_color        header_fill;
    dj_pdf_cell_format_fn      cells;
    void*                      cells_context;
};

// 2.4    d_pdf_cell_format_init
//------------------------------------------------------------------------------
/**
 * @brief Gives a cell format that changes nothing: every has_ flag clear,
 *        with a white fill, black text, the left, and Helvetica at 10 points
 *        behind them; it cannot fail.
 *
 * @return the format.
 */
struct dj_pdf_cell_format
d_pdf_cell_format_init(void);

// 2.5    d_pdf_table_options_init
//------------------------------------------------------------------------------
/**
 * @brief Gives the usual table: equal columns, 4 points of padding, 18-point
 *        rows, Helvetica at 10 points in the body and its bold in the
 *        header, a gray half-point grid, a header filled light gray, and no
 *        cell formats; it cannot fail.
 *
 * @return the options.
 */
struct dj_pdf_table_options
d_pdf_table_options_init(void);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_PDF_CANVAS_OPTIONS_H
