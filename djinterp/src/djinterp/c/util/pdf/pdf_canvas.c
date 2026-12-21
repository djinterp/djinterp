/*******************************************************************************
* djinterp [utility]                                                pdf_canvas.c
*
* The flowing writer over the document facade.
*   Defines what pdf_canvas.h declares, following the C++ DPdfCanvas line for
* line: the same measurements, in the same order, drawn in the same order, so
* the two write the same file. Where the C++ builds strings (a wrapped line, a
* cut cell), this keeps spans into the caller's text, and allocates only the
* list of a paragraph's lines, a cut cell's text and a table's equal columns,
* each released before the call returns. Measuring is pdf_metrics's, which
* sums a string's advances before scaling them where the C++ scales each.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/pdf/pdf_canvas.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/pdf/pdf_canvas.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <stdlib.h>  // malloc, free
#include <string.h>  // memset, strlen, memcpy
// djinterp
#include "../../../../../inc/djinterp/c/util/pdf/pdf_metrics.h"  // d_pdf_text_width, wrapping
#include "../../../../../inc/djinterp/c/util/ostream/ostream.h"  // d_ostream_init_string
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  INTERNAL: STATUS, PAINTS AND MEASURES
//==============================================================================

/**
 * @brief Records why a call failed; it cannot fail.
 *
 * @param[in,out] _canvas  the canvas.
 * @param[in]     _status  an enum dj_pdf_canvas_status.
 *
 * @return 0, the failing call's result.
 */
static int32_t
d_internal_pdf_canvas_fail(
    struct dj_pdf_canvas* _canvas,
    int32_t               _status
)
{
    _canvas->last_status = _status;

    return 0;
}

/**
 * @brief Turns a facade call's result into the canvas's: the document's own
 *        status keeps the detail; it cannot fail.
 *
 * @param[in,out] _canvas  the canvas.
 * @param[in]     _ok      the facade's 1 or 0.
 *
 * @return 1 or 0, as `_ok`.
 */
static int32_t
d_internal_pdf_canvas_drew(
    struct dj_pdf_canvas* _canvas,
    int32_t               _ok
)
{
    if (!_ok)
    {
        return d_internal_pdf_canvas_fail(
            _canvas,
            (int32_t)D_PDF_CANVAS_DOCUMENT_FAILED);
    }

    return 1;
}

/**
 * @brief Gives a stroke-only paint, as DPdfPaint::stroked does; it cannot
 *        fail.
 *
 * @param[in] _color  the stroke's colour.
 * @param[in] _width  the line's width.
 *
 * @return the paint.
 */
static struct dj_pdf_paint
d_internal_pdf_canvas_stroked(
    struct dj_pdf_color _color,
    double              _width
)
{
    struct dj_pdf_paint paint = d_pdf_paint_init();

    paint.stroke     = _color;
    paint.line_width = _width;
    paint.do_stroke  = 1;
    paint.do_fill    = 0;

    return paint;
}

/**
 * @brief Gives a fill-only paint, as DPdfPaint::filled does; it cannot fail.
 *
 * @param[in] _color  the fill's colour.
 *
 * @return the paint.
 */
static struct dj_pdf_paint
d_internal_pdf_canvas_filled(
    struct dj_pdf_color _color
)
{
    struct dj_pdf_paint paint = d_pdf_paint_init();

    paint.fill      = _color;
    paint.do_stroke = 0;
    paint.do_fill   = 1;

    return paint;
}

/**
 * @brief Draws a rectangle in a paint; the document's failure is recorded.
 *
 * @param[in,out] _canvas  the canvas.
 * @param[in]     _rect    the rectangle, from its bottom left corner.
 * @param[in]     _paint   the paint.
 *
 * @return 1, or 0 on a failure `last_status` names.
 */
static int32_t
d_internal_pdf_canvas_rect(
    struct dj_pdf_canvas*      _canvas,
    struct dj_pdf_rect         _rect,
    const struct dj_pdf_paint* _paint
)
{
    return d_internal_pdf_canvas_drew(_canvas,
                                      d_pdf_document_rect(_canvas->document,
                                                          _rect,
                                                          _paint));
}

/**
 * @brief Measures text in a face; it cannot fail.
 *
 * @param[in] _font    the face and size.
 * @param[in] _text    the text.
 * @param[in] _length  its length in bytes.
 *
 * @return its width, in points.
 */
static double
d_internal_pdf_canvas_width(
    const struct dj_pdf_font* _font,
    const char*               _text,
    size_t                    _length
)
{
    return d_pdf_text_width(_font->family,
                            _text,
                            _length,
                            _font->size);
}

/**
 * @brief Wraps text to a width into a list of lines the caller frees.
 *
 * @param[in,out] _canvas  the canvas, for the status.
 * @param[in]     _font    the face and size.
 * @param[in]     _text    the text.
 * @param[in]     _length  its length in bytes.
 * @param[in]     _width   the width, in points.
 * @param[out]    _lines   the lines, spans into `_text`; NULL for none.
 * @param[out]    _count   how many there are.
 *
 * @return 1, or 0 when the list could not be allocated.
 */
static int32_t
d_internal_pdf_canvas_wrap(
    struct dj_pdf_canvas*     _canvas,
    const struct dj_pdf_font* _font,
    const char*               _text,
    size_t                    _length,
    double                    _width,
    struct dj_pdf_wrap_line** _lines,
    size_t*                   _count
)
{
    const size_t count = d_pdf_wrap_to_width(_font->family,
                                             _text,
                                             _length,
                                             _font->size,
                                             _width,
                                             NULL,
                                             0u);

    *_lines = NULL;
    *_count = 0u;

    if (count == 0u)
    {
        return 1;
    }

    *_lines = (struct dj_pdf_wrap_line*)malloc(count * sizeof(**_lines));

    if (*_lines == NULL)
    {
        return d_internal_pdf_canvas_fail(_canvas,
                                          (int32_t)D_PDF_CANVAS_NO_MEMORY);
    }

    *_count = d_pdf_wrap_to_width(_font->family,
                                  _text,
                                  _length,
                                  _font->size,
                                  _width,
                                  *_lines,
                                  count);

    return 1;
}

/**
 * @brief Cuts text to a width with an ellipsis, into a string the caller
 *        frees.
 *
 * @param[in,out] _canvas  the canvas, for the status.
 * @param[in]     _font    the face and size.
 * @param[in]     _text    the text.
 * @param[in]     _length  its length in bytes.
 * @param[in]     _width   the width, in points.
 * @param[out]    _shown   the text as shown; NULL on failure.
 * @param[out]    _shown_length  its length.
 *
 * @return 1, or 0 when the string could not be allocated.
 */
static int32_t
d_internal_pdf_canvas_cut(
    struct dj_pdf_canvas*     _canvas,
    const struct dj_pdf_font* _font,
    const char*               _text,
    size_t                    _length,
    double                    _width,
    char**                    _shown,
    size_t*                   _shown_length
)
{
    // the text, or a prefix of it and three dots, and a terminator
    const size_t capacity = _length + 4u;

    *_shown_length = 0u;
    *_shown        = (char*)malloc(capacity);

    if (*_shown == NULL)
    {
        return d_internal_pdf_canvas_fail(_canvas,
                                          (int32_t)D_PDF_CANVAS_NO_MEMORY);
    }

    *_shown_length = d_pdf_truncate_ellipsis(_font->family,
                                             _text,
                                             _length,
                                             _font->size,
                                             _width,
                                             *_shown,
                                             capacity);

    return 1;
}


//==============================================================================
// 2.  INTERNAL: PAGES AND PLACEMENT
//==============================================================================

/**
 * @brief Starts the first page and seats the cursor, once.
 *
 * @param[in,out] _canvas  the canvas.
 *
 * @return 1, or 0 when the document refuses the page.
 */
static int32_t
d_internal_pdf_canvas_start(
    struct dj_pdf_canvas* _canvas
)
{
    if (_canvas->started)
    {
        return 1;
    }

    if (!d_pdf_document_add_page(_canvas->document,
                                 _canvas->page))
    {
        return d_internal_pdf_canvas_drew(_canvas,
                                          0);
    }

    _canvas->cursor_y = d_pdf_canvas_content_top(_canvas);
    _canvas->started  = 1;

    return 1;
}

/**
 * @brief Starts a page when a height would not fit above the bottom margin.
 *
 * @param[in,out] _canvas  the canvas.
 * @param[in]     _needed  the height, in points.
 *
 * @return 1, or 0 when the document refuses the page.
 */
static int32_t
d_internal_pdf_canvas_room(
    struct dj_pdf_canvas* _canvas,
    double                _needed
)
{
    if ((_canvas->cursor_y - _needed) < d_pdf_canvas_content_bottom(_canvas))
    {
        if (!d_pdf_document_add_page(_canvas->document,
                                     _canvas->page))
        {
            return d_internal_pdf_canvas_drew(_canvas,
                                              0);
        }

        _canvas->cursor_y = d_pdf_canvas_content_top(_canvas);
    }

    return 1;
}

/**
 * @brief Draws text at a point in a style's face and colour.
 *
 * @param[in,out] _canvas  the canvas.
 * @param[in]     _x       the left of its baseline.
 * @param[in]     _y       the baseline's height.
 * @param[in]     _text    the text.
 * @param[in]     _length  its length in bytes.
 * @param[in]     _style   the style.
 *
 * @return 1, or 0 when the document refuses it.
 */
static int32_t
d_internal_pdf_canvas_text(
    struct dj_pdf_canvas*             _canvas,
    double                            _x,
    double                            _y,
    const char*                       _text,
    size_t                            _length,
    const struct dj_pdf_canvas_style* _style
)
{
    return d_internal_pdf_canvas_drew(
        _canvas,
        d_pdf_document_text(_canvas->document,
                            d_pdf_make_point(_x,
                                             _y),
                            _text,
                            _length,
                            &_style->font,
                            &_style->color));
}

/**
 * @brief Gives where a line starts across a width under an alignment;
 *        justify starts at the left, its spacing being placed separately; it
 *        cannot fail.
 *
 * @param[in] _text    the line.
 * @param[in] _length  its length in bytes.
 * @param[in] _style   the style.
 * @param[in] _left    the width's left edge.
 * @param[in] _width   the width.
 *
 * @return the line's left.
 */
static double
d_internal_pdf_canvas_aligned_x(
    const char*                       _text,
    size_t                            _length,
    const struct dj_pdf_canvas_style* _style,
    double                            _left,
    double                            _width
)
{
    double line_width = 0.0;

    if (_style->align == (int32_t)D_TEXT_ALIGN_CENTER)
    {
        line_width = d_internal_pdf_canvas_width(&_style->font,
                                                 _text,
                                                 _length);

        return (_left + ((_width - line_width) * 0.5));
    }

    if (_style->align == (int32_t)D_TEXT_ALIGN_RIGHT)
    {
        line_width = d_internal_pdf_canvas_width(&_style->font,
                                                 _text,
                                                 _length);

        return (_left + (_width - line_width));
    }

    return _left;
}

/**
 * @brief Gives the next word of a line, its words being what lies between
 *        spaces; it cannot fail.
 *
 * @param[in]     _text    the line.
 * @param[in]     _length  its length in bytes.
 * @param[in,out] _at      where to look from; left past the word.
 * @param[out]    _begin   where the word starts.
 *
 * @return the word's length, or 0 when no word is left.
 */
static size_t
d_internal_pdf_canvas_next_word(
    const char* _text,
    size_t      _length,
    size_t*     _at,
    size_t*     _begin
)
{
    size_t at = *_at;

    while ( (at < _length) &&
            (_text[at] == ' ') )
    {
        ++at;
    }

    *_begin = at;

    while ( (at < _length) &&
            (_text[at] != ' ') )
    {
        ++at;
    }

    *_at = at;

    return (at - *_begin);
}

/**
 * @brief Draws a line justified across a width, its words placed one by
 *        one with the slack shared between them; a line of fewer than two
 *        words, or one that already fills the width, is left to the caller.
 *
 * @param[in,out] _canvas    the canvas.
 * @param[in]     _text      the line.
 * @param[in]     _length    its length in bytes.
 * @param[in]     _style     the style.
 * @param[in]     _left      the width's left edge.
 * @param[in]     _baseline  the baseline's height.
 * @param[in]     _width     the width.
 * @param[out]    _placed    1 when the line was drawn here, 0 when not.
 *
 * @return 1, or 0 when the document refuses a word.
 */
static int32_t
d_internal_pdf_canvas_justified(
    struct dj_pdf_canvas*             _canvas,
    const char*                       _text,
    size_t                            _length,
    const struct dj_pdf_canvas_style* _style,
    double                            _left,
    double                            _baseline,
    double                            _width,
    int32_t*                          _placed
)
{
    size_t at          = 0u;
    size_t begin       = 0u;
    size_t word_length = 0u;
    size_t words       = 0u;
    size_t placed      = 0u;
    double words_width = 0.0;
    double slack       = 0.0;
    double gap         = 0.0;
    double x           = _left;

    *_placed = 0;

    // the words' own width, without the spaces
    word_length = d_internal_pdf_canvas_next_word(_text,
                                                  _length,
                                                  &at,
                                                  &begin);

    while (word_length > 0u)
    {
        words_width += d_internal_pdf_canvas_width(&_style->font,
                                                   _text + begin,
                                                   word_length);
        ++words;
        word_length = d_internal_pdf_canvas_next_word(_text,
                                                      _length,
                                                      &at,
                                                      &begin);
    }

    slack = _width - words_width;

    // one word, or no slack to share: the caller places the line
    if ( (words < 2u) ||
         (slack <= 0.0) )
    {
        return 1;
    }

    gap = slack / (double)(words - 1u);
    at  = 0u;

    word_length = d_internal_pdf_canvas_next_word(_text,
                                                  _length,
                                                  &at,
                                                  &begin);

    while (word_length > 0u)
    {
        if (!d_internal_pdf_canvas_text(_canvas,
                                        x,
                                        _baseline,
                                        _text + begin,
                                        word_length,
                                        _style))
        {
            return 0;
        }

        x += d_internal_pdf_canvas_width(&_style->font,
                                         _text + begin,
                                         word_length);
        ++placed;

        if (placed < words)
        {
            x += gap;
        }

        word_length = d_internal_pdf_canvas_next_word(_text,
                                                      _length,
                                                      &at,
                                                      &begin);
    }

    *_placed = 1;

    return 1;
}

/**
 * @brief Draws one line at the cursor, by the style's alignment, justified
 *        when the style says so and the line is not its paragraph's last.
 *
 * @param[in,out] _canvas  the canvas.
 * @param[in]     _text    the line.
 * @param[in]     _length  its length in bytes.
 * @param[in]     _style   the style.
 * @param[in]     _width   the width the line is placed across.
 * @param[in]     _last    non-zero for a paragraph's last line.
 *
 * @return 1, or 0 when the document refuses it.
 */
static int32_t
d_internal_pdf_canvas_place(
    struct dj_pdf_canvas*             _canvas,
    const char*                       _text,
    size_t                            _length,
    const struct dj_pdf_canvas_style* _style,
    double                            _width,
    int32_t                           _last
)
{
    const double left     = _canvas->margin_left + _style->indent;
    const double baseline = _canvas->cursor_y - _style->font.size;
    int32_t      placed   = 0;

    if ( (_style->align == (int32_t)D_TEXT_ALIGN_JUSTIFY) &&
         (!_last) )
    {
        if (!d_internal_pdf_canvas_justified(_canvas,
                                             _text,
                                             _length,
                                             _style,
                                             left,
                                             baseline,
                                             _width,
                                             &placed))
        {
            return 0;
        }

        if (placed)
        {
            return 1;
        }
    }

    return d_internal_pdf_canvas_text(
        _canvas,
        d_internal_pdf_canvas_aligned_x(_text,
                                        _length,
                                        _style,
                                        left,
                                        _width),
        baseline,
        _text,
        _length,
        _style);
}

/**
 * @brief Gives the width a style's lines flow across: the content width
 *        less the indent, or all of it when the indent leaves none; it cannot
 *        fail.
 *
 * @param[in] _canvas  the canvas.
 * @param[in] _indent  the indent.
 *
 * @return the width, in points.
 */
static double
d_internal_pdf_canvas_flow_width(
    const struct dj_pdf_canvas* _canvas,
    double                      _indent
)
{
    const double width = d_pdf_canvas_content_width(_canvas) - _indent;

    return (width <= 0.0) ? d_pdf_canvas_content_width(_canvas) : width;
}

/**
 * @brief Checks the arguments every drawing call shares and starts the
 *        first page.
 *
 * @param[in,out] _canvas  the canvas.
 * @param[in]     _ok      non-zero when the call's other arguments are good.
 *
 * @return 1, or 0 on a bad argument or a refused page.
 */
static int32_t
d_internal_pdf_canvas_begin(
    struct dj_pdf_canvas* _canvas,
    int32_t               _ok
)
{
    if (!_ok)
    {
        return d_internal_pdf_canvas_fail(_canvas,
                                          (int32_t)D_PDF_CANVAS_BAD_ARGUMENT);
    }

    _canvas->last_status = (int32_t)D_PDF_CANVAS_OK;

    return d_internal_pdf_canvas_start(_canvas);
}

/**
 * @brief Points a cleared canvas at its document and page, with the usual
 *        margins; it cannot fail.
 *
 * @param[in,out] _canvas    the canvas, already cleared.
 * @param[in]     _document  the document drawn on.
 * @param[in]     _page      the size of each page.
 */
static void
d_internal_pdf_canvas_seat(
    struct dj_pdf_canvas*   _canvas,
    struct dj_pdf_document* _document,
    struct dj_pdf_size      _page
)
{
    _canvas->document      = _document;
    _canvas->page          = _page;
    _canvas->margin_left   = D_PDF_CANVAS_MARGIN;
    _canvas->margin_right  = D_PDF_CANVAS_MARGIN;
    _canvas->margin_top    = D_PDF_CANVAS_MARGIN;
    _canvas->margin_bottom = D_PDF_CANVAS_MARGIN;

    return;
}


//==============================================================================
// 3.  STYLES AND OPTIONS
//==============================================================================

/*
d_pdf_canvas_style_init
  DPdfCanvas's canvas_style().
*/
struct dj_pdf_canvas_style
d_pdf_canvas_style_init(void)
{
    struct dj_pdf_canvas_style style;  // filled below

    memset(&style,
           0,
           sizeof(style));

    style.font        = d_pdf_make_font((int32_t)D_PDF_FONT_HELVETICA,
                                        11.0);
    style.color       = d_pdf_color_rgb(0.0,
                                        0.0,
                                        0.0);
    style.align       = (int32_t)D_TEXT_ALIGN_LEFT;
    style.leading     = 14.0;
    style.indent      = 0.0;
    style.space_after = 6.0;

    return style;
}

/*
d_pdf_canvas_style_for
  DPdfCanvas's canvas_style(font).
*/
struct dj_pdf_canvas_style
d_pdf_canvas_style_for(
    struct dj_pdf_font _font
)
{
    struct dj_pdf_canvas_style style = d_pdf_canvas_style_init();

    style.font        = _font;
    style.leading     = _font.size * 1.3;
    style.space_after = _font.size * 0.5;

    return style;
}

/*
d_pdf_cell_format_init
  DCellFormat().
*/
struct dj_pdf_cell_format
d_pdf_cell_format_init(void)
{
    struct dj_pdf_cell_format format;  // filled below

    memset(&format,
           0,
           sizeof(format));

    format.fill       = d_pdf_color_rgb(1.0,
                                        1.0,
                                        1.0);
    format.text_color = d_pdf_color_rgb(0.0,
                                        0.0,
                                        0.0);
    format.align      = (int32_t)D_TEXT_ALIGN_LEFT;
    format.font       = d_pdf_make_font((int32_t)D_PDF_FONT_HELVETICA,
                                        10.0);

    return format;
}

/*
d_pdf_table_options_init
  DTableOptions().
*/
struct dj_pdf_table_options
d_pdf_table_options_init(void)
{
    struct dj_pdf_table_options options;  // filled below

    memset(&options,
           0,
           sizeof(options));

    options.column_widths = NULL;
    options.column_count  = 0u;
    options.padding       = 4.0;
    options.row_height    = 18.0;
    options.body_style    =
        d_pdf_canvas_style_for(d_pdf_make_font((int32_t)D_PDF_FONT_HELVETICA,
                                               10.0));
    options.header_style  = d_pdf_canvas_style_for(
        d_pdf_make_font((int32_t)D_PDF_FONT_HELVETICA_BOLD,
                        10.0));
    options.grid_color    = d_pdf_color_rgb(0.5,
                                            0.5,
                                            0.5);
    options.grid_width    = 0.5;
    options.has_header    = 1;
    options.fill_header   = 1;
    options.header_fill   = d_pdf_color_rgb(235.0 / 255.0,
                                             235.0 / 255.0,
                                             235.0 / 255.0);
    options.cells         = NULL;
    options.cells_context = NULL;

    return options;
}


//==============================================================================
// 4.  LIFECYCLE
//==============================================================================

/*
d_pdf_canvas_init
  The borrowing DPdfCanvas constructor.
*/
int32_t
d_pdf_canvas_init(
    struct dj_pdf_canvas*   _canvas,
    struct dj_pdf_document* _document,
    struct dj_pdf_size      _page
)
{
    if ( (_canvas == NULL) ||
         (_document == NULL) )
    {
        return 0;
    }

    memset(_canvas,
           0,
           sizeof(*_canvas));
    d_internal_pdf_canvas_seat(_canvas,
                               _document,
                               _page);

    return 1;
}

/*
d_pdf_canvas_init_builtin
  The owning DPdfCanvas constructor: the writer's table over the canvas's own
writer, and the facade over the table, all inside the canvas.
*/
int32_t
d_pdf_canvas_init_builtin(
    struct dj_pdf_canvas*                _canvas,
    struct dj_pdf_size                   _page,
    const struct dj_pdf_builtin_options* _options
)
{
    if (_canvas == NULL)
    {
        return 0;
    }

    memset(_canvas,
           0,
           sizeof(*_canvas));

    if (!d_pdf_builtin_init(&_canvas->own_backend,
                            &_canvas->own_writer,
                            _options))
    {
        return 0;
    }

    if (!d_pdf_document_init(&_canvas->own_document,
                             &_canvas->own_backend))
    {
        d_pdf_builtin_dispose(&_canvas->own_writer);

        return 0;
    }

    d_internal_pdf_canvas_seat(_canvas,
                               &_canvas->own_document,
                               _page);
    _canvas->owns = 1;

    return 1;
}

/*
d_pdf_canvas_dispose
  The facade forgets its backend; the writer, which the facade was not given
to own, is released here.
*/
void
d_pdf_canvas_dispose(
    struct dj_pdf_canvas* _canvas
)
{
    if (_canvas == NULL)
    {
        return;
    }

    if (_canvas->owns)
    {
        d_pdf_document_dispose(&_canvas->own_document);
        d_pdf_builtin_dispose(&_canvas->own_writer);
    }

    memset(_canvas,
           0,
           sizeof(*_canvas));

    return;
}


//==============================================================================
// 5.  CONFIGURATION AND QUERIES
//==============================================================================

/*
d_pdf_canvas_set_page_size
  DPdfCanvas::set_page_size.
*/
void
d_pdf_canvas_set_page_size(
    struct dj_pdf_canvas* _canvas,
    struct dj_pdf_size    _page
)
{
    _canvas->page = _page;

    return;
}

/*
d_pdf_canvas_set_margins
  DPdfCanvas::set_margins.
*/
void
d_pdf_canvas_set_margins(
    struct dj_pdf_canvas* _canvas,
    double                _left,
    double                _right,
    double                _top,
    double                _bottom
)
{
    _canvas->margin_left   = _left;
    _canvas->margin_right  = _right;
    _canvas->margin_top    = _top;
    _canvas->margin_bottom = _bottom;

    return;
}

/*
d_pdf_canvas_set_metadata
  DPdfCanvas::metadata; the facade opens the document for it.
*/
int32_t
d_pdf_canvas_set_metadata(
    struct dj_pdf_canvas* _canvas,
    const char*           _key,
    const char*           _value
)
{
    if (_canvas == NULL)
    {
        return 0;
    }

    if ( (_key == NULL) ||
         (_value == NULL) )
    {
        return d_internal_pdf_canvas_fail(_canvas,
                                          (int32_t)D_PDF_CANVAS_BAD_ARGUMENT);
    }

    _canvas->last_status = (int32_t)D_PDF_CANVAS_OK;

    return d_internal_pdf_canvas_drew(
        _canvas,
        d_pdf_document_set_metadata(_canvas->document,
                                    _key,
                                    _value));
}

/*
d_pdf_canvas_content_width
  DPdfCanvas::content_width.
*/
double
d_pdf_canvas_content_width(
    const struct dj_pdf_canvas* _canvas
)
{
    return (_canvas->page.width - _canvas->margin_left -
            _canvas->margin_right);
}

/*
d_pdf_canvas_content_top
  DPdfCanvas::content_top.
*/
double
d_pdf_canvas_content_top(
    const struct dj_pdf_canvas* _canvas
)
{
    return (_canvas->page.height - _canvas->margin_top);
}

/*
d_pdf_canvas_content_bottom
  DPdfCanvas::content_bottom.
*/
double
d_pdf_canvas_content_bottom(
    const struct dj_pdf_canvas* _canvas
)
{
    return _canvas->margin_bottom;
}

/*
d_pdf_canvas_cursor_y
  DPdfCanvas::cursor_y.
*/
double
d_pdf_canvas_cursor_y(
    const struct dj_pdf_canvas* _canvas
)
{
    return _canvas->cursor_y;
}

/*
d_pdf_canvas_document
  DPdfCanvas::document.
*/
struct dj_pdf_document*
d_pdf_canvas_document(
    struct dj_pdf_canvas* _canvas
)
{
    return _canvas->document;
}

/*
d_pdf_canvas_last_status
  The status the last call left.
*/
int32_t
d_pdf_canvas_last_status(
    const struct dj_pdf_canvas* _canvas
)
{
    return _canvas->last_status;
}


//==============================================================================
// 6.  FLOW
//==============================================================================

/*
d_pdf_canvas_paragraph
  DPdfCanvas::paragraph: each wrapped line needs its leading's room, is placed,
and moves the cursor down by it; the space after follows the last.
*/
int32_t
d_pdf_canvas_paragraph(
    struct dj_pdf_canvas*             _canvas,
    const char*                       _text,
    size_t                            _length,
    const struct dj_pdf_canvas_style* _style
)
{
    struct dj_pdf_wrap_line* lines = NULL;
    size_t                   count = 0u;
    size_t                   i     = 0u;
    double                   width = 0.0;
    int32_t                  ok    = 1;

    if (_canvas == NULL)
    {
        return 0;
    }

    if (!d_internal_pdf_canvas_begin(_canvas,
                                     ( (_text != NULL) ||
                                       (_length == 0u) ) &&
                                     (_style != NULL)))
    {
        return 0;
    }

    width = d_internal_pdf_canvas_flow_width(_canvas,
                                             _style->indent);

    if (!d_internal_pdf_canvas_wrap(_canvas,
                                    &_style->font,
                                    _text,
                                    _length,
                                    width,
                                    &lines,
                                    &count))
    {
        return 0;
    }

    for (i = 0u; i < count; ++i)
    {
        ok = d_internal_pdf_canvas_room(_canvas,
                                        _style->leading);

        if (ok)
        {
            ok = d_internal_pdf_canvas_place(_canvas,
                                             lines[i].begin,
                                             lines[i].length,
                                             _style,
                                             width,
                                             (i + 1u == count) ? 1 : 0);
        }

        if (!ok)
        {
            break;
        }

        _canvas->cursor_y -= _style->leading;
    }

    free(lines);

    if (!ok)
    {
        return 0;
    }

    _canvas->cursor_y -= _style->space_after;

    return 1;
}

/*
d_pdf_canvas_heading
  DPdfCanvas::heading.
*/
int32_t
d_pdf_canvas_heading(
    struct dj_pdf_canvas* _canvas,
    const char*           _text,
    size_t                _length,
    int                   _level
)
{
    struct dj_pdf_canvas_style style;  // filled below
    double                     size = 11.0;

    if (_canvas == NULL)
    {
        return 0;
    }

    if (!d_internal_pdf_canvas_begin(_canvas,
                                     ( (_text != NULL) ||
                                       (_length == 0u) )))
    {
        return 0;
    }

    switch (_level)
    {
        case 1:
        {
            size = 20.0;

            break;
        }

        case 2:
        {
            size = 16.0;

            break;
        }

        case 3:
        {
            size = 13.0;

            break;
        }

        default:
        {
            size = 11.0;

            break;
        }
    }

    style = d_pdf_canvas_style_for(
        d_pdf_make_font((int32_t)D_PDF_FONT_HELVETICA_BOLD,
                        size));
    style.leading     = size * 1.25;
    style.space_after = size * 0.4;

    // a little space above, unless the heading starts a page
    if (_canvas->cursor_y < d_pdf_canvas_content_top(_canvas))
    {
        _canvas->cursor_y -= (size * 0.3);
    }

    return d_pdf_canvas_paragraph(_canvas,
                                  _text,
                                  _length,
                                  &style);
}

/*
d_pdf_canvas_line_of
  DPdfCanvas::line_of. The width is the content width less the indent, as the
C++'s is, with no fallback when that leaves none.
*/
int32_t
d_pdf_canvas_line_of(
    struct dj_pdf_canvas*             _canvas,
    const char*                       _text,
    size_t                            _length,
    const struct dj_pdf_canvas_style* _style
)
{
    char*   shown        = NULL;
    size_t  shown_length = 0u;
    double  width        = 0.0;
    int32_t ok           = 0;

    if (_canvas == NULL)
    {
        return 0;
    }

    if ( (!d_internal_pdf_canvas_begin(_canvas,
                                       ( (_text != NULL) ||
                                         (_length == 0u) ) &&
                                       (_style != NULL))) ||
         (!d_internal_pdf_canvas_room(_canvas,
                                      _style->leading)) )
    {
        return 0;
    }

    width = d_pdf_canvas_content_width(_canvas) - _style->indent;

    if (!d_internal_pdf_canvas_cut(_canvas,
                                   &_style->font,
                                   _text,
                                   _length,
                                   width,
                                   &shown,
                                   &shown_length))
    {
        return 0;
    }

    ok = d_internal_pdf_canvas_place(_canvas,
                                     shown,
                                     shown_length,
                                     _style,
                                     width,
                                     1);

    free(shown);

    if (!ok)
    {
        return 0;
    }

    _canvas->cursor_y -= _style->leading;

    return 1;
}

/**
 * @brief Measures a bullet list's hang: the bullet and a space, measured as
 *        one string.
 *
 * @param[in,out] _canvas  the canvas.
 * @param[in]     _style   the list's style.
 * @param[in]     _bullet  the bullet.
 * @param[in]     _length  its length in bytes.
 * @param[out]    _hang    the hang, in points.
 *
 * @return 1, or 0 on a failure `last_status` names.
 */
static int32_t
d_internal_pdf_canvas_hang(
    struct dj_pdf_canvas*             _canvas,
    const struct dj_pdf_canvas_style* _style,
    const char*                       _bullet,
    size_t                            _length,
    double*                           _hang
)
{
    char* hung = (char*)malloc(_length + 1u);

    if (hung == NULL)
    {
        return d_internal_pdf_canvas_fail(_canvas,
                                          (int32_t)D_PDF_CANVAS_NO_MEMORY);
    }

    memcpy(hung,
           _bullet,
           _length);
    hung[_length] = ' ';
    *_hang        = d_internal_pdf_canvas_width(&_style->font,
                                                hung,
                                                _length + 1u);
    free(hung);

    return 1;
}

/**
 * @brief Writes one item of a bullet list: wrapped within the hang, its
 *        first line carrying the bullet at the style's own indent.
 *
 * @param[in,out] _canvas  the canvas.
 * @param[in]     _style   the list's style.
 * @param[in]     _bullet  the bullet.
 * @param[in]     _length  its length in bytes.
 * @param[in]     _hang    the hang, in points.
 * @param[in]     _text    the item.
 *
 * @return 1, or 0 on a failure `last_status` names.
 */
static int32_t
d_internal_pdf_canvas_bullet_item(
    struct dj_pdf_canvas*             _canvas,
    const struct dj_pdf_canvas_style* _style,
    const char*                       _bullet,
    size_t                            _length,
    double                            _hang,
    const char*                       _text
)
{
    struct dj_pdf_canvas_style item  = *_style;
    struct dj_pdf_wrap_line*   lines = NULL;
    size_t                     count = 0u;
    size_t                     k     = 0u;
    double                     width = 0.0;
    int32_t                    ok    = 1;

    item.indent      = _style->indent + _hang;
    item.space_after = _style->font.size * 0.25;
    width            = d_internal_pdf_canvas_flow_width(_canvas,
                                                        item.indent);

    if (!d_internal_pdf_canvas_wrap(_canvas,
                                    &item.font,
                                    _text,
                                    strlen(_text),
                                    width,
                                    &lines,
                                    &count))
    {
        return 0;
    }

    for (k = 0u; k < count; ++k)
    {
        ok = d_internal_pdf_canvas_room(_canvas,
                                        item.leading);

        // the first line carries the bullet, in the hang
        if ( (ok) &&
             (k == 0u) )
        {
            ok = d_internal_pdf_canvas_text(
                _canvas,
                _canvas->margin_left + _style->indent,
                _canvas->cursor_y - item.font.size,
                _bullet,
                _length,
                &item);
        }

        if (ok)
        {
            ok = d_internal_pdf_canvas_place(_canvas,
                                             lines[k].begin,
                                             lines[k].length,
                                             &item,
                                             width,
                                             1);
        }

        if (!ok)
        {
            break;
        }

        _canvas->cursor_y -= item.leading;
    }

    free(lines);

    if (!ok)
    {
        return 0;
    }

    _canvas->cursor_y -= item.space_after;

    return 1;
}

/*
d_pdf_canvas_bullet_list
  DPdfCanvas::bullet_list. The hang is the width of the bullet and a space,
measured together; the bullet is drawn before each item's first line, at the
style's own indent.
*/
int32_t
d_pdf_canvas_bullet_list(
    struct dj_pdf_canvas*             _canvas,
    const char* const*                _items,
    size_t                            _count,
    const struct dj_pdf_canvas_style* _style,
    const char*                       _bullet
)
{
    const char* const bullet        = (_bullet != NULL)
                                          ? _bullet
                                          : D_PDF_CANVAS_BULLET;
    const size_t      bullet_length = strlen(bullet);
    size_t            i             = 0u;
    double            hang          = 0.0;

    if (_canvas == NULL)
    {
        return 0;
    }

    // every item is checked before anything is drawn
    for (i = 0u; i < _count; ++i)
    {
        if ( (_items == NULL) ||
             (_items[i] == NULL) )
        {
            return d_internal_pdf_canvas_fail(
                _canvas,
                (int32_t)D_PDF_CANVAS_BAD_ARGUMENT);
        }
    }

    if ( (!d_internal_pdf_canvas_begin(_canvas,
                                       (_style != NULL))) ||
         (!d_internal_pdf_canvas_hang(_canvas,
                                      _style,
                                      bullet,
                                      bullet_length,
                                      &hang)) )
    {
        return 0;
    }

    for (i = 0u; i < _count; ++i)
    {
        if (!d_internal_pdf_canvas_bullet_item(_canvas,
                                               _style,
                                               bullet,
                                               bullet_length,
                                               hang,
                                               _items[i]))
        {
            return 0;
        }
    }

    return 1;
}


//==============================================================================
// 7.  BOXES, BANDS AND GRAPHICS
//==============================================================================

/*
d_pdf_canvas_text_box
  DPdfCanvas::text_box.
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
)
{
    const struct dj_pdf_color border = (_border != NULL)
                                           ? *_border
                                           : d_pdf_color_rgb(0.5,
                                                             0.5,
                                                             0.5);
    const double             inner  = _rect.width - (2.0 * _padding);
    const double             top    = _rect.y + _rect.height - _padding;
    const double             bottom = _rect.y + _padding;
    struct dj_pdf_wrap_line* lines  = NULL;
    size_t                   count  = 0u;
    size_t                   i      = 0u;
    double                   y      = top;
    double                   base   = 0.0;
    struct dj_pdf_paint      paint;  // filled when the border is drawn
    int32_t                  ok     = 1;

    if (_canvas == NULL)
    {
        return 0;
    }

    if (!d_internal_pdf_canvas_begin(_canvas,
                                     ( (_text != NULL) ||
                                       (_length == 0u) ) &&
                                     (_style != NULL)))
    {
        return 0;
    }

    if (_draw_border)
    {
        paint = d_internal_pdf_canvas_stroked(border,
                                              D_PDF_CANVAS_RULE_WIDTH);

        if (!d_internal_pdf_canvas_rect(_canvas,
                                        _rect,
                                        &paint))
        {
            return 0;
        }
    }

    if (!d_internal_pdf_canvas_wrap(_canvas,
                                    &_style->font,
                                    _text,
                                    _length,
                                    inner,
                                    &lines,
                                    &count))
    {
        return 0;
    }

    for (i = 0u; i < count; ++i)
    {
        base = y - _style->font.size;

        // the next line would fall below the box
        if (base < bottom)
        {
            break;
        }

        ok = d_internal_pdf_canvas_text(
            _canvas,
            d_internal_pdf_canvas_aligned_x(lines[i].begin,
                                            lines[i].length,
                                            _style,
                                            _rect.x + _padding,
                                            inner),
            base,
            lines[i].begin,
            lines[i].length,
            _style);

        if (!ok)
        {
            break;
        }

        y -= _style->leading;
    }

    free(lines);

    return ok;
}

/**
 * @brief Writes a band's lines over its fill, each placed by the style's
 *        alignment within the padding.
 *
 * @param[in,out] _canvas   the canvas.
 * @param[in]     _lines    the wrapped lines.
 * @param[in]     _count    how many there are.
 * @param[in]     _style    the band's style.
 * @param[in]     _padding  the padding inside the band.
 * @param[in]     _top      the band's top.
 *
 * @return 1, or 0 on a failure `last_status` names.
 */
static int32_t
d_internal_pdf_canvas_band_lines(
    struct dj_pdf_canvas*             _canvas,
    const struct dj_pdf_wrap_line*    _lines,
    size_t                            _count,
    const struct dj_pdf_canvas_style* _style,
    double                            _padding,
    double                            _top
)
{
    const double content = d_pdf_canvas_content_width(_canvas);
    double       y       = _top - _padding - _style->font.size;
    double       x       = 0.0;
    double       w       = 0.0;
    size_t       i       = 0u;

    for (i = 0u; i < _count; ++i)
    {
        x = _canvas->margin_left + _padding;

        if ( (_style->align == (int32_t)D_TEXT_ALIGN_CENTER) ||
             (_style->align == (int32_t)D_TEXT_ALIGN_RIGHT) )
        {
            w = d_internal_pdf_canvas_width(&_style->font,
                                            _lines[i].begin,
                                            _lines[i].length);
            x = (_style->align == (int32_t)D_TEXT_ALIGN_CENTER)
                    ? (_canvas->margin_left + ((content - w) * 0.5))
                    : (_canvas->margin_left + content - _padding - w);
        }

        if (!d_internal_pdf_canvas_text(_canvas,
                                        x,
                                        y,
                                        _lines[i].begin,
                                        _lines[i].length,
                                        _style))
        {
            return 0;
        }

        y -= _style->leading;
    }

    return 1;
}

/*
d_pdf_canvas_band
  DPdfCanvas::band: measured, kept together, filled, then written.
*/
int32_t
d_pdf_canvas_band(
    struct dj_pdf_canvas*             _canvas,
    const char*                       _text,
    size_t                            _length,
    const struct dj_pdf_color*        _fill,
    const struct dj_pdf_canvas_style* _style,
    double                            _padding
)
{
    struct dj_pdf_wrap_line* lines   = NULL;
    size_t                   count   = 0u;
    double                   content = 0.0;
    double                   inner   = 0.0;
    double                   height  = 0.0;
    double                   top     = 0.0;
    struct dj_pdf_paint      paint;  // filled below
    int32_t                  ok      = 1;

    if (_canvas == NULL)
    {
        return 0;
    }

    if (!d_internal_pdf_canvas_begin(_canvas,
                                     ( (_text != NULL) ||
                                       (_length == 0u) )  &&
                                     (_fill != NULL)      &&
                                     (_style != NULL)))
    {
        return 0;
    }

    content = d_pdf_canvas_content_width(_canvas);
    inner   = content - (2.0 * _padding);

    // a box with no width has nothing to band
    if (inner <= 0.0)
    {
        return 1;
    }

    if (!d_internal_pdf_canvas_wrap(_canvas,
                                    &_style->font,
                                    _text,
                                    _length,
                                    inner,
                                    &lines,
                                    &count))
    {
        return 0;
    }

    height = ((double)((count == 0u) ? 1u : count) * _style->leading) +
             (2.0 * _padding);

    // keep the whole band together: a page first, if it does not fit
    ok = d_internal_pdf_canvas_room(_canvas,
                                    height);

    if (ok)
    {
        top   = _canvas->cursor_y;
        paint = d_internal_pdf_canvas_filled(*_fill);
        ok    = d_internal_pdf_canvas_rect(_canvas,
                                           d_pdf_make_rect(_canvas->margin_left,
                                                           top - height,
                                                           content,
                                                           height),
                                           &paint);
    }

    if (ok)
    {
        ok = d_internal_pdf_canvas_band_lines(_canvas,
                                              lines,
                                              count,
                                              _style,
                                              _padding,
                                              top);
    }

    free(lines);

    if (!ok)
    {
        return 0;
    }

    _canvas->cursor_y = top - height - _style->space_after;

    return 1;
}

/*
d_pdf_canvas_rule
  DPdfCanvas::rule.
*/
int32_t
d_pdf_canvas_rule(
    struct dj_pdf_canvas*      _canvas,
    double                     _width,
    const struct dj_pdf_color* _color
)
{
    const struct dj_pdf_color color = (_color != NULL)
                                          ? *_color
                                          : d_pdf_color_rgb(0.5,
                                                            0.5,
                                                            0.5);
    struct dj_pdf_paint       paint = d_internal_pdf_canvas_stroked(color,
                                                                    _width);
    double                    y     = 0.0;

    if (_canvas == NULL)
    {
        return 0;
    }

    if ( (!d_internal_pdf_canvas_begin(_canvas,
                                       1)) ||
         (!d_internal_pdf_canvas_room(_canvas,
                                      8.0)) )
    {
        return 0;
    }

    y = _canvas->cursor_y - 4.0;

    if (!d_internal_pdf_canvas_drew(
            _canvas,
            d_pdf_document_line(
                _canvas->document,
                d_pdf_make_point(_canvas->margin_left,
                                 y),
                d_pdf_make_point(_canvas->page.width - _canvas->margin_right,
                                 y),
                &paint)))
    {
        return 0;
    }

    _canvas->cursor_y -= 8.0;

    return 1;
}

/*
d_pdf_canvas_vspace
  DPdfCanvas::vspace.
*/
int32_t
d_pdf_canvas_vspace(
    struct dj_pdf_canvas* _canvas,
    double                _points
)
{
    if (_canvas == NULL)
    {
        return 0;
    }

    if ( (!d_internal_pdf_canvas_begin(_canvas,
                                       1)) ||
         (!d_internal_pdf_canvas_room(_canvas,
                                      _points)) )
    {
        return 0;
    }

    _canvas->cursor_y -= _points;

    return 1;
}

/*
d_pdf_canvas_page_break
  DPdfCanvas::page_break.
*/
int32_t
d_pdf_canvas_page_break(
    struct dj_pdf_canvas* _canvas
)
{
    if (_canvas == NULL)
    {
        return 0;
    }

    if (!d_internal_pdf_canvas_begin(_canvas,
                                     1))
    {
        return 0;
    }

    if (!d_pdf_document_add_page(_canvas->document,
                                 _canvas->page))
    {
        return d_internal_pdf_canvas_drew(_canvas,
                                          0);
    }

    _canvas->cursor_y = d_pdf_canvas_content_top(_canvas);

    return 1;
}


//==============================================================================
// 8.  TABLES
//==============================================================================

/**
 * @brief Gives a table's column widths: the options', or equal columns
 *        across the content width, as many as the longest row has.
 *
 * @param[in,out] _canvas     the canvas, for the width and the status.
 * @param[in]     _rows       the rows.
 * @param[in]     _row_count  how many there are.
 * @param[in]     _options    the options.
 * @param[out]    _widths     the widths; to be freed when `_owned` is set.
 * @param[out]    _count      how many there are.
 * @param[out]    _owned      1 when the widths were allocated here.
 *
 * @return 1, or 0 when the widths could not be allocated.
 */
static int32_t
d_internal_pdf_canvas_columns(
    struct dj_pdf_canvas*              _canvas,
    const struct dj_pdf_table_row*     _rows,
    size_t                             _row_count,
    const struct dj_pdf_table_options* _options,
    const double**                     _widths,
    size_t*                            _count,
    int32_t*                           _owned
)
{
    double* widths  = NULL;
    size_t  columns = 0u;
    size_t  r       = 0u;
    size_t  c       = 0u;
    double  each    = 0.0;

    *_widths = _options->column_widths;
    *_count  = _options->column_count;
    *_owned  = 0;

    if (_options->column_count > 0u)
    {
        return 1;
    }

    for (r = 0u; r < _row_count; ++r)
    {
        if (_rows[r].count > columns)
        {
            columns = _rows[r].count;
        }
    }

    *_widths = NULL;
    *_count  = 0u;

    if (columns == 0u)
    {
        return 1;
    }

    widths = (double*)malloc(columns * sizeof(*widths));

    if (widths == NULL)
    {
        return d_internal_pdf_canvas_fail(_canvas,
                                          (int32_t)D_PDF_CANVAS_NO_MEMORY);
    }

    each = d_pdf_canvas_content_width(_canvas) / (double)columns;

    for (c = 0u; c < columns; ++c)
    {
        widths[c] = each;
    }

    *_widths = widths;
    *_count  = columns;
    *_owned  = 1;

    return 1;
}

/**
 * @brief Draws one cell's text, cut to the cell and placed by its alignment,
 *        never left of its padding.
 *
 * @param[in,out] _canvas   the canvas.
 * @param[in]     _text     the cell's text, NUL-terminated.
 * @param[in]     _style    the cell's style, overrides applied.
 * @param[in]     _x        the cell's left.
 * @param[in]     _bottom   the cell's foot.
 * @param[in]     _width    the cell's width.
 * @param[in]     _options  the table's options.
 *
 * @return 1, or 0 on a failure `last_status` names.
 */
static int32_t
d_internal_pdf_canvas_cell_text(
    struct dj_pdf_canvas*              _canvas,
    const char*                        _text,
    const struct dj_pdf_canvas_style*  _style,
    double                             _x,
    double                             _bottom,
    double                             _width,
    const struct dj_pdf_table_options* _options
)
{
    char*   shown        = NULL;
    size_t  shown_length = 0u;
    double  tx           = _x + _options->padding;
    double  tw           = 0.0;
    int32_t ok           = 0;

    if (!d_internal_pdf_canvas_cut(_canvas,
                                   &_style->font,
                                   _text,
                                   strlen(_text),
                                   _width - (2.0 * _options->padding),
                                   &shown,
                                   &shown_length))
    {
        return 0;
    }

    if ( (_style->align == (int32_t)D_TEXT_ALIGN_CENTER) ||
         (_style->align == (int32_t)D_TEXT_ALIGN_RIGHT) )
    {
        tw = d_internal_pdf_canvas_width(&_style->font,
                                         shown,
                                         shown_length);
        tx = (_style->align == (int32_t)D_TEXT_ALIGN_CENTER)
                 ? (_x + ((_width - tw) * 0.5))
                 : (_x + _width - _options->padding - tw);

        // a wide cell never spills left of its own box
        if (tx < (_x + _options->padding))
        {
            tx = _x + _options->padding;
        }
    }

    ok = d_internal_pdf_canvas_text(
        _canvas,
        tx,
        _bottom + ((_options->row_height - _style->font.size) * 0.5),
        shown,
        shown_length,
        _style);

    free(shown);

    return ok;
}

/**
 * @brief Draws one cell of a row: its own fill, its box, then its text in the
 *        row's style as its format changes it.
 *
 * @param[in,out] _canvas   the canvas.
 * @param[in]     _text     the cell's text, or NULL for none.
 * @param[in]     _format   the cell's format.
 * @param[in]     _style    the row's style.
 * @param[in]     _x        the cell's left edge.
 * @param[in]     _bottom   the row's foot.
 * @param[in]     _width    the cell's width.
 * @param[in]     _options  the table's options.
 *
 * @return 1, or 0 on a failure `last_status` names.
 */
static int32_t
d_internal_pdf_canvas_cell(
    struct dj_pdf_canvas*              _canvas,
    const char*                        _text,
    const struct dj_pdf_cell_format*   _format,
    const struct dj_pdf_canvas_style*  _style,
    double                             _x,
    double                             _bottom,
    double                             _width,
    const struct dj_pdf_table_options* _options
)
{
    const struct dj_pdf_rect box = d_pdf_make_rect(_x,
                                                   _bottom,
                                                   _width,
                                                   _options->row_height);
    struct dj_pdf_canvas_style cell_style = *_style;
    struct dj_pdf_paint        paint;  // filled for each shape

    // a cell's fill goes down first, under its box
    if (_format->has_fill)
    {
        paint = d_internal_pdf_canvas_filled(_format->fill);

        if (!d_internal_pdf_canvas_rect(_canvas,
                                        box,
                                        &paint))
        {
            return 0;
        }
    }

    paint = d_internal_pdf_canvas_stroked(_options->grid_color,
                                          _options->grid_width);

    if (!d_internal_pdf_canvas_rect(_canvas,
                                    box,
                                    &paint))
    {
        return 0;
    }

    if (_text == NULL)
    {
        return 1;
    }

    if (_format->has_text_color)
    {
        cell_style.color = _format->text_color;
    }

    if (_format->has_font)
    {
        cell_style.font = _format->font;
    }

    if (_format->has_align)
    {
        cell_style.align = _format->align;
    }

    return d_internal_pdf_canvas_cell_text(_canvas,
                                           _text,
                                           &cell_style,
                                           _x,
                                           _bottom,
                                           _width,
                                           _options);
}

/**
 * @brief Draws one row: the header's fill, then per cell its own fill, its
 *        box and its text; the cursor moves to the row's foot.
 *
 * @param[in,out] _canvas     the canvas.
 * @param[in]     _row        the row.
 * @param[in]     _widths     the columns' widths.
 * @param[in]     _columns    how many there are.
 * @param[in]     _options    the table's options.
 * @param[in]     _is_header  non-zero for the header row.
 * @param[in]     _index      the row's index for the cell formats.
 *
 * @return 1, or 0 on a failure `last_status` names.
 */
static int32_t
d_internal_pdf_canvas_row(
    struct dj_pdf_canvas*              _canvas,
    const struct dj_pdf_table_row*     _row,
    const double*                      _widths,
    size_t                             _columns,
    const struct dj_pdf_table_options* _options,
    int32_t                            _is_header,
    size_t                             _index
)
{
    const double bottom = _canvas->cursor_y - _options->row_height;
    const struct dj_pdf_canvas_style* style = _is_header
                                                  ? &_options->header_style
                                                  : &_options->body_style;
    struct dj_pdf_cell_format format;  // filled for each cell
    struct dj_pdf_paint       paint;   // filled for the header
    double                    x     = _canvas->margin_left;
    double                    total = 0.0;
    size_t                    c     = 0u;

    // the header's fill under the whole row; a cell's own fill goes over it
    if ( (_is_header) &&
         (_options->fill_header) )
    {
        for (c = 0u; c < _columns; ++c)
        {
            total += _widths[c];
        }

        paint = d_internal_pdf_canvas_filled(_options->header_fill);

        if (!d_internal_pdf_canvas_rect(
                _canvas,
                d_pdf_make_rect(_canvas->margin_left,
                                bottom,
                                total,
                                _options->row_height),
                &paint))
        {
            return 0;
        }
    }

    for (c = 0u; c < _columns; ++c)
    {
        format = (_options->cells != NULL)
                     ? _options->cells(_options->cells_context,
                                       _index,
                                       c)
                     : d_pdf_cell_format_init();

        if (!d_internal_pdf_canvas_cell(
                _canvas,
                (c < _row->count) ? _row->cells[c] : NULL,
                &format,
                style,
                x,
                bottom,
                _widths[c],
                _options))
        {
            return 0;
        }

        x += _widths[c];
    }

    _canvas->cursor_y = bottom;

    return 1;
}

/*
d_pdf_canvas_table
  DPdfCanvas::table. The header is drawn where the cursor is, with no check
for room; each other row that would cross the bottom margin starts a page,
which repeats the header. A table with no columns still takes each row's
height, and fills its header with a rectangle of no width, as the C++'s
does.
*/
int32_t
d_pdf_canvas_table(
    struct dj_pdf_canvas*              _canvas,
    const struct dj_pdf_table_row*     _rows,
    size_t                             _row_count,
    const struct dj_pdf_table_options* _options
)
{
    const double* widths  = NULL;
    size_t        columns = 0u;
    size_t        start   = 0u;
    size_t        r       = 0u;
    int32_t       owned   = 0;
    int32_t       ok      = 1;

    if (_canvas == NULL)
    {
        return 0;
    }

    if (!d_internal_pdf_canvas_begin(_canvas,
                                     ( (_rows != NULL) ||
                                       (_row_count == 0u) )  &&
                                     (_options != NULL)      &&
                                     ( (_options->column_widths != NULL) ||
                                       (_options->column_count == 0u) )))
    {
        return 0;
    }

    if (_row_count == 0u)
    {
        return 1;
    }

    if (!d_internal_pdf_canvas_columns(_canvas,
                                       _rows,
                                       _row_count,
                                       _options,
                                       &widths,
                                       &columns,
                                       &owned))
    {
        return 0;
    }

    if (_options->has_header)
    {
        start = 1u;
        ok    = d_internal_pdf_canvas_row(_canvas,
                                          &_rows[0],
                                          widths,
                                          columns,
                                          _options,
                                          1,
                                          0u);
    }

    for (r = start; r < _row_count; ++r)
    {
        if (!ok)
        {
            break;
        }

        // a row that would cross the bottom margin starts a page, which
        // repeats the header
        if ((_canvas->cursor_y - _options->row_height) <
            d_pdf_canvas_content_bottom(_canvas))
        {
            ok = d_pdf_canvas_page_break(_canvas);

            if ( (ok) &&
                 (_options->has_header) )
            {
                ok = d_internal_pdf_canvas_row(_canvas,
                                               &_rows[0],
                                               widths,
                                               columns,
                                               _options,
                                               1,
                                               0u);
            }
        }

        if (ok)
        {
            ok = d_internal_pdf_canvas_row(_canvas,
                                           &_rows[r],
                                           widths,
                                           columns,
                                           _options,
                                           0,
                                           r);
        }
    }

    if (owned)
    {
        free((void*)widths);
    }

    return ok;
}


//==============================================================================
// 9.  OUTPUT
//==============================================================================

/*
d_pdf_canvas_save
  DPdfCanvas::save: the first page, if nothing started one, then the facade's
save, which closes the document first.
*/
int32_t
d_pdf_canvas_save(
    struct dj_pdf_canvas* _canvas,
    const char*           _path
)
{
    if (_canvas == NULL)
    {
        return 0;
    }

    if (!d_internal_pdf_canvas_begin(_canvas,
                                     (_path != NULL)))
    {
        return 0;
    }

    return d_internal_pdf_canvas_drew(
        _canvas,
        d_pdf_document_save(_canvas->document,
                            _path));
}

/*
d_pdf_canvas_save_to
  DPdfCanvas::save_to.
*/
int32_t
d_pdf_canvas_save_to(
    struct dj_pdf_canvas* _canvas,
    struct dj_ostream*    _os
)
{
    if (_canvas == NULL)
    {
        return 0;
    }

    if (!d_internal_pdf_canvas_begin(_canvas,
                                     (_os != NULL)))
    {
        return 0;
    }

    return d_internal_pdf_canvas_drew(
        _canvas,
        d_pdf_document_save_to(_canvas->document,
                               _os));
}

/*
d_pdf_canvas_to_bytes
  DPdfCanvas::to_bytes, through a string stream: the document's own stream
slot writes the bytes, so any backend that can save to a stream can give
them. A stream that cannot close has failed to keep its bytes.
*/
int32_t
d_pdf_canvas_to_bytes(
    struct dj_pdf_canvas* _canvas,
    struct dj_string*     _out
)
{
    struct dj_ostream os;  // filled by d_ostream_init_string
    int32_t           ok     = 0;
    int32_t           closed = 0;

    if (_canvas == NULL)
    {
        return 0;
    }

    if (_out == NULL)
    {
        return d_internal_pdf_canvas_fail(_canvas,
                                          (int32_t)D_PDF_CANVAS_BAD_ARGUMENT);
    }

    if (!d_ostream_init_string(&os,
                               _out))
    {
        return d_internal_pdf_canvas_fail(_canvas,
                                          (int32_t)D_PDF_CANVAS_NO_MEMORY);
    }

    ok     = d_pdf_canvas_save_to(_canvas,
                                  &os);
    closed = d_ostream_close(&os);

    if ( (ok) &&
         (!closed) )
    {
        return d_internal_pdf_canvas_fail(_canvas,
                                          (int32_t)D_PDF_CANVAS_NO_MEMORY);
    }

    return ok;
}
