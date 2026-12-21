/*******************************************************************************
* djinterp [utility]                                                pdf_canvas.h
*
* A writer that flows content down the page: paragraphs, headings, single
* lines, bulleted lists, text boxes, bands, rules, space, page breaks and
* gridded tables, over the document facade, paginating as it goes.
*   It is the C++ DPdfCanvas (cpp/util/pdf/pdf_canvas.hpp) in C, and draws the
* same document call for call: a suite drives both with the same calls and
* compares the files byte for byte. Where the facade draws at points in the
* page's bottom-left user space, the canvas keeps a cursor that starts at the
* top margin and descends; content that would cross the bottom margin starts
* a new page. Placement is measured with pdf_metrics, so centring, the right
* edge, justification and wrapping are true for proportional faces too.
*   THE CANVAS DRAWS ON A DOCUMENT IT IS GIVEN, OR ON ITS OWN. Given one, it
* borrows it, and the caller keeps the backend; d_pdf_canvas_init_builtin
* instead sets up the built-in writer inside the canvas, which
* d_pdf_canvas_dispose releases. Either way the canvas points into itself or
* at the caller's document, so it is used where it was initialised: it is not
* copied or moved.
*   EVERY CALL SAYS WHETHER IT WORKED. The C++ calls return nothing; these
* return 1 or 0, and `last_status` says why one failed: an argument it cannot
* use, memory it could not get, or the document refusing a call (whose own
* `last_status` then says why). A call that fails may have drawn part of what
* it was given, and the cursor stays where that drawing stopped, as the C++'s
* would.
*   TEXT IS SINGLE-BYTE. Strings are WinAnsi, as the facade writes them, so a
* UTF-8 bullet would print as two wrong glyphs; the default bullet is the
* WinAnsi bullet byte, 0x95. Flowed text is given with its length; a list's
* items and a table's cells are arrays of NUL-terminated strings.
*
* HOW TO USE
* ----------
*   Keep a struct dj_pdf_canvas and start it with d_pdf_canvas_init_builtin,
* which owns the built-in writer, or d_pdf_canvas_init over a document of the
* caller's. Set the page and margins, then write from the top down with
* d_pdf_canvas_paragraph, d_pdf_canvas_heading, d_pdf_canvas_bullet_list,
* d_pdf_canvas_text_box, d_pdf_canvas_band, d_pdf_canvas_rule,
* d_pdf_canvas_table and the rest; the canvas starts pages as the cursor reaches
* the bottom margin. Save with d_pdf_canvas_save or d_pdf_canvas_save_to, or
* take the bytes with d_pdf_canvas_to_bytes, and end with d_pdf_canvas_dispose.
* A call that returns 0 leaves its reason in d_pdf_canvas_last_status.
*
* OPTIONS
* -------
*   The page size, the margins and the metadata; each call's style; a table's
* options, among them a callback that formats each cell.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The built-in backend's are
* pdf_builtin_writer.h's.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/pdf/pdf_canvas.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.17
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Styles
         1.  dj_pdf_canvas_style
    2.  Tables
         1.  dj_pdf_cell_format
         2.  dj_pdf_cell_format_fn
         3.  dj_pdf_table_row
         4.  dj_pdf_table_options
    3.  The canvas
         1.  dj_pdf_canvas_status
         2.  dj_pdf_canvas
    4.  Defaults
2.  STYLES AND OPTIONS
    ------------------
3.  LIFECYCLE
    ---------
4.  CONFIGURATION AND QUERIES
    -------------------------
5.  FLOW
    ----
6.  BOXES, BANDS AND GRAPHICS
    -------------------------
7.  TABLES
    ------
8.  OUTPUT
    ------
*/

#ifndef DJINTERP_C_UTIL_PDF_CANVAS_H
#define DJINTERP_C_UTIL_PDF_CANVAS_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"         // framework root
#include "../../text/text_align.h"  // dj_text_align
#include "./pdf_primitives.h"       // dj_pdf_font, dj_pdf_color, ...
#include "./pdf_document.h"         // dj_pdf_document, dj_pdf_backend
#include "./pdf_builtin_writer.h"   // dj_pdf_builtin
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN

// forward declarations
struct dj_ostream;
struct dj_string;


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Styles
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

// 1.2    Tables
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

// dj_pdf_cell_format_fn
//   type: the format of the cell at a row and column. The header, when the
// table has one, is row 0, and the other rows keep their index in the rows
// given, so a stripe on every other row reads as `(_row % 2) == 0`.
typedef struct dj_pdf_cell_format (*dj_pdf_cell_format_fn)(void*  _context,
                                                           size_t _row,
                                                           size_t _column);

// dj_pdf_table_row
//   struct: one row of a table: its cells, NUL-terminated strings, borrowed
// for the call. A row shorter than the table leaves its last columns empty.
struct dj_pdf_table_row
{
    const char* const* cells;
    size_t             count;
};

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

// 1.3    The canvas
//------------------------------------------------------------------------------
// dj_pdf_canvas_status
//   enum: why the last call failed.
enum dj_pdf_canvas_status
{
    D_PDF_CANVAS_OK              = 0,
    D_PDF_CANVAS_BAD_ARGUMENT    = 1,  // a null canvas, text or options
    D_PDF_CANVAS_NO_MEMORY       = 2,  // scratch space could not be had
    D_PDF_CANVAS_DOCUMENT_FAILED = 3,  // the document refused a call
    D_PDF_CANVAS_STATUS_COUNT    = 4
};

// dj_pdf_canvas
//   struct: a cursor over a document. `document` is the document drawn on: the
// caller's, or `own_document` when `owns` is set, in which case the three
// own_ members are the built-in writer the canvas set up. The members are the
// canvas's: a caller reads them through the functions below.
struct dj_pdf_canvas
{
    struct dj_pdf_document* document;
    struct dj_pdf_size      page;
    double                  margin_left;
    double                  margin_right;
    double                  margin_top;
    double                  margin_bottom;
    double                  cursor_y;
    int32_t                 started;
    int32_t                 owns;
    int32_t                 last_status;  // enum dj_pdf_canvas_status
    int32_t                 reserved;     // pad; must be 0
    struct dj_pdf_document  own_document;
    struct dj_pdf_backend   own_backend;
    struct dj_pdf_builtin   own_writer;
};

// 1.4    Defaults
//------------------------------------------------------------------------------
// D_PDF_CANVAS_MARGIN
//   constant: each margin of a new canvas, in points (three quarters of an
// inch).
#define D_PDF_CANVAS_MARGIN       54.0

// D_PDF_CANVAS_RULE_WIDTH
//   constant: a rule's usual width, in points, and a text box border's.
#define D_PDF_CANVAS_RULE_WIDTH   0.75

// D_PDF_CANVAS_BOX_PADDING
//   constant: the usual padding inside a text box or a band, in points.
#define D_PDF_CANVAS_BOX_PADDING  6.0

// D_PDF_CANVAS_BULLET
//   constant: the usual bullet, WinAnsi's bullet byte.
#define D_PDF_CANVAS_BULLET       "\x95"


//==============================================================================
// 2.  STYLES AND OPTIONS
//==============================================================================

/**
 * @brief Gives the usual style for body text: Helvetica at 11 points, black,
 *        at the left, 14 points from baseline to baseline, no indent, and 6
 *        points after; it cannot fail.
 *
 * @return the style.
 */
struct dj_pdf_canvas_style
d_pdf_canvas_style_init(void);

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

/**
 * @brief Gives a cell format that changes nothing: every has_ flag clear,
 *        with a white fill, black text, the left, and Helvetica at 10 points
 *        behind them; it cannot fail.
 *
 * @return the format.
 */
struct dj_pdf_cell_format
d_pdf_cell_format_init(void);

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


//==============================================================================
// 3.  LIFECYCLE
//==============================================================================

/**
 * @brief Sets a canvas up over a document the caller keeps, with 54-point
 *        margins; nothing is drawn until the first call that draws.
 *
 * @param[out] _canvas    the canvas.
 * @param[in]  _document  the document drawn on, borrowed for the canvas's
 *                        life.
 * @param[in]  _page      the size of each page it starts.
 *
 * @return 1, or 0 when either pointer is null.
 */
int32_t
d_pdf_canvas_init(
    struct dj_pdf_canvas*   _canvas,
    struct dj_pdf_document* _document,
    struct dj_pdf_size      _page
);

/**
 * @brief Sets a canvas up over a document of its own, written by the
 *        built-in writer, with 54-point margins.
 *
 * @param[out] _canvas   the canvas; it is not moved after this.
 * @param[in]  _page     the size of each page it starts.
 * @param[in]  _options  the writer's options, or NULL for the knobs'.
 *
 * @return 1, or 0 when the canvas is null or the options are not valid.
 */
int32_t
d_pdf_canvas_init_builtin(
    struct dj_pdf_canvas*                _canvas,
    struct dj_pdf_size                   _page,
    const struct dj_pdf_builtin_options* _options
);

/**
 * @brief Releases what the canvas holds: the built-in writer's document,
 *        when it owns one, and nothing of a borrowed document; it cannot
 *        fail.
 *
 * @param[in,out] _canvas  the canvas, or NULL.
 */
void
d_pdf_canvas_dispose(
    struct dj_pdf_canvas* _canvas
);


//==============================================================================
// 4.  CONFIGURATION AND QUERIES
//==============================================================================

/**
 * @brief Sets the size of the pages started from now on; it cannot fail.
 *
 * @param[in,out] _canvas  the canvas.
 * @param[in]     _page    the size.
 */
void
d_pdf_canvas_set_page_size(
    struct dj_pdf_canvas* _canvas,
    struct dj_pdf_size    _page
);

/**
 * @brief Sets the four margins, in points, for what is drawn from now on;
 *        it cannot fail.
 *
 * @param[in,out] _canvas  the canvas.
 * @param[in]     _left    the left margin.
 * @param[in]     _right   the right margin.
 * @param[in]     _top     the top margin.
 * @param[in]     _bottom  the bottom margin.
 */
void
d_pdf_canvas_set_margins(
    struct dj_pdf_canvas* _canvas,
    double                _left,
    double                _right,
    double                _top,
    double                _bottom
);

/**
 * @brief Sets an entry of the document's information dictionary.
 *
 * @param[in,out] _canvas  the canvas.
 * @param[in]     _key     the entry's name, such as "Title".
 * @param[in]     _value   its value.
 *
 * @return 1, or 0 when an argument is null or the document refuses it.
 */
int32_t
d_pdf_canvas_set_metadata(
    struct dj_pdf_canvas* _canvas,
    const char*           _key,
    const char*           _value
);

/**
 * @brief Gives the width between the side margins; it cannot fail.
 *
 * @param[in] _canvas  the canvas.
 *
 * @return the width, in points.
 */
double
d_pdf_canvas_content_width(
    const struct dj_pdf_canvas* _canvas
);

/**
 * @brief Gives the height of the top margin's edge, where each page's
 *        content starts; it cannot fail.
 *
 * @param[in] _canvas  the canvas.
 *
 * @return the height above the page's foot, in points.
 */
double
d_pdf_canvas_content_top(
    const struct dj_pdf_canvas* _canvas
);

/**
 * @brief Gives the height of the bottom margin's edge, below which nothing
 *        flows; it cannot fail.
 *
 * @param[in] _canvas  the canvas.
 *
 * @return the height above the page's foot, in points.
 */
double
d_pdf_canvas_content_bottom(
    const struct dj_pdf_canvas* _canvas
);

/**
 * @brief Gives the cursor's height, where the next content starts; it
 *        cannot fail.
 *
 * @param[in] _canvas  the canvas.
 *
 * @return the height above the page's foot, in points; 0 before anything
 *         is drawn.
 */
double
d_pdf_canvas_cursor_y(
    const struct dj_pdf_canvas* _canvas
);

/**
 * @brief Gives the document the canvas draws on, for what the canvas does
 *        not draw itself; it cannot fail.
 *
 * @param[in] _canvas  the canvas.
 *
 * @return the document.
 */
struct dj_pdf_document*
d_pdf_canvas_document(
    struct dj_pdf_canvas* _canvas
);

/**
 * @brief Gives why the last call on the canvas failed; it cannot fail.
 *
 * @param[in] _canvas  the canvas.
 *
 * @return an enum dj_pdf_canvas_status, D_PDF_CANVAS_OK after a call that
 *         worked.
 */
int32_t
d_pdf_canvas_last_status(
    const struct dj_pdf_canvas* _canvas
);


//==============================================================================
// 5.  FLOW
//==============================================================================

/**
 * @brief Flows text as a paragraph: wrapped to the content width less the
 *        style's indent (or to the whole width, when that leaves none),
 *        aligned, and justified on every line but the last when the style
 *        says so; the cursor moves past it and its space after.
 *
 * @param[in,out] _canvas  the canvas.
 * @param[in]     _text    the text; a newline ends a line.
 * @param[in]     _length  its length in bytes.
 * @param[in]     _style   how it is presented.
 *
 * @return 1, or 0 on a failure `last_status` names.
 */
int32_t
d_pdf_canvas_paragraph(
    struct dj_pdf_canvas*             _canvas,
    const char*                       _text,
    size_t                            _length,
    const struct dj_pdf_canvas_style* _style
);

/**
 * @brief Flows a heading: Helvetica Bold at 20, 16 or 13 points for levels
 *        1, 2 and 3, and 11 for any other, with baselines 1.25 times its
 *        size apart, 0.4 times its size after, and 0.3 times its size
 *        before unless it starts a page.
 *
 * @param[in,out] _canvas  the canvas.
 * @param[in]     _text    the heading's text.
 * @param[in]     _length  its length in bytes.
 * @param[in]     _level   1 for the largest.
 *
 * @return 1, or 0 on a failure `last_status` names.
 */
int32_t
d_pdf_canvas_heading(
    struct dj_pdf_canvas* _canvas,
    const char*           _text,
    size_t                _length,
    int                   _level
);

/**
 * @brief Places one line, not wrapped: cut to the content width less the
 *        indent, with an ellipsis where it had to be cut.
 *
 * @param[in,out] _canvas  the canvas.
 * @param[in]     _text    the line.
 * @param[in]     _length  its length in bytes.
 * @param[in]     _style   how it is presented; justify places it at the left.
 *
 * @return 1, or 0 on a failure `last_status` names.
 */
int32_t
d_pdf_canvas_line_of(
    struct dj_pdf_canvas*             _canvas,
    const char*                       _text,
    size_t                            _length,
    const struct dj_pdf_canvas_style* _style
);

/**
 * @brief Flows a bulleted list: each item a paragraph indented by the
 *        bullet and a space, the bullet hanging before its first line, with
 *        a quarter of the size after each item.
 *
 * @param[in,out] _canvas  the canvas.
 * @param[in]     _items   the items, NUL-terminated; none may be NULL, and
 *                         nothing is drawn when one is.
 * @param[in]     _count   how many there are.
 * @param[in]     _style   how they are presented; each line is placed by its
 *                         alignment, never justified.
 * @param[in]     _bullet  the bullet, NUL-terminated, or NULL for
 *                         D_PDF_CANVAS_BULLET.
 *
 * @return 1, or 0 on a failure `last_status` names.
 */
int32_t
d_pdf_canvas_bullet_list(
    struct dj_pdf_canvas*             _canvas,
    const char* const*                _items,
    size_t                            _count,
    const struct dj_pdf_canvas_style* _style,
    const char*                       _bullet
);


//==============================================================================
// 6.  BOXES, BANDS AND GRAPHICS
//==============================================================================

/**
 * @brief Draws text wrapped inside a rectangle, under its padding, and
 *        stops at the first line that would fall below it; the rectangle's
 *        border is drawn first when asked. The cursor does not move.
 *
 * @param[in,out] _canvas       the canvas.
 * @param[in]     _rect         the box, at its lower-left corner.
 * @param[in]     _text         the text.
 * @param[in]     _length       its length in bytes.
 * @param[in]     _style        how it is presented.
 * @param[in]     _padding      the space inside each edge, in points.
 * @param[in]     _draw_border  non-zero to stroke the box.
 * @param[in]     _border       the border's colour, or NULL for gray.
 *
 * @return 1, or 0 on a failure `last_status` names.
 */
int32_t
d_pdf_canvas_text_box(
    struct dj_pdf_canvas*             _canvas,
    struct dj_pdf_rect                _rect,
    const char*                       _text,
    size_t                            _length,
    const struct dj_pdf_canvas_style* _style,
    double                            _padding,
    int32_t                           _draw_border,
    const struct dj_pdf_color*        _border
);

/**
 * @brief Draws a band: a strip across the content width, filled, with the
 *        text wrapped inside its padding. The band is measured first and
 *        kept on one page; the cursor moves past it and the style's space
 *        after. Nothing is drawn when the padding leaves no width.
 *
 * @param[in,out] _canvas   the canvas.
 * @param[in]     _text     the text.
 * @param[in]     _length   its length in bytes.
 * @param[in]     _fill     the strip's colour.
 * @param[in]     _style    how the text is presented; justify places it at
 *                          the left.
 * @param[in]     _padding  the space inside each edge, in points.
 *
 * @return 1, or 0 on a failure `last_status` names.
 */
int32_t
d_pdf_canvas_band(
    struct dj_pdf_canvas*             _canvas,
    const char*                       _text,
    size_t                            _length,
    const struct dj_pdf_color*        _fill,
    const struct dj_pdf_canvas_style* _style,
    double                            _padding
);

/**
 * @brief Draws a rule across the content width, 4 points below the cursor,
 *        which moves 8 points.
 *
 * @param[in,out] _canvas  the canvas.
 * @param[in]     _width   the line's width, in points.
 * @param[in]     _color   its colour, or NULL for gray.
 *
 * @return 1, or 0 on a failure `last_status` names.
 */
int32_t
d_pdf_canvas_rule(
    struct dj_pdf_canvas*      _canvas,
    double                     _width,
    const struct dj_pdf_color* _color
);

/**
 * @brief Leaves space below the cursor, starting a page first when the
 *        space would cross the bottom margin.
 *
 * @param[in,out] _canvas  the canvas.
 * @param[in]     _points  the space.
 *
 * @return 1, or 0 on a failure `last_status` names.
 */
int32_t
d_pdf_canvas_vspace(
    struct dj_pdf_canvas* _canvas,
    double                _points
);

/**
 * @brief Starts a page; what follows is drawn from its top margin.
 *
 * @param[in,out] _canvas  the canvas.
 *
 * @return 1, or 0 on a failure `last_status` names.
 */
int32_t
d_pdf_canvas_page_break(
    struct dj_pdf_canvas* _canvas
);


//==============================================================================
// 7.  TABLES
//==============================================================================

/**
 * @brief Draws a gridded table: per row, the header's fill, each cell's
 *        fill, its box and its text, on one line, cut with an ellipsis to
 *        the cell and placed by its alignment. A row that would cross the
 *        bottom margin starts a page, which repeats the header. Nothing is
 *        drawn for no rows; a table with no columns still takes each row's
 *        height, as the C++'s does.
 *
 * @param[in,out] _canvas     the canvas.
 * @param[in]     _rows       the rows.
 * @param[in]     _row_count  how many there are.
 * @param[in]     _options    how the table is drawn.
 *
 * @return 1, or 0 on a failure `last_status` names.
 */
int32_t
d_pdf_canvas_table(
    struct dj_pdf_canvas*              _canvas,
    const struct dj_pdf_table_row*     _rows,
    size_t                             _row_count,
    const struct dj_pdf_table_options* _options
);


//==============================================================================
// 8.  OUTPUT
//==============================================================================

/**
 * @brief Closes the document and writes it to a file; a canvas that has
 *        drawn nothing writes one blank page.
 *
 * @param[in,out] _canvas  the canvas.
 * @param[in]     _path    the file's path.
 *
 * @return 1, or 0 on a failure `last_status` names.
 */
int32_t
d_pdf_canvas_save(
    struct dj_pdf_canvas* _canvas,
    const char*           _path
);

/**
 * @brief Closes the document and writes it to a stream; a canvas that has
 *        drawn nothing writes one blank page.
 *
 * @param[in,out] _canvas  the canvas.
 * @param[in,out] _os      the stream, which keeps why it took less than all.
 *
 * @return 1 when the stream took every byte, or 0 on a failure
 *         `last_status` names.
 */
int32_t
d_pdf_canvas_save_to(
    struct dj_pdf_canvas* _canvas,
    struct dj_ostream*    _os
);

/**
 * @brief Closes the document and appends its bytes to a string, through
 *        the document's stream slot.
 *
 * @param[in,out] _canvas  the canvas.
 * @param[in,out] _out     the string; the caller releases it.
 *
 * @return 1, or 0 on a failure `last_status` names.
 */
int32_t
d_pdf_canvas_to_bytes(
    struct dj_pdf_canvas* _canvas,
    struct dj_string*     _out
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_PDF_CANVAS_H
